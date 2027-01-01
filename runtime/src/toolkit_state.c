/* Reversed Mods Save State - serialized binary snapshot.
 *
 * The file is a deterministic little-endian binary snapshot: the fixed
 * 8-byte magic "IGISTAT2", a u32 format version, the length-prefixed header
 * text "Reversed Mods Save State", the payload length and its FNV-1a
 * checksum, then every snapshot field written back to back in
 * toolkit_state_write_payload order (no key=value text).  A snapshot left in
 * the old text format fails cleanly as an unsupported save.
 *
 * The snapshot is a first-party driver over the recovered C11 natives and the
 * toolkit's src-side guest accessors:
 *   - player entity via Game_GetPlayer (src/core);
 *   - position through Guest_HumanPosition/Guest_HumanSetPosition (Human fields
 *     +0x20/+0x28/+0x30, the same fields Human_GetEyePos reads);
 *   - view pitch/yaw through Guest_HumanAngles/Guest_HumanSetAngles (the
 *     HumanView fields HumanView_UpdateView consumes);
 *   - health damage accumulator (+0x254) and scale (+0x258) through
 *     Guest_HumanHealth/Guest_HumanSetHealth (the fields Human_RenderHandler and
 *     HumanPlayer_CheckDeath read);
 *   - ammo pool through Guest_HumanAmmoList/Guest_HumanSetAmmoList (the
 *     human+0x340 AmmoList that AmmoList_Add/AmmoList_Find own);
 *   - weapon slots through Guest_HumanWeaponSlots and a restore queue that the
 *     active HumanPlayer_UpdateWeaponInput body recreates through Gun_New and
 *     WeaponSlots_Set (the same path the Add Weapon mod uses);
 *   - the player weapon state machine and its animation counters through the
 *     PROJ-120 Human_Get/SetWeapon* accessors (state, input, timer, timer frame,
 *     animation frame and request), restored after the weapon slots;
 *   - current mission id through Guest_MissionId (global 0x00539560 that
 *     Game_ParseLevelArg sets and LevelStart reads); loading a save from
 *     another mission switches with Game_ParseLevelArg + Task_Delete(Game_Get())
 *     + Flow_SetRequest(4) and applies the snapshot once the new level is up;
 *   - world state: task ids/types from the Task_FindById scan, vehicle state
 *     blocks captured through each vehicle type's registered save handler
 *     (read-only context on load: applying them from the message-pump tick
 *     either left the vehicle AI inconsistent or faulted in Train_Place), and
 *     AnimCam_SaveState/AnimCam_LoadState blocks on the matching task types;
 *   - the host-side cheat gates, including the alarm and security-camera
 *     switches restored through toolkit_cheat_alarm/scamera.
 *
 * Enemy tasks keep their Human AI state (position, health, state, dead flags,
 * crouch, team), facing (restored through Human_SetYaw), AI ammo pool and gun
 * state (loaded magazine, fire timer, burst count, fire flag, fire animation).
 * What the recovered active set cannot restore today and the file keeps as
 * read-only context: the vehicle state blocks (see above), the full task graph
 * (there is no task serializer/clone), AnimObj (its LoadState native is not
 * active), the HumanAI action/event queues, objective/door state, the saved
 * player state/crouched flags, and per-slot weapon attachments beyond the
 * three handler slots.
 *
 * Loading while the player is dead (Human_IsDead) first requests the current
 * mission restart through Flow_SetRequest(5), the same path the console
 * "restart" uses, and applies the snapshot only after the loading screen
 * closes.  The restored player's dead flag (+0xcf5) and dead-state byte
 * (+0x33c) are cleared so the saved position/health lands alive.
 *
 * The feature is off by default ([toolkit] state = false).
 */
#include "toolkit_state.h"
#include "runtime.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_menu.h"
#include "../../src/human/human.h"
#include "../../src/human_weapon_state.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOOLKIT_STATE_VERSION 7
#define TOOLKIT_STATE_MAGIC "IGISTAT2"
#define TOOLKIT_STATE_MAGIC_SIZE 8u
#define TOOLKIT_STATE_HEADER_TEXT "Reversed Mods Save State"
#define TOOLKIT_STATE_MAX_FILE_BYTES (4u * 1024u * 1024u)

/* Vehicle state block layout from the recovered Vehicle_SaveState: 0x70 bytes
 * for the base Vehicle fields plus the 0x8-byte subclass tail. */
#define TOOLKIT_STATE_VEHICLE_BYTES 0x78u
#define TOOLKIT_STATE_SECONDARY_BYTES 0x18u
#define TOOLKIT_STATE_MAX_VEHICLES 16
#define TOOLKIT_STATE_TASK_ID_LIMIT 0xFFFu

/* Task type handler table (TaskType_SetHandler): the save/load event handler
 * registered by the task's own type is the one the retail save flow calls. */
#define TOOLKIT_STATE_TYPE_HANDLER_TABLE 0x00A96AE0u
#define TOOLKIT_STATE_TYPE_HANDLER_STRIDE 0x180u

/* AnimCam_SaveState copies 0x2a dwords out of the AnimCam state block. */
#define TOOLKIT_STATE_ANIMCAM_BYTES 0xA8u
#define TOOLKIT_STATE_MAX_ANIMCAMS 8

#define TOOLKIT_STATE_MAX_WEAPONS 3
#define TOOLKIT_STATE_MAX_AMMO 32
#define TOOLKIT_STATE_MAX_TASKS 256
#define TOOLKIT_STATE_MAX_ENEMIES 64
#define TOOLKIT_STATE_MAX_OBJECTIVES 6

static int toolkit_state_save_pending;
static int toolkit_state_load_pending;
static int toolkit_state_written;
static int toolkit_state_restart_pending;
static unsigned toolkit_state_restart_serial;
static struct ToolkitStateSnapshot *toolkit_state_restart_snapshot;
static int toolkit_state_force_restart;

typedef struct ToolkitStateVehicle {
    int task_id;
    int type_id;
    uint8_t state[TOOLKIT_STATE_VEHICLE_BYTES];
} ToolkitStateVehicle;

typedef struct ToolkitStateAnimCam {
    int task_id;
    uint8_t state[TOOLKIT_STATE_ANIMCAM_BYTES];
} ToolkitStateAnimCam;

typedef struct ToolkitStateWeapon {
    int slot;
    int weapon_id;
    int loaded;
    int ammo_type;
    int fire_timer;
    int burst_count;
    int fire_flag;
    float fire_anim;
} ToolkitStateWeapon;

typedef struct ToolkitStateAmmo {
    int id;
    int count;
    int limit;
} ToolkitStateAmmo;

/* Player weapon state machine (HumanPlayer + 0xCF8) and its animation
 * counters, captured through the PROJ-120 Human_GetWeapon* accessors. */
typedef struct ToolkitStateWeaponMachine {
    int present;
    int state;
    int input;
    int timer;
    int timer_frame;
    int anim_frame;
    int anim_request;
} ToolkitStateWeaponMachine;

typedef struct ToolkitStateEnemyWeapon {
    int slot;
    int weapon_id;
    int ammo_type;
    int loaded;
    int fire_timer;
    int burst_count;
    int fire_flag;
    float fire_anim;
} ToolkitStateEnemyWeapon;

typedef struct ToolkitStateEnemy {
    int task_id;
    int type_id;
    GuestHumanState state;
    int yaw_present;
    int ammo_count;
    ToolkitStateAmmo ammo[TOOLKIT_STATE_MAX_AMMO];
    int weapon_count;
    ToolkitStateEnemyWeapon weapons[TOOLKIT_STATE_MAX_WEAPONS];
} ToolkitStateEnemy;

typedef struct ToolkitStateTask {
    int id;
    int type;
} ToolkitStateTask;

typedef struct ToolkitStateObjective {
    int complete;
    int failed;
} ToolkitStateObjective;

typedef struct ToolkitStateSnapshot {
    double x, y, z;
    float pitch, yaw;
    float health_damage, health_max;
    uint32_t player_state;
    uint32_t player_dead;
    uint32_t player_crouching;
    int mission_id;
    int flow_request;
    int objective_count;
    ToolkitStateObjective objectives[TOOLKIT_STATE_MAX_OBJECTIVES];
    int cheat_health;
    int cheat_ammo;
    int cheat_magz;
    int cheat_anaconda;
    int cheat_alarm;
    int cheat_scamera;
    int slow_percent;
    int weapon_count;
    ToolkitStateWeapon weapons[TOOLKIT_STATE_MAX_WEAPONS];
    ToolkitStateWeaponMachine weapon_machine;
    int ammo_count;
    ToolkitStateAmmo ammo[TOOLKIT_STATE_MAX_AMMO];
    int vehicle_count;
    ToolkitStateVehicle vehicles[TOOLKIT_STATE_MAX_VEHICLES];
    int animcam_count;
    ToolkitStateAnimCam animcams[TOOLKIT_STATE_MAX_ANIMCAMS];
    int task_count;
    ToolkitStateTask tasks[TOOLKIT_STATE_MAX_TASKS];
    int enemy_count;
    ToolkitStateEnemy enemies[TOOLKIT_STATE_MAX_ENEMIES];
} ToolkitStateSnapshot;

