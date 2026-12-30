/* Reversed Mods - experimental save/load: heuristic state snapshot.
 *
 * What the scan of the recovered C11 natives showed is reachable through
 * existing first-party code:
 *   - the player entity via Game_GetPlayer (src/core);
 *   - its position via the Human position fields read by the toolkit's
 *     Guest_HumanPosition accessor (src/toolkit_guest.c; the same fields
 *     Human_GetEyePos reads, without the eye-height offset);
 *   - the toolkit cheat gates (host-side flags in toolkit_cheats.c);
 *   - the engine's per-object SaveState/LoadState handlers for the vehicle
 *     family: the task tree is enumerated through Task_FindById/Task_GetId,
 *     filtered with TaskType_IsA against TaskType_Find("Vehicle"), and the
 *     recovered Vehicle_SaveState/Vehicle_LoadState copy the vehicle state
 *     block through the engine's two-buffer state message.
 * The position write goes through the toolkit's first-party Guest accessor
 * (src/toolkit_guest.c) using the same 1/4096 fixed-point units as the
 * recovered Human position fields; Human_SendPosition, the game's own
 * position owner, is not an active native in the current bridge set, so the
 * restored position lands directly in the position fields the game reads.
 *
 * The recovered pipeline has no mission-level save driver: MenuWindow's
 * ForwardSave/ForwardLoad broadcast the save/load event over a menu subtree
 * and the vehicle/anim/anim-cam handlers exist per type, but nothing walks the
 * mission task tree, sizes and packs the blocks, or writes a file.  That
 * driver is what this module supplies, for the vehicle state that both its
 * SaveState and LoadState natives are active for.
 *
 * Not restorable with the recovered natives today (no getter/setter exists):
 * the damage/health accumulator, the weapon magazine/ammo pool and the weapon
 * slot task graph.  The file records the player state as read-only context and
 * the Experimental page says so.
 */
#include "toolkit_state.h"
#include "runtime.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "../../src/human/human.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOOLKIT_STATE_VERSION 1
#define TOOLKIT_STATE_MAGIC "IGISTAT1"

/* Vehicle state block layout from the recovered Vehicle_SaveState: 0x70 bytes
 * for the base Vehicle fields plus the 0x8-byte subclass tail (Car/Heli/Plane
 * write +0x70..+0x75, Train writes four dwords at the start of the block). */
#define TOOLKIT_STATE_VEHICLE_BYTES 0x78u
#define TOOLKIT_STATE_SECONDARY_BYTES 0x18u
#define TOOLKIT_STATE_MAX_VEHICLES 16
#define TOOLKIT_STATE_TASK_ID_LIMIT 0xFFFu

static int toolkit_state_save_pending;
static int toolkit_state_load_pending;
static int toolkit_state_written;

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
    toolkit_state_save_pending = 1;
}

void toolkit_state_request_load(void)
{
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 1;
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

typedef struct ToolkitStateVehicle {
    int task_id;
    uint8_t state[TOOLKIT_STATE_VEHICLE_BYTES];
} ToolkitStateVehicle;

typedef struct ToolkitStateSnapshot {
    double x, y, z;
    uint32_t player_state;
    uint32_t player_dead;
    uint32_t player_crouching;
    int cheat_health;
    int cheat_ammo;
    int cheat_magz;
    int cheat_anaconda;
    int slow_percent;
    int vehicle_count;
    ToolkitStateVehicle vehicles[TOOLKIT_STATE_MAX_VEHICLES];
} ToolkitStateSnapshot;

static void toolkit_state_read_cheats(ToolkitStateSnapshot *snapshot)
{
    snapshot->cheat_health = toolkit_cheat_health_enabled();
    snapshot->cheat_ammo = toolkit_cheat_ammo_enabled();
    snapshot->cheat_magz = toolkit_cheat_magz_enabled();
    snapshot->cheat_anaconda = toolkit_cheat_anaconda_enabled();
    snapshot->slow_percent = toolkit_cheat_slow_percent();
}

static void toolkit_state_hex_encode(const uint8_t *data, size_t length, char *out)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t index = 0; index < length; index++) {
        out[index * 2] = digits[data[index] >> 4];
        out[index * 2 + 1] = digits[data[index] & 0x0F];
    }
    out[length * 2] = '\0';
}

