/* Reversed Mods - advanced edition (IGI_MODS_ADVANCED): Weapons and Player
 * Controls pages.  See runtime/include/toolkit_menu_weapons.h.
 *
 * Weapons: Selected Weapon Info, Reset Weapon Animation, Cycle Weapon, Draw
 * Weapon Animation, Equip All Weapons and Weapon Events, driving the recovered
 * weapon natives by symbol through the guest dispatcher.
 * Player Controls: the six HumanPlayer_LoadParameters physics fields from
 * LOCAL:humanplayer/humanplayer.qsc (move scale, jump speed, jump height, air
 * speed, damage scale, fence damage) plus Reset Player Damage, Snap Player To
 * Ground, Player Status and Player Collision on/off from the recovered Human
 * natives, and Save Player Physics / Read Humanplayer backed by
 * player-physics.ini in the game directory.
 *
 * The basic edition compiles an empty translation unit and never registers the
 * pages or their console commands. */
#if defined(IGI_MODS_ADVANCED)

#include "toolkit_menu_weapons.h"
#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "runtime.h"
#include "../../src/typed_globals.h"
#include "../../src/human/human.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOOLKIT_WEAPONS_PHYSICS_FILE "player-physics.ini"
#define TOOLKIT_WEAPONS_EQUIP_MAX 64
#define TOOLKIT_WEAPONS_EQUIP_AMOUNT 200
#define TOOLKIT_WEAPONS_GUN_ID_OFFSET 0x100u
#define TOOLKIT_WEAPONS_GUN_ROUNDS_OFFSET 0x144u
#define TOOLKIT_WEAPONS_HUMAN_SLOTS_OFFSET 0x4c4u
#define TOOLKIT_WEAPONS_HUMAN_SLOTS 3

static int toolkit_weapons_captured;
static int toolkit_weapons_entered[TOOLKIT_WEAPONS_PARAM_COUNT];
static double toolkit_weapons_value[TOOLKIT_WEAPONS_PARAM_COUNT];
static float toolkit_weapons_stock[TOOLKIT_WEAPONS_PARAM_COUNT];
static int toolkit_weapons_equip_ids[TOOLKIT_WEAPONS_EQUIP_MAX];
static int toolkit_weapons_equip_count;
static int toolkit_weapons_equip_next;

static const char *const toolkit_weapons_param_keys[TOOLKIT_WEAPONS_PARAM_COUNT] = {
    "move_speed", "jump_speed", "jump_height", "air_speed", "damage_scale", "fence_damage"
};

/* ---- guest dispatch helpers ------------------------------------------------ */

static uint32_t toolkit_weapons_call(const char *name, int argument_count,
                                     const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static uint32_t toolkit_weapons_player(void)
{
    uint32_t player_index = 0u;
    return toolkit_weapons_call("Game_GetPlayer", 1, &player_index);
}

/* ---- Player Controls physics (HumanPlayer_LoadParameters globals) --------- */

/* Jump and air speeds are stored in engine units; the authored qvm value is
 * km/h and the page shows km/h x10.  The conversion factor is the two static
 * constants next to the globals (the same pair project-igi-mod-base reads),
 * falling back to the raw value when the constants are not initialised. */
static float toolkit_weapons_kmh_scale(void)
{
    float scale = kVelScale * kRise;
    return scale != 0.0f ? scale : 1.0f;
}

static int toolkit_weapons_is_speed(int param)
{
    return param == TOOLKIT_WEAPONS_PARAM_JUMP_SPEED ||
           param == TOOLKIT_WEAPONS_PARAM_JUMP_HEIGHT ||
           param == TOOLKIT_WEAPONS_PARAM_AIR_SPEED;
}

static float *toolkit_weapons_param_slot(int param)
{
    switch (param) {
    case TOOLKIT_WEAPONS_PARAM_MOVE_SCALE:
        return &gMoveScale;
    case TOOLKIT_WEAPONS_PARAM_JUMP_SPEED:
        return &gJumpSpeed;
    case TOOLKIT_WEAPONS_PARAM_JUMP_HEIGHT:
        return &gJumpUp;
    case TOOLKIT_WEAPONS_PARAM_AIR_SPEED:
        return &gHumanAirSpeed;
    case TOOLKIT_WEAPONS_PARAM_DAMAGE_SCALE:
        return &gMaxDamage;
    case TOOLKIT_WEAPONS_PARAM_FENCE_DAMAGE:
        return &gFenceDamage;
    default:
        return NULL;
    }
}

static double toolkit_weapons_display_from_raw(int param, float raw)
{
    if (toolkit_weapons_is_speed(param))
        return (double)(raw / toolkit_weapons_kmh_scale()) * 10.0;
    return (double)raw * 100.0;
}

static float toolkit_weapons_raw_from_display(int param, double displayed)
{
    if (toolkit_weapons_is_speed(param))
        return (float)(displayed / 10.0) * toolkit_weapons_kmh_scale();
    return (float)(displayed / 100.0);
}

static void toolkit_weapons_capture(void)
{
    if (!g_mem)
        return;
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
        float *slot = toolkit_weapons_param_slot(param);
        if (slot)
            toolkit_weapons_stock[param] = *slot;
    }
    toolkit_weapons_captured = 1;
}