int toolkit_state_enabled(void)
{
    return toolkit_enabled() && g_rt_config.toolkit_state;
}

uint8_t toolkit_state_save_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_save_key, "F5");
}

uint8_t toolkit_state_load_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_load_key, "F6");
}

const char *toolkit_state_path(void)
{
    static char path[1024];
    if (g_rt_config.toolkit_state_file[0])
        snprintf(path, sizeof(path), "%s", g_rt_config.toolkit_state_file);
    else
        snprintf(path, sizeof(path), "%s", TOOLKIT_STATE_DEFAULT_FILE);
    return path;
}

void toolkit_state_request_save(void)
{
    toolkit_state_load_pending = 0;
    toolkit_state_force_restart = 0;
    toolkit_state_save_pending = 1;
}

void toolkit_state_request_load(void)
{
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 1;
    toolkit_state_force_restart = 0;
}

void toolkit_state_request_restart_load(void)
{
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 1;
    toolkit_state_force_restart = 1;
}

int toolkit_state_save_requested(void) { return toolkit_state_save_pending; }

int toolkit_state_load_requested(void) { return toolkit_state_load_pending; }

int toolkit_state_saved(void) { return toolkit_state_written; }

/* Call a recovered native by symbol name through the guest dispatcher. */
static uint32_t toolkit_state_call(const char *name, int argument_count,
                                   const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

/* The player handle is owned by Game_GetPlayer; call it through the guest
 * dispatcher so the recovered body (including its ammo/magz branches) runs. */
static uint32_t toolkit_state_player(void)
{
    uint32_t player_index = 0u;
    return toolkit_state_call("Game_GetPlayer", 1, &player_index);
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) void toolkit_menu_after_state_load(void) {}
#endif

static void toolkit_state_read_cheats(ToolkitStateSnapshot *snapshot)
{
    snapshot->cheat_health = toolkit_cheat_health_enabled();
    snapshot->cheat_ammo = toolkit_cheat_ammo_enabled();
    snapshot->cheat_magz = toolkit_cheat_magz_enabled();
    snapshot->cheat_anaconda = toolkit_cheat_anaconda_enabled();
    snapshot->cheat_alarm = toolkit_cheat_alarm_enabled();
    snapshot->cheat_scamera = toolkit_cheat_scamera_enabled();
    snapshot->slow_percent = toolkit_cheat_slow_percent();
}

/* A task type id looked up by its registered name; -1 when the type registry
 * is not up yet. */
static int toolkit_state_task_type(const char *name)
{
    static uint32_t argument;
    if (!argument)
        argument = scratch_alloc_permanent(32u, 1);
    if (!argument)
        return -1;
    uint32_t length = (uint32_t)strlen(name) + 1u;
    if (length > 32u)
        length = 32u;
    memcpy(g_mem + argument, name, length);
    g_mem[argument + length - 1u] = 0u;
    return (int)(uint16_t)toolkit_state_call("TaskType_Find", 1, &argument);
}

static uint32_t toolkit_state_call_address(uint32_t address, int argument_count,
                                            const uint32_t *arguments)
{
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static int toolkit_state_animation_exists(uint32_t task, uint32_t anim_id)
{
    if (anim_id == 0xFFFFFFFFu)
        return 1;
    if (!anim_id)
        return 0;
    uint32_t address = src_symbol_address("Anim_Exists");
    if (!address)
        return 1;
    uint32_t arguments[3] = { task + 0x68u, 0u, anim_id };
    return toolkit_state_call_address(address, 3, arguments) != 0u;
}

static int toolkit_state_slot_animation_exists(uint32_t task, int slot)
{
    uint32_t table = 0u, anim_id = 0u;
    if (!Guest_MemoryReadU32(task + 0x338u, &table) || !table ||
        !Guest_MemoryReadU32(table + (uint32_t)slot * 8u, &anim_id))
        return 0;
    return toolkit_state_animation_exists(task, anim_id);
}

static int toolkit_state_guard_state_animation(uint32_t task, int enemy_index, int saved_state)
{
    static const uint32_t animation_fields[2] = { 0xcfcu, 0xd0cu };
    static const int fallback_slots[2] = { 0, 2 };
    int ready = 1;
    for (size_t field = 0; field < 2; field++) {
        uint32_t anim_id = 0u;
        if (!Guest_MemoryReadU32(task + animation_fields[field], &anim_id))
            continue;
        if (anim_id == 0xFFFFFFFFu || toolkit_state_animation_exists(task, anim_id))
            continue;
        if (toolkit_state_slot_animation_exists(task, fallback_slots[field])) {
            Guest_MemoryWriteU32(task + animation_fields[field], 0xFFFFFFFFu);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-state: enemy[%d] task %d state %d animation %u missing at +0x%x; "
                           "using state default",
                           enemy_index, task, saved_state, anim_id, animation_fields[field]);
        } else {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-state: enemy[%d] task %d state %d animation %u missing at +0x%x "
                           "and no slot %d default; keeping live state",
                           enemy_index, task, saved_state, anim_id, animation_fields[field],
                           fallback_slots[field]);
            ready = 0;
        }
    }
    return ready;
}

/* Read the handler the task type registered for a save/load event, the same
 * lookup MenuWindow_ForwardSave/ForwardLoad and TaskType_SetHandler use:
 * table[event_id * 0x180 + type].  Returns 0 when the type registered none. */
static uint32_t toolkit_state_type_event_handler(const char *event_getter, uint16_t type)
{
    uint32_t event_id = toolkit_state_call(event_getter, 0, NULL) & 0xFFu;
    uint32_t handler = 0u;
    uint32_t slot_address = TOOLKIT_STATE_TYPE_HANDLER_TABLE +
                            (event_id * TOOLKIT_STATE_TYPE_HANDLER_STRIDE + (uint32_t)type) * 4u;
    if (!Guest_MemoryReadU32(slot_address, &handler))
        return 0u;
    return handler;
}

/* Walk the task id table once: record every live task id and type, and capture
 * the state block of each vehicle and anim-cam task through its recovered
 * SaveState handler. */
