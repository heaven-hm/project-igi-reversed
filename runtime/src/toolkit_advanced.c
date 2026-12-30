/* Reversed Mods - advanced edition pages (Camera, Vehicles, AI Controls).
 *
 * Only compiled into the advanced binary (-DIGI_MODS_ADVANCED=ON). Every
 * action calls a recovered US retail native through the guest dispatcher, so
 * the mods keep the first-party behaviour and the basic edition is untouched.
 */
#include "toolkit_advanced.h"

#if defined(IGI_MODS_ADVANCED)

#include "runtime.h"
#include "toolkit.h"
#include "toolkit_console.h"
#include "../../src/toolkit_guest.h"

#include <string.h>

#define TOOLKIT_ADVANCED_TASK_ID_LIMIT 0xFFFu
#define TOOLKIT_ADVANCED_CAMERA_THIRD_PERSON 2
#define TOOLKIT_ADVANCED_CAMERA_FIRST_PERSON 1

static int toolkit_advanced_third_person;
static int toolkit_advanced_npc_collision_disabled;

/* Case-insensitive token compare (same rule the console uses). */
static int toolkit_advanced_ieq(const char *left, const char *right)
{
    if (!left || !right)
        return 0;
    for (; *left && *right; left++, right++) {
        unsigned char a = (unsigned char)*left;
        unsigned char b = (unsigned char)*right;
        if (a >= 'A' && a <= 'Z')
            a = (unsigned char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (unsigned char)(b - 'A' + 'a');
        if (a != b)
            return 0;
    }
    return *left == *right;
}

/* Call a recovered native by symbol name through the guest dispatcher. */
static uint32_t toolkit_advanced_call(const char *name, int argument_count,
                                      const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static uint32_t toolkit_advanced_player(void)
{
    uint32_t player_index = 0u;
    return toolkit_advanced_call("Game_GetPlayer", 1, &player_index);
}

/* HumanViewCam writes the view mode into the player's Human (+0x4f0): 1 is
 * first person and 2 is third person. */
static int toolkit_advanced_set_camera_view(int third_person)
{
    uint32_t player = toolkit_advanced_player();
    if (!player)
        return 0;
    uint32_t arguments[2] = { player, (uint32_t)(third_person ? TOOLKIT_ADVANCED_CAMERA_THIRD_PERSON
                                                              : TOOLKIT_ADVANCED_CAMERA_FIRST_PERSON) };
    toolkit_advanced_call("HumanViewCam", 2, arguments);
    toolkit_advanced_third_person = third_person ? 1 : 0;
    return 1;
}

/* The registered task type id for a type name ("Vehicle"), or -1. */
static int toolkit_advanced_task_type(const char *name)
{
    uint32_t type_name = scratch_strdup_permanent(name);
    if (!type_name)
        return -1;
    return (int)(uint16_t)toolkit_advanced_call("TaskType_Find", 1, &type_name);
}

/* Walk the live task table and call `function_name` with the task of every
 * task whose type is-a `type`. Returns how many tasks were touched. */
static int toolkit_advanced_apply_to_type(uint32_t type, const char *function_name,
                                          int exclude_player)
{
    if (!type)
        return 0;
    int count = 0;
    for (uint32_t id = 1u; id <= TOOLKIT_ADVANCED_TASK_ID_LIMIT; id++) {
        uint32_t id_argument = id;
        uint32_t task = toolkit_advanced_call("Task_FindById", 1, &id_argument);
        if (!task)
            continue;
        uint16_t task_type = 0;
        if (!Guest_TaskType(task, &task_type))
            continue;
        uint32_t is_a_arguments[2] = { task_type, type };
        if (!toolkit_advanced_call("TaskType_IsA", 2, is_a_arguments))
            continue;
        if (exclude_player) {
            uint32_t player_arguments[1] = { task };
            if (toolkit_advanced_call("Human_IsPlayer", 1, player_arguments))
                continue;
        }
        uint32_t arguments[1] = { task };
        toolkit_advanced_call(function_name, 1, arguments);
        count++;
    }
    return count;
}

static int toolkit_advanced_vehicles(const char *function_name)
{
    int vehicle_type = toolkit_advanced_task_type("Vehicle");
    if (vehicle_type < 0)
        return 0;
    return toolkit_advanced_apply_to_type((uint32_t)vehicle_type, function_name, 0);
}

static int toolkit_advanced_npcs(const char *function_name)
{
    uint32_t human_type = (uint16_t)toolkit_advanced_call("Human_GetType", 0, NULL);
    if (!human_type)
        return 0;
    return toolkit_advanced_apply_to_type(human_type, function_name, 1);
}

static int toolkit_advanced_set_npc_collision(int disabled)
{
    int count = toolkit_advanced_npcs(disabled ? "Human_DisableCollision"
                                               : "Human_EnableCollision");
    toolkit_advanced_npc_collision_disabled = disabled ? 1 : 0;
    return count;
}

int toolkit_advanced_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_ADV_VEHICLES_EXPLODE: {
        int count = toolkit_advanced_vehicles("Car_Explode");
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: explode all vehicles %d found",
                       count);
        return count;
    }
    case TOOLKIT_MENU_ACTION_ADV_VEHICLES_RESET: {
        int count = toolkit_advanced_vehicles("Vehicle_ResetControls");
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-advanced: reset vehicle controls %d found", count);
        return count;
    }
    case TOOLKIT_MENU_ACTION_ADV_AI_RESET_DAMAGE: {
        int count = toolkit_advanced_npcs("Human_ResetDamage");
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: reset NPC damage %d found",
                       count);
        return count;
    }
    default:
        return -1;
    }
}