static int toolkit_weapons_player_set(int param, double displayed)
{
    float *slot = toolkit_weapons_param_slot(param);
    if (!slot || displayed < 0.0 || !g_mem)
        return 0;
    if (!toolkit_weapons_captured)
        toolkit_weapons_capture();
    toolkit_weapons_value[param] = displayed;
    toolkit_weapons_entered[param] = 1;
    *slot = toolkit_weapons_raw_from_display(param, displayed);
    return 1;
}

double toolkit_menu_weapons_player_display(int param)
{
    float *slot = toolkit_weapons_param_slot(param);
    if (!slot || !g_mem)
        return 0.0;
    if (toolkit_weapons_entered[param])
        return toolkit_weapons_value[param];
    return toolkit_weapons_display_from_raw(param, *slot);
}

int toolkit_menu_weapons_player_entered(void)
{
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++)
        if (toolkit_weapons_entered[param])
            return 1;
    return 0;
}

int toolkit_menu_weapons_player_apply(void)
{
    if (!g_mem)
        return 0;
    if (!toolkit_weapons_captured)
        toolkit_weapons_capture();
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
        float *slot = toolkit_weapons_param_slot(param);
        if (slot && toolkit_weapons_entered[param])
            *slot = toolkit_weapons_raw_from_display(param, toolkit_weapons_value[param]);
    }
    toolkit_status_message("Player physics applied");
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: player controls applied");
    return 1;
}

void toolkit_menu_weapons_player_reset(void)
{
    if (!g_mem || !toolkit_weapons_captured)
        return;
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
        float *slot = toolkit_weapons_param_slot(param);
        if (slot)
            *slot = toolkit_weapons_stock[param];
    }
    memset(toolkit_weapons_entered, 0, sizeof(toolkit_weapons_entered));
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: player controls reset to stock");
}

int toolkit_menu_weapons_player_reload(void)
{
    uint32_t address = src_symbol_address("HumanPlayer_LoadParameters");
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0;
    guest_call(context, address, 0, NULL);
    memset(toolkit_weapons_entered, 0, sizeof(toolkit_weapons_entered));
    toolkit_weapons_captured = 0;
    toolkit_weapons_capture();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-weapons: HumanPlayer_LoadParameters reloaded");
    return 1;
}

int toolkit_menu_weapons_input_text(int input_id, const char *text)
{
    int param = input_id - TOOLKIT_MENU_INPUT_MOVE_SPEED;
    if (param < 0 || param >= TOOLKIT_WEAPONS_PARAM_COUNT || !text || !*text)
        return 0;
    char *end = NULL;
    double value = strtod(text, &end);
    while (end && (*end == ' ' || *end == '\t'))
        end++;
    if (end == text || (end && *end) || value < 0.0)
        return 0;
    if (!toolkit_weapons_player_set(param, value))
        return 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: player control %d = %.1f",
                   param, value);
    return 1;
}

void toolkit_menu_weapons_capture(void)
{
    if (toolkit_menu_weapons_player_entered())
        return;
    toolkit_weapons_capture();
}

/* ---- physics persistence --------------------------------------------------- */