static void toolkit_state_capture_world(ToolkitStateSnapshot *snapshot)
{
    int vehicle_type = toolkit_state_task_type("Vehicle");
    int animcam_type = toolkit_state_task_type("AnimCam");
    int human_type = toolkit_state_task_type("Human");
    int player_type = toolkit_state_task_type("HumanPlayer");
    if (vehicle_type <= 0)
        vehicle_type = -1;
    if (animcam_type <= 0)
        animcam_type = -1;
    if (human_type <= 0)
        human_type = -1;
    if (player_type <= 0)
        player_type = -1;
    for (uint32_t id = 1u; id <= TOOLKIT_STATE_TASK_ID_LIMIT; id++) {
        uint32_t id_argument = id;
        uint32_t task = toolkit_state_call("Task_FindById", 1, &id_argument);
        if (!task)
            continue;
        uint16_t type = 0;
        if (!Guest_TaskType(task, &type))
            continue;
        uint32_t task_argument = task;
        int task_id = (int)toolkit_state_call("Task_GetId", 1, &task_argument);
        if (task_id < 0)
            task_id = (int)id;
        if (snapshot->task_count < TOOLKIT_STATE_MAX_TASKS) {
            snapshot->tasks[snapshot->task_count].id = task_id;
            snapshot->tasks[snapshot->task_count].type = (int)type;
            snapshot->task_count++;
        }
        if (human_type >= 0 && snapshot->enemy_count < TOOLKIT_STATE_MAX_ENEMIES) {
            uint32_t human_arguments[2] = { type, (uint32_t)human_type };
            int is_human = toolkit_state_call("TaskType_IsA", 2, human_arguments) != 0;
            int is_player = 0;
            if (is_human && player_type >= 0) {
                uint32_t player_arguments[2] = { type, (uint32_t)player_type };
                is_player = toolkit_state_call("TaskType_IsA", 2, player_arguments) != 0;
            }
            if (is_human && !is_player) {
                ToolkitStateEnemy *enemy = &snapshot->enemies[snapshot->enemy_count];
                if (Guest_HumanStateRead(task, &enemy->state)) {
                    enemy->task_id = task_id;
                    enemy->type_id = (int)type;
                    enemy->yaw_present = 1;
                    int32_t enemy_ammo[TOOLKIT_STATE_MAX_AMMO * 3];
                    int enemy_ammo_count = 0;
                    if (Guest_HumanAmmoList(task, enemy_ammo, TOOLKIT_STATE_MAX_AMMO,
                                            &enemy_ammo_count)) {
                        enemy->ammo_count = enemy_ammo_count;
                        for (int ammo_index = 0; ammo_index < enemy_ammo_count; ammo_index++) {
                            enemy->ammo[ammo_index].id = enemy_ammo[ammo_index * 3];
                            enemy->ammo[ammo_index].count = enemy_ammo[ammo_index * 3 + 1];
                            enemy->ammo[ammo_index].limit = enemy_ammo[ammo_index * 3 + 2];
                        }
                    }
                    for (int slot = 0; slot < TOOLKIT_STATE_MAX_WEAPONS; slot++) {
                        GuestWeaponState enemy_weapon;
                        if (!Guest_HumanWeaponStateRead(task, slot, &enemy_weapon))
                            continue;
                        ToolkitStateEnemyWeapon *weapon =
                            &enemy->weapons[enemy->weapon_count++];
                        weapon->slot = slot;
                        weapon->weapon_id = enemy_weapon.weapon_id;
                        weapon->ammo_type = enemy_weapon.ammo_type;
                        weapon->loaded = enemy_weapon.loaded;
                        weapon->fire_timer = enemy_weapon.fire_timer;
                        weapon->burst_count = enemy_weapon.burst_count;
                        weapon->fire_flag = enemy_weapon.fire_flag;
                        weapon->fire_anim = enemy_weapon.fire_anim;
                    }
                    snapshot->enemy_count++;
                }
            }
        }
        int is_vehicle = 0, is_animcam = 0;
        if (vehicle_type >= 0) {
            uint32_t is_a_arguments[2] = { type, (uint32_t)vehicle_type };
            is_vehicle = toolkit_state_call("TaskType_IsA", 2, is_a_arguments) != 0;
        }
        if (!is_vehicle && animcam_type >= 0) {
            uint32_t is_a_arguments[2] = { type, (uint32_t)animcam_type };
            is_animcam = toolkit_state_call("TaskType_IsA", 2, is_a_arguments) != 0;
        }
        if (is_vehicle && snapshot->vehicle_count < TOOLKIT_STATE_MAX_VEHICLES) {
            uint32_t primary = heap_alloc(TOOLKIT_STATE_VEHICLE_BYTES);
            uint32_t secondary = heap_alloc(TOOLKIT_STATE_SECONDARY_BYTES);
            uint32_t message = heap_alloc(16u);
            if (primary && secondary && message) {
                uint32_t save_handler = toolkit_state_type_event_handler("Vehicle_GetSaveEvent", type);
                Guest_MemoryFill(primary, TOOLKIT_STATE_VEHICLE_BYTES, 0);
                Guest_MemoryFill(secondary, TOOLKIT_STATE_SECONDARY_BYTES, 0);
                Guest_MemoryFill(message, 16u, 0);
                Guest_MemoryWriteU32(message, primary);
                Guest_MemoryWriteU32(message + 8u, secondary);
                if (save_handler) {
                    uint32_t save_arguments[2] = { task, message };
                    toolkit_state_call_address(save_handler, 2, save_arguments);
                    if (Guest_MemoryReadBytes(primary,
                                              snapshot->vehicles[snapshot->vehicle_count].state,
                                              TOOLKIT_STATE_VEHICLE_BYTES)) {
                        snapshot->vehicles[snapshot->vehicle_count].task_id = task_id;
                        snapshot->vehicles[snapshot->vehicle_count].type_id = (int)type;
                        snapshot->vehicle_count++;
                    }
                } else {
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                                   "toolkit-state: vehicle task %d type %u has no save handler",
                                   task_id, (unsigned)type);
                }
            }
            if (primary)
                heap_free(primary);
            if (secondary)
                heap_free(secondary);
            if (message)
                heap_free(message);
        } else if (is_animcam && snapshot->animcam_count < TOOLKIT_STATE_MAX_ANIMCAMS) {
            uint32_t block = heap_alloc(TOOLKIT_STATE_ANIMCAM_BYTES);
            uint32_t message = heap_alloc(4u);
            if (block && message) {
                Guest_MemoryWriteU32(message, block);
                uint32_t save_arguments[2] = { task, message };
                toolkit_state_call("AnimCam_SaveState", 2, save_arguments);
                if (Guest_MemoryReadBytes(block, snapshot->animcams[snapshot->animcam_count].state,
                                          TOOLKIT_STATE_ANIMCAM_BYTES)) {
                    snapshot->animcams[snapshot->animcam_count].task_id = task_id;
                    snapshot->animcam_count++;
                }
            }
            if (block)
                heap_free(block);
            if (message)
                heap_free(message);
        }
    }
}

/* Vehicle state blocks stay read-only context.  The base Vehicle_LoadState
 * write restored speed/steering fields while leaving the task at its live
 * position, which left vehicle AI inconsistent; the subtype LoadState handler
 * (Train_LoadState -> Train_Place -> DynCube_Move) faults when driven from the
 * live message-pump tick (measured on level 9).  Leaving the live vehicle
 * tasks untouched keeps them moving and firing normally. */
static int toolkit_state_restore_vehicles(const ToolkitStateSnapshot *snapshot)
{
    if (snapshot->vehicle_count > 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: %d vehicle state block(s) saved as read-only context; "
                       "vehicle restore skipped to keep live vehicles consistent",
                       snapshot->vehicle_count);
    return 0;
}

static int toolkit_state_restore_animcams(const ToolkitStateSnapshot *snapshot)
{
    int animcam_type = toolkit_state_task_type("AnimCam");
    if (animcam_type <= 0)
        return 0;
    int restored = 0;
    for (int index = 0; index < snapshot->animcam_count; index++) {
        uint32_t id_argument = (uint32_t)snapshot->animcams[index].task_id;
        uint32_t task = toolkit_state_call("Task_FindById", 1, &id_argument);
        if (!task)
            continue;
        uint16_t type = 0;
        if (!Guest_TaskType(task, &type))
            continue;
        uint32_t is_a_arguments[2] = { type, (uint32_t)animcam_type };
        if (!toolkit_state_call("TaskType_IsA", 2, is_a_arguments))
            continue;
        uint32_t block = heap_alloc(TOOLKIT_STATE_ANIMCAM_BYTES);
        uint32_t message = heap_alloc(4u);
        if (!block || !message) {
            if (block)
                heap_free(block);
            if (message)
                heap_free(message);
            continue;
        }
        Guest_MemoryWriteBytes(block, snapshot->animcams[index].state,
                               TOOLKIT_STATE_ANIMCAM_BYTES);
        Guest_MemoryWriteU32(message, block);
        uint32_t load_arguments[2] = { task, message };
        toolkit_state_call("AnimCam_LoadState", 2, load_arguments);
        restored++;
        heap_free(block);
        heap_free(message);
    }
    return restored;
}

typedef struct ToolkitStateWriter {
    uint8_t *data;
    size_t size;
    size_t capacity;
    int failed;
} ToolkitStateWriter;

typedef struct ToolkitStateReader {
    const uint8_t *data;
    size_t size;
    size_t offset;
    int failed;
} ToolkitStateReader;

static void toolkit_state_writer_reserve(ToolkitStateWriter *writer, size_t extra)
{
    if (writer->failed || extra <= writer->capacity - writer->size)
        return;
    size_t capacity = writer->capacity ? writer->capacity : 256u;
    while (capacity - writer->size < extra)
        capacity *= 2u;
    uint8_t *data = (uint8_t *)realloc(writer->data, capacity);
    if (!data) {
        writer->failed = 1;
        return;
    }
    writer->data = data;
    writer->capacity = capacity;
}

static void toolkit_state_write_bytes(ToolkitStateWriter *writer, const void *bytes,
                                      size_t length)
{
    toolkit_state_writer_reserve(writer, length);
    if (writer->failed)
        return;
    memcpy(writer->data + writer->size, bytes, length);
    writer->size += length;
}

static void toolkit_state_write_u8(ToolkitStateWriter *writer, uint8_t value)
{
    toolkit_state_write_bytes(writer, &value, 1u);
}

static void toolkit_state_write_u32(ToolkitStateWriter *writer, uint32_t value)
{
    uint8_t bytes[4] = {
        (uint8_t)(value & 0xFFu),
        (uint8_t)((value >> 8) & 0xFFu),
        (uint8_t)((value >> 16) & 0xFFu),
        (uint8_t)((value >> 24) & 0xFFu),
    };
    toolkit_state_write_bytes(writer, bytes, sizeof(bytes));
}