static int toolkit_state_hex_decode(const char *text, uint8_t *out, size_t length)
{
    if (!text || strlen(text) != length * 2)
        return 0;
    for (size_t index = 0; index < length; index++) {
        int high, low;
        char a = text[index * 2], b = text[index * 2 + 1];
        high = (a >= '0' && a <= '9') ? a - '0' : (a >= 'a' && a <= 'f') ? a - 'a' + 10 : -1;
        low = (b >= '0' && b <= '9') ? b - '0' : (b >= 'a' && b <= 'f') ? b - 'a' + 10 : -1;
        if (high < 0 || low < 0)
            return 0;
        out[index] = (uint8_t)((high << 4) | low);
    }
    return 1;
}

/* The Vehicle task type id, looked up by its registered name; -1 when the
 * type registry is not up yet. */
static int toolkit_state_vehicle_type(void)
{
    static uint32_t type_name;
    if (!type_name)
        type_name = scratch_strdup_permanent("Vehicle");
    if (!type_name)
        return -1;
    uint32_t argument = type_name;
    return (int)(uint16_t)toolkit_state_call("TaskType_Find", 1, &argument);
}

/* Walk the task id table (0..0xFFF) and capture the state block of every
 * vehicle-family task through the recovered Vehicle_SaveState handler. */
static int toolkit_state_capture_vehicles(ToolkitStateSnapshot *snapshot)
{
    int vehicle_type = toolkit_state_vehicle_type();
    if (vehicle_type < 0)
        return 0;
    int count = 0;
    for (uint32_t id = 1u; id <= TOOLKIT_STATE_TASK_ID_LIMIT && count < TOOLKIT_STATE_MAX_VEHICLES;
         id++) {
        uint32_t id_argument = id;
        uint32_t task = toolkit_state_call("Task_FindById", 1, &id_argument);
        if (!task)
            continue;
        uint16_t type = 0;
        if (!Guest_TaskType(task, &type))
            continue;
        uint32_t is_a_arguments[2] = { type, (uint32_t)vehicle_type };
        if (!toolkit_state_call("TaskType_IsA", 2, is_a_arguments))
            continue;
        uint32_t primary = heap_alloc(TOOLKIT_STATE_VEHICLE_BYTES);
        uint32_t secondary = heap_alloc(TOOLKIT_STATE_SECONDARY_BYTES);
        uint32_t message = heap_alloc(16u);
        if (!primary || !secondary || !message) {
            if (primary)
                heap_free(primary);
            if (secondary)
                heap_free(secondary);
            if (message)
                heap_free(message);
            continue;
        }
        Guest_MemoryWriteU32(message, primary);
        Guest_MemoryWriteU32(message + 8u, secondary);
        uint32_t save_arguments[2] = { task, message };
        toolkit_state_call("Vehicle_SaveState", 2, save_arguments);
        int captured = Guest_MemoryReadBytes(primary, snapshot->vehicles[count].state,
                                             TOOLKIT_STATE_VEHICLE_BYTES);
        uint32_t task_argument = task;
        int task_id = (int)toolkit_state_call("Task_GetId", 1, &task_argument);
        if (captured) {
            snapshot->vehicles[count].task_id = task_id >= 0 ? task_id : (int)id;
            count++;
        }
        heap_free(primary);
        heap_free(secondary);
        heap_free(message);
    }
    snapshot->vehicle_count = count;
    return count;
}