const char *toolkit_menu_weapons_physics_path(void)
{
    static char path[1200];
    snprintf(path, sizeof(path), "%s/%s", g_game_dir[0] ? g_game_dir : ".",
             TOOLKIT_WEAPONS_PHYSICS_FILE);
    return path;
}

int toolkit_menu_weapons_save_physics(void)
{
    if (!g_mem)
        return 0;
    if (!toolkit_weapons_captured)
        toolkit_weapons_capture();
    FILE *file = fopen(toolkit_menu_weapons_physics_path(), "w");
    if (!file)
        return 0;
    fprintf(file, "# Reversed Mods advanced edition: Player Controls physics\n");
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++)
        fprintf(file, "%s=%.1f\n", toolkit_weapons_param_keys[param],
                toolkit_menu_weapons_player_display(param));
    fclose(file);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: player physics saved to %s",
                   toolkit_menu_weapons_physics_path());
    return 1;
}

int toolkit_menu_weapons_read_physics(void)
{
    FILE *file = fopen(toolkit_menu_weapons_physics_path(), "r");
    if (!file)
        return 0;
    char line[128];
    int loaded = 0;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        char *equals = strchr(line, '=');
        if (!equals)
            continue;
        *equals = '\0';
        char *value_text = equals + 1;
        char *end = NULL;
        double value = strtod(value_text, &end);
        if (end == value_text || value < 0.0)
            continue;
        for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
            if (strcmp(line, toolkit_weapons_param_keys[param]) != 0)
                continue;
            if (toolkit_weapons_player_set(param, value))
                loaded++;
            break;
        }
    }
    fclose(file);
    if (loaded <= 0)
        return 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: player physics read from %s",
                   toolkit_menu_weapons_physics_path());
    return 1;
}

/* ---- Weapons actions ------------------------------------------------------- */

static int toolkit_weapons_report(const char *message)
{
    toolkit_status_message(message);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: %s", message);
    return 1;
}

static uint32_t toolkit_weapons_held_task(void)
{
    uint32_t player = toolkit_weapons_player();
    if (!player)
        return 0u;
    for (int slot = 0; slot < TOOLKIT_WEAPONS_HUMAN_SLOTS; slot++) {
        uint32_t arguments[2] = { player + TOOLKIT_WEAPONS_HUMAN_SLOTS_OFFSET, (uint32_t)slot };
        uint32_t task = toolkit_weapons_call("WeaponSlots_Get", 2, arguments);
        if (task)
            return task;
    }
    return 0u;
}

static int toolkit_weapons_info(void)
{
    uint32_t task = toolkit_weapons_held_task();
    if (!task)
        return toolkit_weapons_report("Weapon: no weapon in hand");
    uint32_t task_argument[1] = { task };
    int32_t task_id = (int32_t)toolkit_weapons_call("Task_GetId", 1, task_argument);
    uint32_t gun_id = 0u;
    uint32_t rounds = 0u;
    Guest_MemoryReadU32(task + TOOLKIT_WEAPONS_GUN_ID_OFFSET, &gun_id);
    Guest_MemoryReadU32(task + TOOLKIT_WEAPONS_GUN_ROUNDS_OFFSET, &rounds);
    char message[192];
    snprintf(message, sizeof(message), "Weapon #%d: gun %u rounds %u", (int)task_id, gun_id, rounds);
    return toolkit_weapons_report(message);
}