static void toolkit_state_write_i32(ToolkitStateWriter *writer, int32_t value)
{
    toolkit_state_write_u32(writer, (uint32_t)value);
}

static void toolkit_state_write_f32(ToolkitStateWriter *writer, float value)
{
    uint32_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    toolkit_state_write_u32(writer, bits);
}

static void toolkit_state_write_f64(ToolkitStateWriter *writer, double value)
{
    uint64_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    toolkit_state_write_u32(writer, (uint32_t)(bits & 0xFFFFFFFFu));
    toolkit_state_write_u32(writer, (uint32_t)(bits >> 32));
}

static void toolkit_state_write_string(ToolkitStateWriter *writer, const char *text)
{
    size_t length = text ? strlen(text) : 0u;
    toolkit_state_write_u32(writer, (uint32_t)length);
    if (length > 0u)
        toolkit_state_write_bytes(writer, text, length);
}

static const uint8_t *toolkit_state_read_bytes(ToolkitStateReader *reader, size_t length)
{
    if (reader->failed || length > reader->size - reader->offset) {
        reader->failed = 1;
        return NULL;
    }
    const uint8_t *bytes = reader->data + reader->offset;
    reader->offset += length;
    return bytes;
}

static uint8_t toolkit_state_read_u8(ToolkitStateReader *reader)
{
    const uint8_t *bytes = toolkit_state_read_bytes(reader, 1u);
    return bytes ? *bytes : 0u;
}