static int toolkit_state_restore_vehicles(const ToolkitStateSnapshot *snapshot)
{
    int vehicle_type = toolkit_state_vehicle_type();
    if (vehicle_type < 0)
        return 0;
    int restored = 0;
    for (int index = 0; index < snapshot->vehicle_count; index++) {
        uint32_t id_argument = (uint32_t)snapshot->vehicles[index].task_id;
        uint32_t task = toolkit_state_call("Task_FindById", 1, &id_argument);
        if (!task)
            continue;
        uint16_t type = 0;
        if (!Guest_TaskType(task, &type))
            continue;
        uint32_t is_a_arguments[2] = { type, (uint32_t)vehicle_type };
        if (!toolkit_state_call("TaskType_IsA", 2, is_a_arguments))
            continue;
        uint32_t primary = heap_alloc(TOOLKIT_STATE_VEHICLE_BYTES);
        uint32_t secondary = heap_alloc(TOOLKIT_STATE_SECONDARY_BYTES);
        uint32_t message = heap_alloc(16u);
        if (!primary || !secondary || !message) {
            if (primary)
                heap_free(primary);
            if (secondary)
                heap_free(secondary);
            if (message)
                heap_free(message);
            continue;
        }
        Guest_MemoryWriteBytes(primary, snapshot->vehicles[index].state,
                               TOOLKIT_STATE_VEHICLE_BYTES);
        Guest_MemoryFill(secondary, TOOLKIT_STATE_SECONDARY_BYTES, 0);
        Guest_MemoryWriteU32(message, primary);
        Guest_MemoryWriteU32(message + 8u, secondary);
        uint32_t load_arguments[2] = { task, message };
        toolkit_state_call("Vehicle_LoadState", 2, load_arguments);
        restored++;
        heap_free(primary);
        heap_free(secondary);
        heap_free(message);
    }
    return restored;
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
        return 0;
    }
    double x = 0.0, y = 0.0, z = 0.0;
    if (!Guest_HumanPosition(player, &x, &y, &z)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: cannot read the player position");
        return 0;
    }
    ToolkitStateSnapshot *snapshot = (ToolkitStateSnapshot *)calloc(1, sizeof(*snapshot));
    if (!snapshot) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: out of host memory");
        return 0;
    }
    snapshot->x = x * TOOLKIT_POSITION_SCALE;
    snapshot->y = y * TOOLKIT_POSITION_SCALE;
    snapshot->z = z * TOOLKIT_POSITION_SCALE;
    snapshot->player_state = (uint32_t)Human_GetState((Human *)(uintptr_t)player);
    snapshot->player_dead = Human_IsDead((int32_t)player);
    snapshot->player_crouching = (uint32_t)Human_IsCrouching((Human *)(uintptr_t)player);
    toolkit_state_read_cheats(snapshot);
    toolkit_state_capture_vehicles(snapshot);

    const char *path = toolkit_state_path();
    FILE *file = fopen(path, "w");
    if (!file) {
        free(snapshot);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: cannot write %s", path);
        return 0;
    }
    int ok = fprintf(file,
                     "# Reversed Mods experimental save (heuristic snapshot)\n"
                     "magic=%s\n"
                     "version=%d\n"
                     "player_entity=0x%08X\n"
                     "x=%.6f\n"
                     "y=%.6f\n"
                     "z=%.6f\n"
                     "player_state=0x%08X\n"
                     "player_dead=%u\n"
                     "player_crouching=%u\n"
                     "cheat_health=%d\n"
                     "cheat_ammo=%d\n"
                     "cheat_magz=%d\n"
                     "cheat_anaconda=%d\n"
                     "slow_percent=%d\n"
                     "vehicle_count=%d\n",
                     TOOLKIT_STATE_MAGIC, TOOLKIT_STATE_VERSION, player, snapshot->x, snapshot->y,
                     snapshot->z, snapshot->player_state, snapshot->player_dead,
                     snapshot->player_crouching, snapshot->cheat_health, snapshot->cheat_ammo,
                     snapshot->cheat_magz, snapshot->cheat_anaconda, snapshot->slow_percent,
                     snapshot->vehicle_count) > 0;
    char hex[TOOLKIT_STATE_VEHICLE_BYTES * 2 + 1];
    for (int index = 0; ok && index < snapshot->vehicle_count; index++) {
        toolkit_state_hex_encode(snapshot->vehicles[index].state, TOOLKIT_STATE_VEHICLE_BYTES,
                                 hex);
        ok = fprintf(file, "vehicle.%d.id=%d\nvehicle.%d.state=%s\n", index,
                     snapshot->vehicles[index].task_id, index, hex) > 0;
    }
    if (fclose(file) != 0)
        ok = 0;
    if (!ok) {
        free(snapshot);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: save to %s failed", path);
        return 0;
    }
    toolkit_state_written = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: saved player %.2f %.2f %.2f (state=%08X dead=%u) and %d "
                   "vehicle(s) to %s",
                   snapshot->x, snapshot->y, snapshot->z, snapshot->player_state,
                   snapshot->player_dead, snapshot->vehicle_count, path);
    free(snapshot);
    return 1;
}