static int toolkit_weapons_animation(const char *symbol, uint32_t animation)
{
    uint32_t player = toolkit_weapons_player();
    if (!player)
        return toolkit_weapons_report("Weapon: player is not live");
    uint32_t arguments[2] = { player, animation };
    toolkit_weapons_call(symbol, 2, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: %s(%u)", symbol, animation);
    return 1;
}

static int toolkit_weapons_events(void)
{
    unsigned fire = toolkit_weapons_call("Weapon_GetFireEvent", 0, NULL) & 0xffu;
    unsigned type = toolkit_weapons_call("Weapon_GetTypeEvent", 0, NULL) & 0xffu;
    unsigned trigger = toolkit_weapons_call("Weapon_GetTriggerEvent", 0, NULL) & 0xffu;
    unsigned state = toolkit_weapons_call("Weapon_GetStateEvent", 0, NULL) & 0xffu;
    unsigned move = toolkit_weapons_call("Weapon_GetMoveEvent", 0, NULL) & 0xffu;
    char message[192];
    snprintf(message, sizeof(message), "Weapon events: fire %u type %u trigger %u state %u move %u",
             fire, type, trigger, state, move);
    return toolkit_weapons_report(message);
}

static void toolkit_weapons_equip_all(void)
{
    toolkit_weapons_equip_count = 0;
    toolkit_weapons_equip_next = 0;
    int count = (int)toolkit_weapons_call("WeaponType_GetCount", 0, NULL);
    if (count <= 0)
        return;
    if (count > TOOLKIT_WEAPONS_EQUIP_MAX)
        count = TOOLKIT_WEAPONS_EQUIP_MAX;
    for (int index = 0; index < count; index++) {
        uint32_t argument = (uint32_t)index;
        uint32_t entry = toolkit_weapons_call("WeaponType_Get", 1, &argument);
        uint32_t id = 0u;
        if (!entry || !Guest_MemoryReadU32(entry, &id) || id == 0u)
            continue;
        toolkit_weapons_equip_ids[toolkit_weapons_equip_count++] = (int)id;
    }
    if (toolkit_weapons_equip_count > 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-weapons: equipping all %d weapons over the next frames",
                       toolkit_weapons_equip_count);
}

void toolkit_menu_weapons_tick(void)
{
    if (toolkit_weapons_equip_next >= toolkit_weapons_equip_count)
        return;
    if (toolkit_cheat_weapon_pending())
        return;
    toolkit_cheat_weapon(toolkit_weapons_equip_ids[toolkit_weapons_equip_next++],
                         TOOLKIT_WEAPONS_EQUIP_AMOUNT);
    if (toolkit_weapons_equip_next >= toolkit_weapons_equip_count)
        toolkit_weapons_equip_count = toolkit_weapons_equip_next = 0;
}

/* ---- Player actions -------------------------------------------------------- */

static int toolkit_weapons_player_call(const char *symbol)
{
    uint32_t player = toolkit_weapons_player();
    if (!player)
        return toolkit_weapons_report("Player: not in a mission");
    uint32_t arguments[1] = { player };
    toolkit_weapons_call(symbol, 1, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-weapons: %s(player)", symbol);
    return 1;
}

static int toolkit_weapons_player_status(void)
{
    uint32_t player = toolkit_weapons_player();
    if (!player)
        return toolkit_weapons_report("Player: not in a mission");
    uint32_t arguments[1] = { player };
    int team = (int32_t)toolkit_weapons_call("Human_GetTeam", 1, arguments);
    int state = (int32_t)toolkit_weapons_call("Human_GetState", 1, arguments);
    int index = (int32_t)toolkit_weapons_call("Human_GetIndex", 1, arguments);
    uint8_t dead = (uint8_t)toolkit_weapons_call("Human_IsDead", 1, arguments);
    uint8_t crouching = (uint8_t)toolkit_weapons_call("Human_IsCrouching", 1, arguments);
    float damage = 0.0f, max_damage = 0.0f;
    int have_health = Human_GetHealth((Human *)(uintptr_t)player, &damage, &max_damage);
    char message[192];
    if (have_health)
        snprintf(message, sizeof(message),
                 "Player: team %d state %d index %d %s %s damage %.3f/%.3f", team, state,
                 index, dead ? "dead" : "alive", crouching ? "crouched" : "standing",
                 (double)damage, (double)max_damage);
    else
        snprintf(message, sizeof(message), "Player: team %d state %d index %d %s %s", team,
                 state, index, dead ? "dead" : "alive", crouching ? "crouched" : "standing");
    return toolkit_weapons_report(message);
}

/* ---- action dispatch ------------------------------------------------------- */

int toolkit_menu_weapons_run_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_WEAPON_INFO:
        return toolkit_weapons_info();
    case TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM:
        return toolkit_weapons_animation("Human_StopWeaponAnim", 0u);
    case TOOLKIT_MENU_ACTION_WEAPON_CYCLE:
        return toolkit_weapons_animation("HumanPlayer_CycleWeapon", 1u);
    case TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM:
        return toolkit_weapons_animation("HumanPlayer_RequestWeaponAnim", 2u);
    case TOOLKIT_MENU_ACTION_WEAPON_EVENTS:
        return toolkit_weapons_events();
    case TOOLKIT_MENU_ACTION_WEAPON_EQUIP_ALL:
        toolkit_weapons_equip_all();
        return toolkit_weapons_report("Equip All Weapons: queued");
    case TOOLKIT_MENU_ACTION_PLAYER_APPLY:
        return toolkit_menu_weapons_player_apply();
    case TOOLKIT_MENU_ACTION_PLAYER_RESET:
        toolkit_menu_weapons_player_reset();
        return toolkit_weapons_report("Player Controls: stock values");
    case TOOLKIT_MENU_ACTION_PLAYER_RELOAD:
        if (toolkit_menu_weapons_player_reload())
            return toolkit_weapons_report("Read Humanplayer: qvm values reloaded");
        return toolkit_weapons_report("Read Humanplayer: qvm unavailable");
    case TOOLKIT_MENU_ACTION_PLAYER_SAVE_PHYSICS:
        if (toolkit_menu_weapons_save_physics())
            return toolkit_weapons_report("Player physics: saved to player-physics.ini");
        return toolkit_weapons_report("Player physics: save failed");
    case TOOLKIT_MENU_ACTION_PLAYER_READ_PHYSICS:
        if (toolkit_menu_weapons_read_physics())
            return toolkit_weapons_report("Player physics: read from player-physics.ini");
        if (toolkit_menu_weapons_player_reload())
            return toolkit_weapons_report("Player physics: no saved file, reloaded qvm values");
        return toolkit_weapons_report("Player physics: nothing to read");
    case TOOLKIT_MENU_ACTION_PLAYER_RESET_DAMAGE:
        if (!toolkit_weapons_player_call("Human_ResetDamage"))
            return 0;
        return toolkit_weapons_report("Player damage reset");
    case TOOLKIT_MENU_ACTION_PLAYER_SNAP_GROUND:
        if (!toolkit_weapons_player_call("Human_SnapToGround"))
            return 0;
        return toolkit_weapons_report("Player snapped to ground");
    case TOOLKIT_MENU_ACTION_PLAYER_STATUS:
        return toolkit_weapons_player_status();
    case TOOLKIT_MENU_ACTION_PLAYER_COLLISION_ON:
        if (!toolkit_weapons_player_call("Human_EnableCollision"))
            return 0;
        return toolkit_weapons_report("Player collision enabled");
    case TOOLKIT_MENU_ACTION_PLAYER_COLLISION_OFF:
        if (!toolkit_weapons_player_call("Human_DisableCollision"))
            return 0;
        return toolkit_weapons_report("Player collision disabled");
    default:
        return 0;
    }
}