int toolkit_advanced_toggle_value(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON:
        return toolkit_advanced_third_person ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION:
        return toolkit_advanced_npc_collision_disabled ? 1 : 0;
    default:
        return -1;
    }
}

int toolkit_advanced_set_toggle(int toggle_id, int enabled)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON: {
        int ok = toolkit_advanced_set_camera_view(enabled ? 1 : 0);
        rt_log_cat_now(RT_CAT_CORE, ok ? RT_LOG_INFO : RT_LOG_WARN,
                       "toolkit-advanced: camera %s",
                       enabled ? "third person" : "first person");
        return ok;
    }
    case TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION: {
        int count = toolkit_advanced_set_npc_collision(enabled ? 1 : 0);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-advanced: NPC collision %s (%d NPC)",
                       enabled ? "disabled" : "enabled", count);
        return 1;
    }
    default:
        return 0;
    }
}

const char *toolkit_advanced_toggle_label(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON:
        return "Third Person";
    case TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION:
        return "Disable NPC Collision";
    default:
        return "Toggle";
    }
}

void toolkit_advanced_reset(void)
{
    if (toolkit_advanced_third_person)
        toolkit_advanced_set_camera_view(0);
    if (toolkit_advanced_npc_collision_disabled)
        toolkit_advanced_set_npc_collision(0);
    toolkit_advanced_third_person = 0;
    toolkit_advanced_npc_collision_disabled = 0;
}