static uint32_t toolkit_state_read_u32(ToolkitStateReader *reader)
{
    const uint8_t *bytes = toolkit_state_read_bytes(reader, 4u);
    if (!bytes)
        return 0u;
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static int32_t toolkit_state_read_i32(ToolkitStateReader *reader)
{
    uint32_t bits = toolkit_state_read_u32(reader);
    int32_t value = 0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static float toolkit_state_read_f32(ToolkitStateReader *reader)
{
    uint32_t bits = toolkit_state_read_u32(reader);
    float value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static double toolkit_state_read_f64(ToolkitStateReader *reader)
{
    uint32_t low = toolkit_state_read_u32(reader);
    uint32_t high = toolkit_state_read_u32(reader);
    uint64_t bits = ((uint64_t)high << 32) | (uint64_t)low;
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int toolkit_state_read_count(ToolkitStateReader *reader, int maximum)
{
    uint32_t count = toolkit_state_read_u32(reader);
    if (reader->failed || count > (uint32_t)maximum) {
        reader->failed = 1;
        return 0;
    }
    return (int)count;
}

static uint32_t toolkit_state_checksum(const uint8_t *data, size_t length)
{
    uint32_t hash = 2166136261u;
    for (size_t index = 0; index < length; index++) {
        hash ^= data[index];
        hash *= 16777619u;
    }
    return hash;
}

/* Every snapshot field in a fixed, deterministic little-endian order. */
static void toolkit_state_write_payload(ToolkitStateWriter *writer,
                                        const ToolkitStateSnapshot *snapshot, uint32_t player)
{
    toolkit_state_write_u32(writer, player);
    toolkit_state_write_i32(writer, snapshot->mission_id);
    toolkit_state_write_f64(writer, snapshot->x);
    toolkit_state_write_f64(writer, snapshot->y);
    toolkit_state_write_f64(writer, snapshot->z);
    toolkit_state_write_f32(writer, snapshot->pitch);
    toolkit_state_write_f32(writer, snapshot->yaw);
    toolkit_state_write_f32(writer, snapshot->health_damage);
    toolkit_state_write_f32(writer, snapshot->health_max);
    toolkit_state_write_u32(writer, snapshot->player_state);
    toolkit_state_write_u32(writer, snapshot->player_dead);
    toolkit_state_write_u32(writer, snapshot->player_crouching);
    toolkit_state_write_i32(writer, snapshot->flow_request);
    toolkit_state_write_i32(writer, snapshot->cheat_health);
    toolkit_state_write_i32(writer, snapshot->cheat_ammo);
    toolkit_state_write_i32(writer, snapshot->cheat_magz);
    toolkit_state_write_i32(writer, snapshot->cheat_anaconda);
    toolkit_state_write_i32(writer, snapshot->cheat_alarm);
    toolkit_state_write_i32(writer, snapshot->cheat_scamera);
    toolkit_state_write_i32(writer, snapshot->slow_percent);
    toolkit_state_write_u32(writer, (uint32_t)snapshot->weapon_count);
    for (int index = 0; index < snapshot->weapon_count; index++) {
        const ToolkitStateWeapon *weapon = &snapshot->weapons[index];
        toolkit_state_write_i32(writer, weapon->slot);
        toolkit_state_write_i32(writer, weapon->weapon_id);
        toolkit_state_write_i32(writer, weapon->loaded);
        toolkit_state_write_i32(writer, weapon->ammo_type);
        toolkit_state_write_i32(writer, weapon->fire_timer);
        toolkit_state_write_i32(writer, weapon->burst_count);
        toolkit_state_write_i32(writer, weapon->fire_flag);
        toolkit_state_write_f32(writer, weapon->fire_anim);
    }
    toolkit_state_write_u8(writer, (uint8_t)(snapshot->weapon_machine.present ? 1 : 0));
    if (snapshot->weapon_machine.present) {
        toolkit_state_write_i32(writer, snapshot->weapon_machine.state);
        toolkit_state_write_i32(writer, snapshot->weapon_machine.input);
        toolkit_state_write_i32(writer, snapshot->weapon_machine.timer);
        toolkit_state_write_i32(writer, snapshot->weapon_machine.timer_frame);
        toolkit_state_write_i32(writer, snapshot->weapon_machine.anim_frame);
        toolkit_state_write_i32(writer, snapshot->weapon_machine.anim_request);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->objective_count);
    for (int index = 0; index < snapshot->objective_count; index++) {
        toolkit_state_write_i32(writer, snapshot->objectives[index].complete);
        toolkit_state_write_i32(writer, snapshot->objectives[index].failed);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->ammo_count);
    for (int index = 0; index < snapshot->ammo_count; index++) {
        toolkit_state_write_i32(writer, snapshot->ammo[index].id);
        toolkit_state_write_i32(writer, snapshot->ammo[index].count);
        toolkit_state_write_i32(writer, snapshot->ammo[index].limit);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->vehicle_count);
    for (int index = 0; index < snapshot->vehicle_count; index++) {
        toolkit_state_write_i32(writer, snapshot->vehicles[index].task_id);
        toolkit_state_write_i32(writer, snapshot->vehicles[index].type_id);
        toolkit_state_write_bytes(writer, snapshot->vehicles[index].state,
                                  TOOLKIT_STATE_VEHICLE_BYTES);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->animcam_count);
    for (int index = 0; index < snapshot->animcam_count; index++) {
        toolkit_state_write_i32(writer, snapshot->animcams[index].task_id);
        toolkit_state_write_bytes(writer, snapshot->animcams[index].state,
                                  TOOLKIT_STATE_ANIMCAM_BYTES);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->task_count);
    for (int index = 0; index < snapshot->task_count; index++) {
        toolkit_state_write_i32(writer, snapshot->tasks[index].id);
        toolkit_state_write_i32(writer, snapshot->tasks[index].type);
    }
    toolkit_state_write_u32(writer, (uint32_t)snapshot->enemy_count);
    for (int index = 0; index < snapshot->enemy_count; index++) {
        const ToolkitStateEnemy *enemy = &snapshot->enemies[index];
        toolkit_state_write_i32(writer, enemy->task_id);
        toolkit_state_write_i32(writer, enemy->type_id);
        toolkit_state_write_f64(writer, enemy->state.x);
        toolkit_state_write_f64(writer, enemy->state.y);
        toolkit_state_write_f64(writer, enemy->state.z);
        toolkit_state_write_f32(writer, enemy->state.damage);
        toolkit_state_write_f32(writer, enemy->state.max_damage);
        toolkit_state_write_i32(writer, enemy->state.state);
        toolkit_state_write_i32(writer, enemy->state.dead);
        toolkit_state_write_i32(writer, enemy->state.dead_state);
        toolkit_state_write_i32(writer, enemy->state.crouching);
        toolkit_state_write_i32(writer, enemy->state.team);
        toolkit_state_write_f32(writer, enemy->state.yaw);
        toolkit_state_write_u8(writer, (uint8_t)(enemy->yaw_present ? 1 : 0));
        toolkit_state_write_u32(writer, (uint32_t)enemy->ammo_count);
        for (int ammo_index = 0; ammo_index < enemy->ammo_count; ammo_index++) {
            toolkit_state_write_i32(writer, enemy->ammo[ammo_index].id);
            toolkit_state_write_i32(writer, enemy->ammo[ammo_index].count);
            toolkit_state_write_i32(writer, enemy->ammo[ammo_index].limit);
        }
        toolkit_state_write_u32(writer, (uint32_t)enemy->weapon_count);
        for (int weapon_index = 0; weapon_index < enemy->weapon_count; weapon_index++) {
            const ToolkitStateEnemyWeapon *weapon = &enemy->weapons[weapon_index];
            toolkit_state_write_i32(writer, weapon->slot);
            toolkit_state_write_i32(writer, weapon->weapon_id);
            toolkit_state_write_i32(writer, weapon->ammo_type);
            toolkit_state_write_i32(writer, weapon->loaded);
            toolkit_state_write_i32(writer, weapon->fire_timer);
            toolkit_state_write_i32(writer, weapon->burst_count);
            toolkit_state_write_i32(writer, weapon->fire_flag);
            toolkit_state_write_f32(writer, weapon->fire_anim);
        }
    }
}

static int toolkit_state_read_payload(ToolkitStateReader *reader, ToolkitStateSnapshot *snapshot)
{
    snapshot->mission_id = toolkit_state_read_i32(reader);
    snapshot->x = toolkit_state_read_f64(reader);
    snapshot->y = toolkit_state_read_f64(reader);
    snapshot->z = toolkit_state_read_f64(reader);
    snapshot->pitch = toolkit_state_read_f32(reader);
    snapshot->yaw = toolkit_state_read_f32(reader);
    snapshot->health_damage = toolkit_state_read_f32(reader);
    snapshot->health_max = toolkit_state_read_f32(reader);
    snapshot->player_state = toolkit_state_read_u32(reader);
    snapshot->player_dead = toolkit_state_read_u32(reader);
    snapshot->player_crouching = toolkit_state_read_u32(reader);
    snapshot->flow_request = toolkit_state_read_i32(reader);
    snapshot->cheat_health = toolkit_state_read_i32(reader);
    snapshot->cheat_ammo = toolkit_state_read_i32(reader);
    snapshot->cheat_magz = toolkit_state_read_i32(reader);
    snapshot->cheat_anaconda = toolkit_state_read_i32(reader);
    snapshot->cheat_alarm = toolkit_state_read_i32(reader);
    snapshot->cheat_scamera = toolkit_state_read_i32(reader);
    snapshot->slow_percent = toolkit_state_read_i32(reader);
    snapshot->weapon_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_WEAPONS);
    for (int index = 0; index < snapshot->weapon_count; index++) {
        ToolkitStateWeapon *weapon = &snapshot->weapons[index];
        weapon->slot = toolkit_state_read_i32(reader);
        weapon->weapon_id = toolkit_state_read_i32(reader);
        weapon->loaded = toolkit_state_read_i32(reader);
        weapon->ammo_type = toolkit_state_read_i32(reader);
        weapon->fire_timer = toolkit_state_read_i32(reader);
        weapon->burst_count = toolkit_state_read_i32(reader);
        weapon->fire_flag = toolkit_state_read_i32(reader);
        weapon->fire_anim = toolkit_state_read_f32(reader);
    }
    snapshot->weapon_machine.present = toolkit_state_read_u8(reader) ? 1 : 0;
    if (snapshot->weapon_machine.present) {
        snapshot->weapon_machine.state = toolkit_state_read_i32(reader);
        snapshot->weapon_machine.input = toolkit_state_read_i32(reader);
        snapshot->weapon_machine.timer = toolkit_state_read_i32(reader);
        snapshot->weapon_machine.timer_frame = toolkit_state_read_i32(reader);
        snapshot->weapon_machine.anim_frame = toolkit_state_read_i32(reader);
        snapshot->weapon_machine.anim_request = toolkit_state_read_i32(reader);
    }
    snapshot->objective_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_OBJECTIVES);
    for (int index = 0; index < snapshot->objective_count; index++) {
        snapshot->objectives[index].complete = toolkit_state_read_i32(reader);
        snapshot->objectives[index].failed = toolkit_state_read_i32(reader);
    }
    snapshot->ammo_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_AMMO);
    for (int index = 0; index < snapshot->ammo_count; index++) {
        snapshot->ammo[index].id = toolkit_state_read_i32(reader);
        snapshot->ammo[index].count = toolkit_state_read_i32(reader);
        snapshot->ammo[index].limit = toolkit_state_read_i32(reader);
    }
    snapshot->vehicle_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_VEHICLES);
    for (int index = 0; index < snapshot->vehicle_count; index++) {
        snapshot->vehicles[index].task_id = toolkit_state_read_i32(reader);
        snapshot->vehicles[index].type_id = toolkit_state_read_i32(reader);
        const uint8_t *state =
            toolkit_state_read_bytes(reader, TOOLKIT_STATE_VEHICLE_BYTES);
        if (state)
            memcpy(snapshot->vehicles[index].state, state, TOOLKIT_STATE_VEHICLE_BYTES);
    }
    snapshot->animcam_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_ANIMCAMS);
    for (int index = 0; index < snapshot->animcam_count; index++) {
        snapshot->animcams[index].task_id = toolkit_state_read_i32(reader);
        const uint8_t *state =
            toolkit_state_read_bytes(reader, TOOLKIT_STATE_ANIMCAM_BYTES);
        if (state)
            memcpy(snapshot->animcams[index].state, state, TOOLKIT_STATE_ANIMCAM_BYTES);
    }
    snapshot->task_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_TASKS);
    for (int index = 0; index < snapshot->task_count; index++) {
        snapshot->tasks[index].id = toolkit_state_read_i32(reader);
        snapshot->tasks[index].type = toolkit_state_read_i32(reader);
    }
    snapshot->enemy_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_ENEMIES);
    for (int index = 0; index < snapshot->enemy_count; index++) {
        ToolkitStateEnemy *enemy = &snapshot->enemies[index];
        enemy->task_id = toolkit_state_read_i32(reader);
        enemy->type_id = toolkit_state_read_i32(reader);
        enemy->state.x = toolkit_state_read_f64(reader);
        enemy->state.y = toolkit_state_read_f64(reader);
        enemy->state.z = toolkit_state_read_f64(reader);
        enemy->state.damage = toolkit_state_read_f32(reader);
        enemy->state.max_damage = toolkit_state_read_f32(reader);
        enemy->state.state = toolkit_state_read_i32(reader);
        enemy->state.dead = toolkit_state_read_i32(reader);
        enemy->state.dead_state = toolkit_state_read_i32(reader);
        enemy->state.crouching = toolkit_state_read_i32(reader);
        enemy->state.team = toolkit_state_read_i32(reader);
        enemy->state.yaw = toolkit_state_read_f32(reader);
        enemy->yaw_present = toolkit_state_read_u8(reader) ? 1 : 0;
        enemy->ammo_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_AMMO);
        for (int ammo_index = 0; ammo_index < enemy->ammo_count; ammo_index++) {
            enemy->ammo[ammo_index].id = toolkit_state_read_i32(reader);
            enemy->ammo[ammo_index].count = toolkit_state_read_i32(reader);
            enemy->ammo[ammo_index].limit = toolkit_state_read_i32(reader);
        }
        enemy->weapon_count = toolkit_state_read_count(reader, TOOLKIT_STATE_MAX_WEAPONS);
        for (int weapon_index = 0; weapon_index < enemy->weapon_count; weapon_index++) {
            ToolkitStateEnemyWeapon *weapon = &enemy->weapons[weapon_index];
            weapon->slot = toolkit_state_read_i32(reader);
            weapon->weapon_id = toolkit_state_read_i32(reader);
            weapon->ammo_type = toolkit_state_read_i32(reader);
            weapon->loaded = toolkit_state_read_i32(reader);
            weapon->fire_timer = toolkit_state_read_i32(reader);
            weapon->burst_count = toolkit_state_read_i32(reader);
            weapon->fire_flag = toolkit_state_read_i32(reader);
            weapon->fire_anim = toolkit_state_read_f32(reader);
        }
    }
    return !reader->failed;
}