static int toolkit_state_parse_line(const char *line, ToolkitStateSnapshot *snapshot,
                                    int *has_magic, int *version)
{
    char key[64];
    char value[1024];
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\0')
        return 1;
    if (sscanf(line, "%63[^=]=%1023s", key, value) != 2)
        return 0;
    if (strcmp(key, "magic") == 0) {
        *has_magic = strcmp(value, TOOLKIT_STATE_MAGIC) == 0;
    } else if (strcmp(key, "version") == 0) {
        *version = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "x") == 0) {
        snapshot->x = strtod(value, NULL);
    } else if (strcmp(key, "y") == 0) {
        snapshot->y = strtod(value, NULL);
    } else if (strcmp(key, "z") == 0) {
        snapshot->z = strtod(value, NULL);
    } else if (strcmp(key, "player_state") == 0) {
        snapshot->player_state = (uint32_t)strtoul(value, NULL, 0);
    } else if (strcmp(key, "player_dead") == 0) {
        snapshot->player_dead = (uint32_t)strtoul(value, NULL, 10);
    } else if (strcmp(key, "player_crouching") == 0) {
        snapshot->player_crouching = (uint32_t)strtoul(value, NULL, 10);
    } else if (strcmp(key, "cheat_health") == 0) {
        snapshot->cheat_health = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_ammo") == 0) {
        snapshot->cheat_ammo = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_magz") == 0) {
        snapshot->cheat_magz = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_anaconda") == 0) {
        snapshot->cheat_anaconda = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "slow_percent") == 0) {
        snapshot->slow_percent = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "vehicle_count") == 0) {
        int count = (int)strtol(value, NULL, 10);
        if (count < 0 || count > TOOLKIT_STATE_MAX_VEHICLES)
            return 0;
        snapshot->vehicle_count = count;
    } else if (strncmp(key, "vehicle.", 8) == 0) {
        int index = 0;
        char field[32];
        if (sscanf(key + 8, "%d.%31s", &index, field) != 2 || index < 0 ||
            index >= TOOLKIT_STATE_MAX_VEHICLES)
            return 0;
        if (strcmp(field, "id") == 0) {
            snapshot->vehicles[index].task_id = (int)strtol(value, NULL, 10);
        } else if (strcmp(field, "state") == 0) {
            if (!toolkit_state_hex_decode(value, snapshot->vehicles[index].state,
                                          TOOLKIT_STATE_VEHICLE_BYTES))
                return 0;
        }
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
    const char *path = toolkit_state_path();
    FILE *file = fopen(path, "r");
    if (!file) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: no save file at %s", path);
        return 0;
    }
    ToolkitStateSnapshot *snapshot = (ToolkitStateSnapshot *)calloc(1, sizeof(*snapshot));
    if (!snapshot) {
        fclose(file);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: out of host memory");
        return 0;
    }
    snapshot->slow_percent = 100;
    int has_magic = 0, version = 0, valid = 1;
    char line[4096];
    while (fgets(line, sizeof(line), file)) {
        if (!toolkit_state_parse_line(line, snapshot, &has_magic, &version)) {
            valid = 0;
            break;
        }
    }
    fclose(file);
    if (!valid || !has_magic || version != TOOLKIT_STATE_VERSION) {
        free(snapshot);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: %s is not a valid save file",
                       path);
        return 0;
    }
    toolkit_cheat_health(snapshot->cheat_health);
    toolkit_cheat_ammo(snapshot->cheat_ammo);
    toolkit_cheat_magz(snapshot->cheat_magz);
    toolkit_cheat_anaconda(snapshot->cheat_anaconda);
    toolkit_cheat_slow(snapshot->slow_percent);
    uint32_t player = toolkit_state_player();
    int restored = 0;
    if (player)
        restored = Guest_HumanSetPosition(player, snapshot->x * 4096.0, snapshot->y * 4096.0,
                                          snapshot->z * 4096.0);
    int vehicles = toolkit_state_restore_vehicles(snapshot);
    rt_log_cat_now(RT_CAT_CORE, restored ? RT_LOG_INFO : RT_LOG_WARN,
                   "toolkit-state: loaded player %.2f %.2f %.2f from %s (%s; %d vehicle(s) "
                   "restored; health, ammo and weapon slots are not restored)",
                   snapshot->x, snapshot->y, snapshot->z, path,
                   restored ? "position restored" : "no player to restore", vehicles);
    free(snapshot);
    return restored;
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
    return 0;
}