void toolkit_advanced_define_pages(ToolkitMenuScreen *root)
{
    if (root) {
        toolkit_menu_add_action(root, "Camera", TOOLKIT_MENU_ACTION_ADV_OPEN_CAMERA);
        toolkit_menu_add_action(root, "Vehicles", TOOLKIT_MENU_ACTION_ADV_OPEN_VEHICLES);
        toolkit_menu_add_action(root, "AI Controls", TOOLKIT_MENU_ACTION_ADV_OPEN_AI);
    }

    ToolkitMenuScreen *camera =
        toolkit_menu_create_screen(toolkit_menu_camera_screen_id(), "Camera");
    if (camera) {
        toolkit_menu_add_toggle(camera, "Third Person", TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON);
        toolkit_menu_add_action(camera, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(camera, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *vehicles =
        toolkit_menu_create_screen(toolkit_menu_vehicles_screen_id(), "Vehicles");
    if (vehicles) {
        toolkit_menu_add_action(vehicles, "Explode All Vehicles",
                                TOOLKIT_MENU_ACTION_ADV_VEHICLES_EXPLODE);
        toolkit_menu_add_action(vehicles, "Reset Vehicle Controls",
                                TOOLKIT_MENU_ACTION_ADV_VEHICLES_RESET);
        toolkit_menu_add_action(vehicles, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(vehicles, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *ai = toolkit_menu_create_screen(toolkit_menu_ai_screen_id(), "AI Controls");
    if (ai) {
        toolkit_menu_add_toggle(ai, "Disable NPC Collision",
                                TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION);
        toolkit_menu_add_action(ai, "Reset NPC Damage", TOOLKIT_MENU_ACTION_ADV_AI_RESET_DAMAGE);
        toolkit_menu_add_action(ai, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(ai, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }
}

int toolkit_advanced_console(int token_count, char **tokens, int *result)
{
    if (!tokens || token_count < 1 || !tokens[0])
        return 0;
    if (result)
        *result = 0;

    if (toolkit_advanced_ieq(tokens[0], "camera")) {
        int third_person;
        if (token_count != 2) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: camera needs first or third");
            if (result)
                *result = -1;
            return 1;
        }
        if (toolkit_advanced_ieq(tokens[1], "third"))
            third_person = 1;
        else if (toolkit_advanced_ieq(tokens[1], "first"))
            third_person = 0;
        else {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: camera needs first or third");
            if (result)
                *result = -1;
            return 1;
        }
        if (!toolkit_advanced_set_camera_view(third_person)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: camera: no live player");
            if (result)
                *result = -1;
            return 1;
        }
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: camera %s",
                       third_person ? "third person" : "first person");
        return 1;
    }

    if (toolkit_advanced_ieq(tokens[0], "vehicles")) {
        if (token_count != 2) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: vehicles needs explode or reset");
            if (result)
                *result = -1;
            return 1;
        }
        if (toolkit_advanced_ieq(tokens[1], "explode")) {
            int count = toolkit_advanced_vehicles("Car_Explode");
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: exploded %d vehicle(s)",
                           count);
            return 1;
        }
        if (toolkit_advanced_ieq(tokens[1], "reset")) {
            int count = toolkit_advanced_vehicles("Vehicle_ResetControls");
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-console: reset controls on %d vehicle(s)", count);
            return 1;
        }
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: vehicles needs explode or reset");
        if (result)
            *result = -1;
        return 1;
    }

    if (toolkit_advanced_ieq(tokens[0], "ai")) {
        if (token_count == 2 && toolkit_advanced_ieq(tokens[1], "resetdamage")) {
            int count = toolkit_advanced_npcs("Human_ResetDamage");
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-console: reset damage on %d NPC", count);
            return 1;
        }
        if (token_count == 3 && toolkit_advanced_ieq(tokens[1], "collide")) {
            int disabled;
            if (toolkit_advanced_ieq(tokens[2], "on"))
                disabled = 1;
            else if (toolkit_advanced_ieq(tokens[2], "off"))
                disabled = 0;
            else {
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                               "toolkit-console: ai collide needs on or off");
                if (result)
                    *result = -1;
                return 1;
            }
            int count = toolkit_advanced_set_npc_collision(disabled);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: NPC collision %s (%d NPC)",
                           disabled ? "disabled" : "enabled", count);
            return 1;
        }
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: ai needs collide on|off or resetdamage");
        if (result)
            *result = -1;
        return 1;
    }

    return 0;
}

const char *toolkit_advanced_console_help(void)
{
    return "camera first|third | vehicles explode|reset | ai collide on|off | ai resetdamage";
}

#endif