static int toolkit_state_write_file(const ToolkitStateSnapshot *snapshot, uint32_t player)
{
    const char *path = toolkit_state_path();
    ToolkitStateWriter payload;
    memset(&payload, 0, sizeof(payload));
    toolkit_state_write_payload(&payload, snapshot, player);
    if (payload.failed) {
        free(payload.data);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-state: out of host memory serializing the save");
        return 0;
    }
    ToolkitStateWriter file;
    memset(&file, 0, sizeof(file));
    toolkit_state_write_bytes(&file, TOOLKIT_STATE_MAGIC, TOOLKIT_STATE_MAGIC_SIZE);
    toolkit_state_write_u32(&file, (uint32_t)TOOLKIT_STATE_VERSION);
    toolkit_state_write_string(&file, TOOLKIT_STATE_HEADER_TEXT);
    toolkit_state_write_u32(&file, (uint32_t)payload.size);
    toolkit_state_write_u32(&file, toolkit_state_checksum(payload.data, payload.size));
    toolkit_state_write_bytes(&file, payload.data, payload.size);
    free(payload.data);
    if (file.failed) {
        free(file.data);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-state: out of host memory serializing the save");
        return 0;
    }
    FILE *output = fopen(path, "wb");
    if (!output) {
        free(file.data);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: cannot write %s", path);
        return 0;
    }
    int ok = fwrite(file.data, 1u, file.size, output) == file.size;
    if (fclose(output) != 0)
        ok = 0;
    free(file.data);
    if (!ok)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: save to %s failed", path);
    return ok;
}

int toolkit_state_save_now(void)
{
    if (!toolkit_state_enabled()) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: save ignored (enable [toolkit] state)");
        return 0;
    }
    uint32_t player = toolkit_state_player();
    if (!player) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: no player to save");
        toolkit_status_message("State save failed: no player");
        return 0;
    }
    double x = 0.0, y = 0.0, z = 0.0;
    if (!Guest_HumanPosition(player, &x, &y, &z)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: cannot read the player position");
        toolkit_status_message("State save failed: no position");
        return 0;
    }
    ToolkitStateSnapshot *snapshot = (ToolkitStateSnapshot *)calloc(1, sizeof(*snapshot));
    if (!snapshot) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: out of host memory");
        toolkit_status_message("State save failed");
        return 0;
    }
    snapshot->x = x * TOOLKIT_POSITION_SCALE;
    snapshot->y = y * TOOLKIT_POSITION_SCALE;
    snapshot->z = z * TOOLKIT_POSITION_SCALE;
    snapshot->player_state = (uint32_t)Human_GetState((Human *)(uintptr_t)player);
    snapshot->player_dead = Human_IsDead((int32_t)player);
    snapshot->player_crouching = (uint32_t)Human_IsCrouching((Human *)(uintptr_t)player);
    snapshot->mission_id = Guest_MissionId();
    snapshot->flow_request = -1;
    uint32_t flow = toolkit_state_call("Flow_Get", 0, NULL);
    if (flow) {
        uint32_t flow_request = 0u;
        if (Guest_MemoryReadU32(flow + 0x2Cu, &flow_request))
            snapshot->flow_request = (int)flow_request;
    }
    snapshot->objective_count = Guest_ObjectiveCount();
    for (int index = 0; index < snapshot->objective_count; index++) {
        GuestObjectiveState objective;
        if (!Guest_ObjectiveStateRead(index, &objective)) {
            snapshot->objective_count = index;
            break;
        }
        snapshot->objectives[index].complete = objective.complete;
        snapshot->objectives[index].failed = objective.failed;
    }
    Guest_HumanAngles(player, &snapshot->pitch, &snapshot->yaw);
    Human_GetHealth((Human *)(uintptr_t)player, &snapshot->health_damage, &snapshot->health_max);
    int32_t ammo[TOOLKIT_STATE_MAX_AMMO * 3];
    int ammo_count = 0;
    if (Guest_HumanAmmoList(player, ammo, TOOLKIT_STATE_MAX_AMMO, &ammo_count)) {
        snapshot->ammo_count = ammo_count;
        for (int index = 0; index < ammo_count; index++) {
            snapshot->ammo[index].id = ammo[index * 3];
            snapshot->ammo[index].count = ammo[index * 3 + 1];
            snapshot->ammo[index].limit = ammo[index * 3 + 2];
        }
    }
    int32_t weapon_ids[TOOLKIT_STATE_MAX_WEAPONS] = { 0 };
    int32_t weapon_loaded[TOOLKIT_STATE_MAX_WEAPONS] = { 0 };
    Guest_HumanWeaponSlots(player, weapon_ids, weapon_loaded, TOOLKIT_STATE_MAX_WEAPONS);
    for (int slot = 0; slot < TOOLKIT_STATE_MAX_WEAPONS; slot++) {
        if (weapon_ids[slot] <= 0)
            continue;
        GuestWeaponState weapon_state;
        if (!Guest_HumanWeaponStateRead(player, slot, &weapon_state))
            continue;
        ToolkitStateWeapon *weapon = &snapshot->weapons[snapshot->weapon_count++];
        weapon->slot = slot;
        weapon->weapon_id = weapon_state.weapon_id;
        weapon->loaded = weapon_state.loaded;
        weapon->ammo_type = weapon_state.ammo_type;
        weapon->fire_timer = weapon_state.fire_timer;
        weapon->burst_count = weapon_state.burst_count;
        weapon->fire_flag = weapon_state.fire_flag;
        weapon->fire_anim = weapon_state.fire_anim;
    }
    const HumanPlayer *player_machine = (const HumanPlayer *)(uintptr_t)player;
    int weapon_machine_state = Human_GetWeaponState(player_machine);
    if (weapon_machine_state >= 0) {
        snapshot->weapon_machine.present = 1;
        snapshot->weapon_machine.state = weapon_machine_state;
        snapshot->weapon_machine.input = (int)Human_GetWeaponInput(player_machine);
        snapshot->weapon_machine.timer = Human_GetWeaponTimer(player_machine);
        snapshot->weapon_machine.timer_frame = Human_GetWeaponTimerFrame(player_machine);
        snapshot->weapon_machine.anim_frame = Human_GetWeaponAnimFrame(player_machine);
        snapshot->weapon_machine.anim_request = Human_GetWeaponAnimRequest(player_machine);
    }
    toolkit_state_read_cheats(snapshot);
    toolkit_state_capture_world(snapshot);

    int ok = toolkit_state_write_file(snapshot, player);
    if (!ok) {
        free(snapshot);
        toolkit_status_message("State save failed");
        return 0;
    }
    toolkit_state_written = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: saved mission %d player %.2f %.2f %.2f pitch %.3f yaw %.3f "
                   "health %.3f/%.3f ammo %d weapons %d vehicles %d animcams %d tasks %d "
                   "enemies %d to %s",
                   snapshot->mission_id, snapshot->x, snapshot->y, snapshot->z,
                   (double)snapshot->pitch, (double)snapshot->yaw,
                   (double)snapshot->health_damage, (double)snapshot->health_max,
                   snapshot->ammo_count, snapshot->weapon_count, snapshot->vehicle_count,
                   snapshot->animcam_count, snapshot->task_count, snapshot->enemy_count,
                   toolkit_state_path());
    free(snapshot);
    toolkit_status_message("State saved");
    return 1;
}

static void toolkit_state_finalize_restore(ToolkitStateSnapshot *snapshot, uint32_t player,
                                           int restored);
static void toolkit_state_apply_snapshot(ToolkitStateSnapshot *snapshot, uint32_t player);

static void toolkit_state_finalize_restore(ToolkitStateSnapshot *snapshot, uint32_t player,
                                           int restored)
{
    if (player && snapshot->ammo_count > 0) {
        int32_t triples[TOOLKIT_STATE_MAX_AMMO * 3];
        for (int index = 0; index < snapshot->ammo_count; index++) {
            triples[index * 3] = snapshot->ammo[index].id;
            triples[index * 3 + 1] = snapshot->ammo[index].count;
            triples[index * 3 + 2] = snapshot->ammo[index].limit;
        }
        Guest_HumanSetAmmoList(player, triples, snapshot->ammo_count);
    }
    toolkit_menu_after_state_load();
    rt_log_cat_now(RT_CAT_CORE, restored ? RT_LOG_INFO : RT_LOG_WARN,
                   "toolkit-state: loaded mission %d player %.2f %.2f %.2f pitch %.3f yaw %.3f "
                   "health %.3f/%.3f ammo %d weapons %d vehicles %d animcams %d enemies %d (%s)",
                   snapshot->mission_id, snapshot->x, snapshot->y, snapshot->z,
                   (double)snapshot->pitch, (double)snapshot->yaw,
                   (double)snapshot->health_damage, (double)snapshot->health_max,
                   snapshot->ammo_count, snapshot->weapon_count, snapshot->vehicle_count,
                   snapshot->animcam_count, snapshot->enemy_count,
                   restored ? "state restored" : "no player to restore");
    toolkit_status_message(restored ? "State loaded" : "State load failed");
}