void toolkit_menu_weapons_reset(void)
{
    toolkit_weapons_equip_count = 0;
    toolkit_weapons_equip_next = 0;
    toolkit_menu_weapons_player_reset();
}

/* ---- pages ----------------------------------------------------------------- */

void toolkit_menu_weapons_define_pages(void)
{
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    if (root && root->row_count > 0 &&
        strcmp(root->rows[root->row_count - 1].label, "Resume") == 0) {
        /* Keep Resume as the last row: move it past the two new pages. */
        ToolkitMenuRow resume = root->rows[root->row_count - 1];
        root->row_count--;
        toolkit_menu_add_action(root, "Weapons", TOOLKIT_MENU_ACTION_OPEN_WEAPONS);
        toolkit_menu_add_action(root, "Player Controls", TOOLKIT_MENU_ACTION_OPEN_PLAYER);
        if (root->row_count < TOOLKIT_MENU_MAX_ROWS)
            root->rows[root->row_count++] = resume;
    }

    ToolkitMenuScreen *weapons =
        toolkit_menu_create_screen(toolkit_menu_weapons_screen_id(), "Weapons");
    if (weapons) {
        toolkit_menu_add_toggle(weapons, "Unlimited Ammo", TOOLKIT_MENU_TOGGLE_AMMO);
        toolkit_menu_add_list(weapons, "Weapon", TOOLKIT_MENU_LIST_WEAPONS);
        toolkit_menu_add_input(weapons, "Ammo Amount", TOOLKIT_MENU_INPUT_WEAPONS_AMMO);
        toolkit_menu_add_action(weapons, "Add Weapon", TOOLKIT_MENU_ACTION_WEAPON);
        toolkit_menu_add_action(weapons, "Selected Weapon Info", TOOLKIT_MENU_ACTION_WEAPON_INFO);
        toolkit_menu_add_action(weapons, "Reset Weapon Animation",
                                TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM);
        toolkit_menu_add_action(weapons, "Cycle Weapon", TOOLKIT_MENU_ACTION_WEAPON_CYCLE);
        toolkit_menu_add_action(weapons, "Draw Weapon Animation",
                                TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM);
        toolkit_menu_add_action(weapons, "Equip All Weapons", TOOLKIT_MENU_ACTION_WEAPON_EQUIP_ALL);
        toolkit_menu_add_action(weapons, "Weapon Events", TOOLKIT_MENU_ACTION_WEAPON_EVENTS);
        toolkit_menu_add_action(weapons, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(weapons, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *player =
        toolkit_menu_create_screen(toolkit_menu_player_screen_id(), "Player Controls");
    if (player) {
        toolkit_menu_add_input(player, "Move Speed (x100)", TOOLKIT_MENU_INPUT_MOVE_SPEED);
        toolkit_menu_add_input(player, "Jump Speed (km/h x10)", TOOLKIT_MENU_INPUT_JUMP_SPEED);
        toolkit_menu_add_input(player, "Jump Height (km/h x10)", TOOLKIT_MENU_INPUT_JUMP_HEIGHT);
        toolkit_menu_add_input(player, "Air Speed (km/h x10)", TOOLKIT_MENU_INPUT_AIR_SPEED);
        toolkit_menu_add_input(player, "Damage Scale (x100)", TOOLKIT_MENU_INPUT_DAMAGE_SCALE);
        toolkit_menu_add_input(player, "Fence Damage (x100)", TOOLKIT_MENU_INPUT_FENCE_DAMAGE);
        toolkit_menu_add_action(player, "Apply Player Controls", TOOLKIT_MENU_ACTION_PLAYER_APPLY);
        toolkit_menu_add_action(player, "Save Player Physics", TOOLKIT_MENU_ACTION_PLAYER_SAVE_PHYSICS);
        toolkit_menu_add_action(player, "Read Humanplayer", TOOLKIT_MENU_ACTION_PLAYER_READ_PHYSICS);
        toolkit_menu_add_action(player, "Reset Player Controls", TOOLKIT_MENU_ACTION_PLAYER_RESET);
        toolkit_menu_add_action(player, "Reset Player Damage",
                                TOOLKIT_MENU_ACTION_PLAYER_RESET_DAMAGE);
        toolkit_menu_add_action(player, "Snap Player To Ground",
                                TOOLKIT_MENU_ACTION_PLAYER_SNAP_GROUND);
        toolkit_menu_add_action(player, "Player Status", TOOLKIT_MENU_ACTION_PLAYER_STATUS);
        toolkit_menu_add_action(player, "Player Collision On",
                                TOOLKIT_MENU_ACTION_PLAYER_COLLISION_ON);
        toolkit_menu_add_action(player, "Player Collision Off",
                                TOOLKIT_MENU_ACTION_PLAYER_COLLISION_OFF);
        toolkit_menu_add_action(player, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(player, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }
}

/* ---- console commands ------------------------------------------------------ */

static int toolkit_weapons_console_ieq(const char *left, const char *right)
{
    if (!left || !right)
        return 0;
    while (*left && *right) {
        unsigned char a = (unsigned char)*left++;
        unsigned char b = (unsigned char)*right++;
        if (a >= 'A' && a <= 'Z')
            a = (unsigned char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (unsigned char)(b - 'A' + 'a');
        if (a != b)
            return 0;
    }
    return *left == '\0' && *right == '\0';
}

static const char *const toolkit_weapons_console_params[TOOLKIT_WEAPONS_PARAM_COUNT] = {
    "move", "jump", "height", "air", "damage", "fence"
};

static int toolkit_weapons_console_player(int token_count, char **tokens)
{
    if (token_count < 2)
        return -1;
    if (toolkit_weapons_console_ieq(tokens[1], "status"))
        return toolkit_weapons_player_status() ? 0 : -1;
    if (toolkit_weapons_console_ieq(tokens[1], "reset")) {
        toolkit_menu_weapons_player_reset();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player controls reset");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "reload")) {
        if (!toolkit_menu_weapons_player_reload())
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player reload done");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "save")) {
        if (!toolkit_menu_weapons_save_physics())
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player physics saved");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "read")) {
        if (!toolkit_menu_weapons_read_physics())
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player physics read");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "resetdamage")) {
        if (!toolkit_weapons_player_call("Human_ResetDamage"))
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player damage reset");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "snap")) {
        if (!toolkit_weapons_player_call("Human_SnapToGround"))
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player snapped to ground");
        return 0;
    }
    if (toolkit_weapons_console_ieq(tokens[1], "collision")) {
        if (token_count != 3)
            return -1;
        const char *symbol = toolkit_weapons_console_ieq(tokens[2], "off")
                                 ? "Human_DisableCollision"
                                 : "Human_EnableCollision";
        if (!toolkit_weapons_player_call(symbol))
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player collision %s",
                       toolkit_weapons_console_ieq(tokens[2], "off") ? "off" : "on");
        return 0;
    }
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
        if (!toolkit_weapons_console_ieq(tokens[1], toolkit_weapons_console_params[param]))
            continue;
        if (token_count != 3)
            return -1;
        char *end = NULL;
        double value = strtod(tokens[2], &end);
        if (end == tokens[2] || (end && *end))
            return -1;
        if (!toolkit_weapons_player_set(param, value))
            return -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: player %s = %.1f", tokens[1],
                       value);
        return 0;
    }
    return -1;
}

static int toolkit_weapons_console_weapons(int token_count, char **tokens)
{
    if (token_count < 2)
        return -1;
    if (toolkit_weapons_console_ieq(tokens[1], "info"))
        return toolkit_weapons_info() ? 0 : -1;
    if (toolkit_weapons_console_ieq(tokens[1], "events"))
        return toolkit_weapons_events() ? 0 : -1;
    if (toolkit_weapons_console_ieq(tokens[1], "equipall")) {
        toolkit_weapons_equip_all();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: equip all weapons queued");
        return 0;
    }
    const char *symbol = NULL;
    if (toolkit_weapons_console_ieq(tokens[1], "stopanim")) {
        symbol = "Human_StopWeaponAnim";
    } else if (toolkit_weapons_console_ieq(tokens[1], "cycle")) {
        symbol = "HumanPlayer_CycleWeapon";
    } else if (toolkit_weapons_console_ieq(tokens[1], "drawanim")) {
        symbol = "HumanPlayer_RequestWeaponAnim";
    }
    if (!symbol)
        return -1;
    uint32_t player = toolkit_weapons_player();
    if (!player)
        return -1;
    uint32_t arguments[2] = { player, 1u };
    toolkit_weapons_call(symbol, 2, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: weapons %s done", tokens[1]);
    return 0;
}

int toolkit_menu_weapons_console_command(const char *command, int token_count, char **tokens,
                                         int *handled)
{
    if (handled)
        *handled = 0;
    if (!command || !tokens)
        return -1;
    if (toolkit_weapons_console_ieq(command, "player")) {
        if (handled)
            *handled = 1;
        int result = toolkit_weapons_console_player(token_count, tokens);
        if (result != 0)
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: player needs move|jump|height|air|damage|fence <value> | "
                           "status | snap | collision on|off | resetdamage | reload | reset | "
                           "save | read");
        return result;
    }
    if (toolkit_weapons_console_ieq(command, "weapons")) {
        if (handled)
            *handled = 1;
        int result = toolkit_weapons_console_weapons(token_count, tokens);
        if (result != 0)
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: weapons needs info|cycle|stopanim|drawanim|"
                           "equipall|events");
        return result;
    }
    return -1;
}

#endif