static void toolkit_state_apply_snapshot(ToolkitStateSnapshot *snapshot, uint32_t player)
{
    toolkit_cheat_health(snapshot->cheat_health);
    toolkit_cheat_ammo(snapshot->cheat_ammo);
    toolkit_cheat_magz(snapshot->cheat_magz);
    toolkit_cheat_anaconda(snapshot->cheat_anaconda);
    toolkit_cheat_alarm(snapshot->cheat_alarm);
    toolkit_cheat_scamera(snapshot->cheat_scamera);
    toolkit_cheat_slow(snapshot->slow_percent);
    int restored = 0;
    if (player) {
        Human_SetHealth((Human *)(uintptr_t)player, snapshot->health_damage, snapshot->health_max);
        Guest_HumanSetAngles(player, snapshot->pitch, snapshot->yaw);
        restored = Guest_HumanSetPosition(player, snapshot->x * IGI_WORLD_METRES, snapshot->y * IGI_WORLD_METRES,
                                          snapshot->z * IGI_WORLD_METRES);
        if (restored)
            Guest_HumanSetAlive(player);
    }
    if (snapshot->objective_count > 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: %d mission objective state(s) captured in the save as "
                       "context (the mission script recomputes completion each frame)",
                       snapshot->objective_count);
    if (snapshot->flow_request >= 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: saved flow request %d (context only)",
                       snapshot->flow_request);
    int vehicles = toolkit_state_restore_vehicles(snapshot);
    int animcams = toolkit_state_restore_animcams(snapshot);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: restored mission %d position %d vehicle(s) %d animcam(s) %d",
                   snapshot->mission_id, restored, vehicles, animcams);
    int weapons = 0;
    for (int index = 0; player && index < snapshot->weapon_count; index++) {
        int slot = snapshot->weapons[index].slot;
        int weapon_id = snapshot->weapons[index].weapon_id;
        int loaded = snapshot->weapons[index].loaded;
        if (slot < 0 || slot >= TOOLKIT_STATE_MAX_WEAPONS || weapon_id <= 0)
            continue;
        uint32_t type_argument = (uint32_t)weapon_id;
        if (!toolkit_state_call("WeaponType_Find", 1, &type_argument))
            continue;
        uint32_t gun_arguments[5] = { player, 0u, (uint32_t)weapon_id,
                                      (uint32_t)(loaded > 0 ? loaded : 1), 1u };
        uint32_t weapon = toolkit_state_call("Gun_New", 5, gun_arguments);
        if (weapon && Guest_HumanInstallWeapon(player, slot, weapon, loaded)) {
            GuestWeaponState weapon_state;
            memset(&weapon_state, 0, sizeof(weapon_state));
            weapon_state.present = 1;
            weapon_state.weapon_id = weapon_id;
            weapon_state.ammo_type = snapshot->weapons[index].ammo_type;
            weapon_state.loaded = loaded;
            weapon_state.fire_timer = snapshot->weapons[index].fire_timer;
            weapon_state.burst_count = snapshot->weapons[index].burst_count;
            weapon_state.fire_flag = snapshot->weapons[index].fire_flag;
            weapon_state.fire_anim = snapshot->weapons[index].fire_anim;
            Guest_HumanWeaponStateWrite(player, slot, &weapon_state);
            weapons++;
        }
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-state: restored %d weapon(s)", weapons);
    if (player && snapshot->weapon_machine.present) {
        HumanPlayer *player_machine = (HumanPlayer *)(uintptr_t)player;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: weapon state machine before state %d input 0x%X "
                       "timer %d/%d anim %d/%d",
                       Human_GetWeaponState(player_machine),
                       (unsigned)Human_GetWeaponInput(player_machine),
                       Human_GetWeaponTimer(player_machine),
                       Human_GetWeaponTimerFrame(player_machine),
                       Human_GetWeaponAnimFrame(player_machine),
                       Human_GetWeaponAnimRequest(player_machine));
        Human_SetWeaponInput(player_machine, (uint32_t)snapshot->weapon_machine.input);
        Human_SetWeaponTimer(player_machine,
                             snapshot->weapon_machine.timer < 0 ? 0 : snapshot->weapon_machine.timer);
        Human_SetWeaponTimerFrame(
            player_machine,
            snapshot->weapon_machine.timer_frame < 0 ? 0 : snapshot->weapon_machine.timer_frame);
        Human_SetWeaponAnimFrame(
            player_machine,
            snapshot->weapon_machine.anim_frame < 0 ? 0 : snapshot->weapon_machine.anim_frame);
        Human_SetWeaponAnimRequest(
            player_machine,
            snapshot->weapon_machine.anim_request < 0 ? 0
                                                       : snapshot->weapon_machine.anim_request);
        Human_SetWeaponState(player_machine, snapshot->weapon_machine.state);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: weapon state machine after state %d input 0x%X "
                       "timer %d/%d anim %d/%d",
                       Human_GetWeaponState(player_machine),
                       (unsigned)Human_GetWeaponInput(player_machine),
                       Human_GetWeaponTimer(player_machine),
                       Human_GetWeaponTimerFrame(player_machine),
                       Human_GetWeaponAnimFrame(player_machine),
                       Human_GetWeaponAnimRequest(player_machine));
    }
    int enemies = 0;
    int enemy_yaws = 0;
    int enemy_ammo_pools = 0;
    int enemy_weapons = 0;
    if (snapshot->enemy_count > 0) {
        int human_type = toolkit_state_task_type("Human");
        int player_type = toolkit_state_task_type("HumanPlayer");
        for (int index = 0; index < snapshot->enemy_count; index++) {
            uint32_t id_argument = (uint32_t)snapshot->enemies[index].task_id;
            uint32_t task = toolkit_state_call("Task_FindById", 1, &id_argument);
            if (!task)
                continue;
            uint16_t type = 0;
            if (!Guest_TaskType(task, &type))
                continue;
            if (human_type > 0) {
                uint32_t human_arguments[2] = { type, (uint32_t)human_type };
                if (!toolkit_state_call("TaskType_IsA", 2, human_arguments))
                    continue;
            }
            if (player_type > 0) {
                uint32_t player_arguments[2] = { type, (uint32_t)player_type };
                if (toolkit_state_call("TaskType_IsA", 2, player_arguments))
                    continue;
            }
            if (player && task == player)
                continue;
            const ToolkitStateEnemy *saved_enemy = &snapshot->enemies[index];
            GuestHumanState before;
            int have_before = Guest_HumanStateRead(task, &before);
            if (have_before)
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                               "toolkit-state: enemy[%d] task %d before pos %.2f %.2f %.2f "
                               "health %.3f/%.3f state %d dead %d crouch %d yaw %.3f",
                               index, saved_enemy->task_id, before.x, before.y, before.z,
                               (double)before.damage, (double)before.max_damage, before.state,
                               before.dead, before.crouching, (double)before.yaw);
            if (have_before && before.dead && !saved_enemy->state.dead) {
                /* The enemy was killed after the save: never resurrect it by
                 * writing the saved alive state over the live dead task. */
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                               "toolkit-state: enemy[%d] task %d is dead in the live world and "
                               "alive in the save; kept dead",
                               index, saved_enemy->task_id);
                continue;
            }
            GuestHumanState restored_state = saved_enemy->state;
            uint32_t state_enter = 0u;
            if (have_before) {
                if (toolkit_state_guard_state_animation(task, index, restored_state.state))
                    state_enter = Guest_HumanStatePrepare(task, restored_state.state);
                if (!state_enter) {
                    /* No usable state-table handler/animation: keep the live
                     * animation/AI state machine fields rather than forcing a
                     * state whose enter animation was never set up. */
                    restored_state.state = before.state;
                    restored_state.dead_state = before.dead_state;
                    restored_state.crouching = before.crouching;
                }
            }
            if (Guest_HumanStateWrite(task, &restored_state)) {
                enemies++;
                if (state_enter) {
                    uint32_t enter_arguments[2] = { task + 0x2ecu, task };
                    toolkit_state_call_address(state_enter, 2, enter_arguments);
                }
                if (saved_enemy->yaw_present) {
                    uint32_t yaw_bits = 0;
                    memcpy(&yaw_bits, &saved_enemy->state.yaw, sizeof(yaw_bits));
                    uint32_t yaw_arguments[2] = { task, yaw_bits };
                    toolkit_state_call("Human_SetYaw", 2, yaw_arguments);
                    enemy_yaws++;
                }
                if (saved_enemy->ammo_count > 0) {
                    int32_t enemy_ammo[TOOLKIT_STATE_MAX_AMMO * 3];
                    for (int ammo_index = 0; ammo_index < saved_enemy->ammo_count; ammo_index++) {
                        enemy_ammo[ammo_index * 3] = saved_enemy->ammo[ammo_index].id;
                        enemy_ammo[ammo_index * 3 + 1] = saved_enemy->ammo[ammo_index].count;
                        enemy_ammo[ammo_index * 3 + 2] = saved_enemy->ammo[ammo_index].limit;
                    }
                    if (Guest_HumanSetAmmoList(task, enemy_ammo, saved_enemy->ammo_count))
                        enemy_ammo_pools++;
                }
                for (int weapon_index = 0; weapon_index < saved_enemy->weapon_count;
                     weapon_index++) {
                    const ToolkitStateEnemyWeapon *saved_weapon =
                        &saved_enemy->weapons[weapon_index];
                    GuestWeaponState current_weapon;
                    if (!Guest_HumanWeaponStateRead(task, saved_weapon->slot, &current_weapon) ||
                        current_weapon.weapon_id != saved_weapon->weapon_id)
                        continue;
                    /* Magazine count only: the live weapon animation/timer/burst
                     * fields belong to the live AI state machine and forcing
                     * the saved ones can leave the next gun tick inconsistent. */
                    current_weapon.loaded = saved_weapon->loaded;
                    if (Guest_HumanWeaponStateWrite(task, saved_weapon->slot, &current_weapon))
                        enemy_weapons++;
                }
            }
            GuestHumanState after;
            if (have_before && Guest_HumanStateRead(task, &after))
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                               "toolkit-state: enemy[%d] task %d after pos %.2f %.2f %.2f "
                               "health %.3f/%.3f state %d dead %d crouch %d yaw %.3f",
                               index, saved_enemy->task_id, after.x, after.y, after.z,
                               (double)after.damage, (double)after.max_damage, after.state,
                               after.dead, after.crouching, (double)after.yaw);
        }
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: restored %d enemy task(s), %d enemy facing(s), %d enemy ammo "
                   "pool(s), %d enemy weapon(s)",
                   enemies, enemy_yaws, enemy_ammo_pools, enemy_weapons);
    toolkit_state_finalize_restore(snapshot, player, restored);
    free(snapshot);
}

static int toolkit_state_finish_restart_load(void)
{
    if (!toolkit_state_restart_pending)
        return 0;
    if (rt_loading_screen_serial() == toolkit_state_restart_serial)
        return 0;
    ToolkitStateSnapshot *snapshot = toolkit_state_restart_snapshot;
    toolkit_state_restart_snapshot = NULL;
    toolkit_state_restart_pending = 0;
    if (!snapshot)
        return 0;
    if (snapshot->mission_id > 0 && snapshot->mission_id != Guest_MissionId()) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-state: restarted mission %d does not match saved mission %d",
                       Guest_MissionId(), snapshot->mission_id);
        toolkit_status_message("State load failed: different level");
        free(snapshot);
        return 1;
    }
    uint32_t player = toolkit_state_player();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: level restarted; applying the saved mission %d state",
                   snapshot->mission_id);
    toolkit_state_apply_snapshot(snapshot, player);
    return 1;
}

/* Read a binary snapshot.  Returns 1 when loaded, 0 when there is no file at
 * the path, and -1 when the file is not a snapshot in the current binary
 * format (a legacy text save, a truncated file or a bad checksum). */
static int toolkit_state_read_file(const char *path, ToolkitStateSnapshot *snapshot)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    int valid = 1;
    long file_size = 0;
    uint8_t *bytes = NULL;
    if (fseek(file, 0, SEEK_END) == 0 && (file_size = ftell(file)) > 0 &&
        file_size <= (long)TOOLKIT_STATE_MAX_FILE_BYTES && fseek(file, 0, SEEK_SET) == 0)
        bytes = (uint8_t *)malloc((size_t)file_size);
    if (!bytes || fread(bytes, 1u, (size_t)file_size, file) != (size_t)file_size)
        valid = 0;
    if (fclose(file) != 0)
        valid = 0;
    if (valid) {
        ToolkitStateReader header = { bytes, (size_t)file_size, 0u, 0 };
        const uint8_t *magic = toolkit_state_read_bytes(&header, TOOLKIT_STATE_MAGIC_SIZE);
        if (!magic || memcmp(magic, TOOLKIT_STATE_MAGIC, TOOLKIT_STATE_MAGIC_SIZE) != 0)
            valid = 0;
        uint32_t version = toolkit_state_read_u32(&header);
        if (valid && version != TOOLKIT_STATE_VERSION)
            valid = 0;
        uint32_t header_length = toolkit_state_read_u32(&header);
        if (valid &&
            (header.failed || header_length != (uint32_t)strlen(TOOLKIT_STATE_HEADER_TEXT)))
            valid = 0;
        const uint8_t *header_text =
            valid ? toolkit_state_read_bytes(&header, header_length) : NULL;
        if (valid &&
            (!header_text ||
             memcmp(header_text, TOOLKIT_STATE_HEADER_TEXT, header_length) != 0))
            valid = 0;
        uint32_t payload_length = toolkit_state_read_u32(&header);
        uint32_t payload_checksum = toolkit_state_read_u32(&header);
        if (valid && (header.failed || payload_length != header.size - header.offset))
            valid = 0;
        const uint8_t *payload_bytes =
            valid ? toolkit_state_read_bytes(&header, payload_length) : NULL;
        if (valid && (!payload_bytes ||
                      toolkit_state_checksum(payload_bytes, payload_length) != payload_checksum))
            valid = 0;
        if (valid) {
            ToolkitStateReader payload = { payload_bytes, payload_length, 0u, 0 };
            uint32_t saved_player = toolkit_state_read_u32(&payload);
            (void)saved_player;
            if (payload.failed || !toolkit_state_read_payload(&payload, snapshot) ||
                payload.offset != payload.size)
                valid = 0;
        }
    }
    free(bytes);
    if (!valid) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-state: %s is an unsupported or invalid save file "
                       "(binary format %d expected)",
                       path, TOOLKIT_STATE_VERSION);
        toolkit_status_message("State load failed: unsupported save");
        return -1;
    }
    return 1;
}

int toolkit_state_load_now(void)
{
    if (!toolkit_state_enabled()) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: load ignored (enable [toolkit] state)");
        return 0;
    }
    if (toolkit_state_restart_pending) {
        if (rt_loading_screen_serial() == toolkit_state_restart_serial)
            return 0;
        return toolkit_state_finish_restart_load();
    }
    const char *path = toolkit_state_path();
    ToolkitStateSnapshot *snapshot = (ToolkitStateSnapshot *)calloc(1, sizeof(*snapshot));
    if (!snapshot) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: out of host memory");
        toolkit_status_message("State load failed");
        return 0;
    }
    snapshot->slow_percent = 100;
    snapshot->health_max = 1.0f;
    for (int index = 0; index < TOOLKIT_STATE_MAX_VEHICLES; index++)
        snapshot->vehicles[index].type_id = -1;
    int read_result = toolkit_state_read_file(path, snapshot);
    if (read_result <= 0) {
        free(snapshot);
        if (read_result == 0) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: no save file at %s", path);
            toolkit_status_message("State load failed: no save file");
        }
        return 0;
    }
    uint32_t player = toolkit_state_player();
    if (snapshot->mission_id > 0 && snapshot->mission_id != Guest_MissionId()) {
        /* The retail mission-switch flow (Game_RunHandler) is not an active
         * native; driving Flow_SetRequest/Task_Delete from the message pump
         * crashes the engine (measured), so a save from another mission is
         * refused with a clear message instead of a partial restore. */
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-state: save is from mission %d, current mission is %d; not "
                       "switching levels",
                       snapshot->mission_id, Guest_MissionId());
        toolkit_status_message("State load failed: different level");
        free(snapshot);
        return 0;
    }
    int force_restart = toolkit_state_force_restart;
    toolkit_state_force_restart = 0;
    if (force_restart || !player || Human_IsDead((int32_t)player)) {
        unsigned serial = rt_loading_screen_serial();
        if (toolkit_console_request_restart() != 0) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-state: player is dead and the level restart could not be "
                           "requested; save not applied");
            toolkit_status_message("State load failed: restart unavailable");
            free(snapshot);
            return 0;
        }
        toolkit_state_restart_snapshot = snapshot;
        toolkit_state_restart_serial = serial;
        toolkit_state_restart_pending = 1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       force_restart
                           ? "toolkit-state: Load Game restarting mission %d before applying "
                             "the saved state"
                           : "toolkit-state: player is dead; restarting mission %d before "
                             "applying the saved state",
                       snapshot->mission_id);
        toolkit_status_message(force_restart ? "Load Game: restarting level"
                                             : "State load: restarting level");
        return 1;
    }
    toolkit_state_apply_snapshot(snapshot, player);
    return 1;
}

int toolkit_state_tick(void)
{
    int save = toolkit_state_save_pending;
    int load = toolkit_state_load_pending;
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 0;
    if (save) {
        toolkit_state_save_now();
        return 1;
    }
    if (load) {
        toolkit_state_load_now();
        return 1;
    }
    if (toolkit_state_restart_pending)
        return toolkit_state_finish_restart_load();
    return 0;
}
