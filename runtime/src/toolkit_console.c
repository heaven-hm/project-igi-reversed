/* Reversed Mods - Code below here updated to add mods to original game: command console for hybrid runs. */
#include "toolkit_console.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_menu.h"
#include "toolkit_state.h"
#include "runtime.h"
#include "../../src/toolkit_guest.h"
#if defined(IGI_MODS_ADVANCED)
#include "toolkit_menu_weapons.h"
#endif

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Live runtime supplies the menu-owned FPS/overlay state; console tests that
 * link without the menu model keep these harmless defaults. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) void toolkit_menu_set_fps_limit(int fps) { (void)fps; }
__attribute__((weak)) int toolkit_menu_overlay_active(void) { return 0; }
__attribute__((weak)) void toolkit_menu_overlay_toggle(void) {}
__attribute__((weak)) void toolkit_menu_set_overlay_mode(int mode) { (void)mode; }
__attribute__((weak)) int toolkit_state_enabled(void) { return 0; }
#endif

/* The live runtime supplies the resolved weapon-name table; console harnesses
 * that link without the menu model still accept numeric ids. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int toolkit_menu_find_weapon_id(const char *query)
{
    if (!query || !*query)
        return 0;
    char *end = NULL;
    long value = strtol(query, &end, 10);
    if (end != query && *end == '\0' && value >= 0 && value <= 0xFFFF)
        return (int)value;
    return 0;
}
#endif

static ToolkitConsoleVariable toolkit_console_variables[TOOLKIT_CONSOLE_VARIABLES];

/* Interactive prompt state: the on-screen scrollback, the input line being
 * edited and the command history walked with Up/Down. */
static char toolkit_console_scrollback[TOOLKIT_CONSOLE_LINES - 1][TOOLKIT_CONSOLE_CHARS];
static int toolkit_console_scrollback_count;
static char toolkit_console_input[TOOLKIT_CONSOLE_INPUT_CHARS];
static char toolkit_console_history[TOOLKIT_CONSOLE_HISTORY][TOOLKIT_CONSOLE_INPUT_CHARS];
static int toolkit_console_history_count;
static int toolkit_console_history_index = -1;
static int toolkit_console_prompt_shown;
static char toolkit_console_last_shown[192];

/* One entry per submitted command for the menu's Console page frames: the
 * command, the status it returned, and the last line it printed. */
typedef struct ToolkitConsoleEntry {
    char command[TOOLKIT_CONSOLE_CHARS];
    char output[TOOLKIT_CONSOLE_CHARS];
    int failed;
} ToolkitConsoleEntry;

static ToolkitConsoleEntry toolkit_console_entries[TOOLKIT_CONSOLE_HISTORY];
static int toolkit_console_entry_count;
static int toolkit_console_capturing_output;
static int toolkit_console_command_output_set;
static char toolkit_console_command_output[TOOLKIT_CONSOLE_CHARS];

static void toolkit_console_scrollback_add(const char *line)
{
    if (toolkit_console_scrollback_count == TOOLKIT_CONSOLE_LINES - 1) {
        memmove(toolkit_console_scrollback[0], toolkit_console_scrollback[1],
                sizeof(toolkit_console_scrollback[0]) * (TOOLKIT_CONSOLE_LINES - 2));
        toolkit_console_scrollback_count--;
    }
    snprintf(toolkit_console_scrollback[toolkit_console_scrollback_count],
             sizeof(toolkit_console_scrollback[0]), "%s", line);
    toolkit_console_scrollback_count++;
}

/* Console output is logged as before and echoed into the on-screen scrollback
 * without the "toolkit-console: " prefix. */
static void toolkit_console_note(RtLogSev sev, const char *format, ...)
{
    char message[256];
    va_list ap;
    va_start(ap, format);
    vsnprintf(message, sizeof(message), format, ap);
    va_end(ap);
    rt_log_cat_now(RT_CAT_CORE, sev, "%s", message);
    const char *shown = message;
    if (strncmp(shown, "toolkit-console: ", 17) == 0)
        shown += 17;
    toolkit_console_scrollback_add(shown);
    if (toolkit_console_capturing_output) {
        snprintf(toolkit_console_command_output, sizeof(toolkit_console_command_output), "%s",
                 shown);
        toolkit_console_command_output_set = 1;
    }
    snprintf(toolkit_console_last_shown, sizeof(toolkit_console_last_shown), "%s", shown);
}

const char *toolkit_console_last_note(void)
{
    return toolkit_console_last_shown;
}

void toolkit_console_reset(void)
{
    memset(toolkit_console_variables, 0, sizeof(toolkit_console_variables));
    memset(toolkit_console_scrollback, 0, sizeof(toolkit_console_scrollback));
    toolkit_console_scrollback_count = 0;
    toolkit_console_input[0] = '\0';
    toolkit_console_history_count = 0;
    toolkit_console_history_index = -1;
    toolkit_console_prompt_shown = 0;
    memset(toolkit_console_entries, 0, sizeof(toolkit_console_entries));
    toolkit_console_entry_count = 0;
    toolkit_console_capturing_output = 0;
    toolkit_console_command_output_set = 0;
    toolkit_console_command_output[0] = '\0';
}

int toolkit_console_enabled(void)
{
    return g_rt_config.toolkit_enabled && g_rt_config.toolkit_console;
}

uint8_t toolkit_console_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_console_key, "F10");
}

static int toolkit_console_ieq(const char *left, const char *right)
{
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right))
            return 0;
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

/* Addresses are hex, with or without the 0x prefix. */
static int toolkit_parse_address(const char *text, uint32_t *out)
{
    if (!text || !*text)
        return 0;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
        text += 2;
    if (!*text)
        return 0;
    char *end = NULL;
    unsigned long value = strtoul(text, &end, 16);
    if (!end || *end || value > 0xFFFFFFFFul)
        return 0;
    *out = (uint32_t)value;
    return 1;
}

/* Values accept decimal or 0x hex. */
static int toolkit_parse_value(const char *text, int64_t *out)
{
    if (!text || !*text)
        return 0;
    char *end = NULL;
    long long value = strtoll(text, &end, 0);
    if (!end || *end)
        return 0;
    *out = (int64_t)value;
    return 1;
}

static ToolkitConsoleVariable *toolkit_find_variable(const char *name, int create)
{
    for (int index = 0; index < TOOLKIT_CONSOLE_VARIABLES; index++) {
        if (toolkit_console_variables[index].used &&
            strcmp(toolkit_console_variables[index].name, name) == 0)
            return &toolkit_console_variables[index];
    }
    if (!create)
        return NULL;
    for (int index = 0; index < TOOLKIT_CONSOLE_VARIABLES; index++) {
        if (!toolkit_console_variables[index].used) {
            ToolkitConsoleVariable *variable = &toolkit_console_variables[index];
            snprintf(variable->name, sizeof(variable->name), "%s", name);
            variable->value = 0;
            variable->used = 1;
            return variable;
        }
    }
    return NULL;
}

static void toolkit_console_help(void)
{
    static const char *const help_lines[] = {
        "set <name> <value>",
        "get <name>",
        "call <native> [arg ...]",
        "warn <text>",
        "error <text>",
        "spawn",
        "help",
        "h",
        "?",
        "health on|off",
        "ammo on|off",
        "magz on|off",
        "anaconda on|off",
        "weather off|rain|snow",
        "slow <percent>",
        "fps 30|60|120|240",
        "debug on|off",
        "overlay status|dialogue",
        "jump <value>|off",
        "speed <value>|off",
        "status",
        "reset",
        "teleport <x> <y> <z>",
        "weapon <id|name> [amount]",
        "add weapon <name> [amount]",
        "level start <n>",
        "level <n>",
        "level restart",
        "level exit",
        "restart",
        "exit",
        "country stock|germany|usa",
        "hardcore on|off",
        "wininput on|off",
    };
    for (size_t index = 0; index < sizeof(help_lines) / sizeof(help_lines[0]); index++)
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s", help_lines[index]);
#if defined(IGI_MODS_ADVANCED)
    static const char *const advanced_lines[] = {
        "player move|jump|height|air|damage|fence <value>",
        "snap",
        "collision on|off",
        "resetdamage",
        "reload",
        "save",
        "read",
        "weapons info|cycle|stopanim|drawanim|equipall|events",
    };
    for (size_t index = 0; index < sizeof(advanced_lines) / sizeof(advanced_lines[0]); index++)
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s", advanced_lines[index]);
#endif
}

/* Drive the game's own Warning_Show / Error_Show entry points, the same path
 * a game error takes (the error message box flow and, for Error_Show, its
 * exit handler).  The message box itself is the recovered App_MessageBox. */
static int toolkit_console_show_game_message(int is_error, int token_count, char **tokens)
{
    char message[256];
    size_t used = 0;
    message[0] = '\0';
    if (token_count < 2)
        snprintf(message, sizeof(message), "test %s for the message box",
                 is_error ? "error" : "warning");
    for (int index = 1; index < token_count; index++) {
        size_t length = strlen(tokens[index]);
        if (used && used + 1 < sizeof(message))
            message[used++] = ' ';
        if (used + length < sizeof(message)) {
            memcpy(message + used, tokens[index], length);
            used += length;
        }
        message[used] = '\0';
    }
    const char *name = is_error ? "Error_Show" : "Warning_Show";
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: %s is not available", name);
        return -1;
    }
    uint32_t format = scratch_strdup_permanent("%s");
    uint32_t text = scratch_strdup_permanent(message);
    if (!format || !text) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: %s could not allocate the text", name);
        return -1;
    }
    uint32_t arguments[2] = { format, text };
    guest_call(context, address, 2, arguments);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s(\"%s\") returned", name, message);
    return 0;
}

static const SrcFuncMeta *toolkit_find_native(const char *name, uint32_t *address_out)
{
    uint32_t address = 0;
    if (toolkit_parse_address(name, &address)) {
        const SrcFuncMeta *meta = src_active_lookup(address);
        if (meta) {
            *address_out = address;
            return meta;
        }
        return NULL;
    }
    for (uint32_t index = 0; index < g_src_active_meta_count; index++) {
        const SrcFuncMeta *meta = &g_src_active_meta[index];
        if (meta->name && toolkit_console_ieq(meta->name, name)) {
            *address_out = meta->addr;
            return meta;
        }
    }
    return NULL;
}

static int toolkit_console_call(const char *name, char **argument_texts, int argument_count)
{
    uint32_t address = 0;
    const SrcFuncMeta *meta = toolkit_find_native(name, &address);
    if (!meta) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: call: '%s' is not a registered native", name ? name : "");
        return -1;
    }
    if (argument_count > TOOLKIT_CONSOLE_MAX_ARGS || argument_count > (int)meta->nargs) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: call: %s takes %u argument(s), %d given", meta->name,
                       (unsigned)meta->nargs, argument_count);
        return -1;
    }
    uint32_t arguments[TOOLKIT_CONSOLE_MAX_ARGS];
    for (int index = 0; index < argument_count; index++) {
        int64_t value = 0;
        if (!toolkit_parse_value(argument_texts[index], &value)) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: call: bad argument '%s'",
                           argument_texts[index]);
            return -1;
        }
        if (value < 0 || value > 0xFFFFFFFFll) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: call: argument '%s' is out of range",
                           argument_texts[index]);
            return -1;
        }
        if ((meta->arg_is_ptr & (1u << index)) &&
            (value < (int64_t)GUEST_NULL_GUARD || (uint64_t)value > (uint64_t)g_guest_mem_size)) {
            toolkit_console_note(RT_LOG_WARN,
                           "toolkit-console: call: %s argument %d ('%s') is not a guest pointer",
                           meta->name, index + 1, argument_texts[index]);
            return -1;
        }
        arguments[index] = (uint32_t)value;
    }
    Ctx *context = rt_current_ctx();
    if (!context) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: call: no active guest context");
        return -1;
    }
    uint32_t result = guest_call(context, address, argument_count, arguments);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: call %s @ %08X (%d arg%s) = %08X",
                   meta->name, address, argument_count, argument_count == 1 ? "" : "s", result);
    return 0;
}

static int toolkit_console_toggle(const char *text)
{
    if (toolkit_console_ieq(text, "on") || toolkit_console_ieq(text, "1") ||
        toolkit_console_ieq(text, "true"))
        return 1;
    if (toolkit_console_ieq(text, "off") || toolkit_console_ieq(text, "0") ||
        toolkit_console_ieq(text, "false"))
        return 0;
    return -1;
}

static int toolkit_console_state(void)
{
    toolkit_console_note(RT_LOG_INFO,
                   "toolkit-console: status health=%d ammo=%d magz=%d anaconda=%d "
                   "slow=%d%% teleport=%d weapon=%d jump=%g speed=%g state=%d weather=%s "
                   "mission=%d country=%s hardcore=%d wininput=%d",
                   toolkit_cheat_health_enabled(), toolkit_cheat_ammo_enabled(),
                   toolkit_cheat_magz_enabled(), toolkit_cheat_anaconda_enabled(),
                   toolkit_cheat_slow_percent(), toolkit_cheat_teleport_pending(),
                   toolkit_cheat_weapon_pending(), toolkit_cheat_jump_value(),
                   toolkit_cheat_speed_value(), toolkit_state_enabled(),
                   toolkit_cheat_weather_name(), Guest_MissionId(),
                   toolkit_cheat_country_name(), toolkit_cheat_hardcore_enabled(),
                   toolkit_cheat_win_input_enabled());
    return 0;
}

static int toolkit_console_toggle_mod(int token_count, char **tokens, const char *name,
                                      int (*setter)(int), int (*getter)(void))
{
    int toggle = token_count == 2 ? toolkit_console_toggle(tokens[1]) : -1;
    if (toggle < 0) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: %s needs on or off", name);
        return -1;
    }
    setter(toggle);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s %s", name,
                         getter() ? "on" : "off");
    return 0;
}

static int toolkit_console_slow(int token_count, char **tokens)
{
    if (token_count == 2 && toolkit_console_ieq(tokens[1], "off")) {
        toolkit_cheat_slow(100);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: slow off");
        return 0;
    }
    int64_t percent = 0;
    if (token_count != 2 || !toolkit_parse_value(tokens[1], &percent) ||
        percent < TOOLKIT_CHEAT_SLOW_MIN || percent > 100) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: slow needs a percentage 1..100 or off");
        return -1;
    }
    toolkit_cheat_slow((int)percent);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: slow %d%%",
                   toolkit_cheat_slow_percent());
    return 0;
}

static int toolkit_console_human_parameter(int token_count, char **tokens, const char *name,
                                           int is_jump)
{
    if (token_count == 2 && toolkit_console_ieq(tokens[1], "off")) {
        if (is_jump)
            toolkit_cheat_jump_off();
        else
            toolkit_cheat_speed_off();
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s off", name);
        return 0;
    }
    double value = 0.0;
    char *end = NULL;
    if (token_count != 2 || !tokens[1][0])
        end = NULL;
    else
        value = strtod(tokens[1], &end);
    if (token_count != 2 || !end || end == tokens[1] || *end) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: %s needs a number or off", name);
        return -1;
    }
    if (is_jump)
        toolkit_cheat_jump(value);
    else
        toolkit_cheat_speed(value);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s %g", name, value);
    return 0;
}

/* ---- level commands ------------------------------------------------------ */

/* A console request that runs through the game's own flow: 0 none, 1 a level
 * start or restart that waits for the loading screen to come up and go down,
 * 2 a level exit that waits for the flow handler to consume the request. */
static int toolkit_console_level_pending;
static int toolkit_console_level_target;
static unsigned toolkit_console_level_loading_serial;

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) unsigned rt_loading_screen_serial(void) { return 0; }
#endif

static uint32_t toolkit_console_native_call(const char *name, int argument_count,
                                            const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static int toolkit_console_level_available(const char *name)
{
    if (!src_symbol_address(name) || !rt_current_ctx()) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: %s is not available", name);
        return 0;
    }
    return 1;
}

static int toolkit_console_level_start(int mission)
{
    if (!toolkit_console_level_available("Mission_Find") ||
        !toolkit_console_level_available("Game_ParseLevelArg") ||
        !toolkit_console_level_available("Flow_SetRequest"))
        return -1;
    uint32_t mission_argument = (uint32_t)mission;
    if (!toolkit_console_native_call("Mission_Find", 1, &mission_argument)) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: level %d does not exist", mission);
        return -1;
    }
    char mission_text[16];
    snprintf(mission_text, sizeof(mission_text), "%d", mission);
    uint32_t text = scratch_strdup_permanent(mission_text);
    if (!text) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: level start could not allocate text");
        return -1;
    }
    int previous_mission = Guest_MissionId();
    uint32_t old_game = toolkit_console_native_call("Game_Get", 0, NULL);
    toolkit_console_native_call("Game_ParseLevelArg", 1, &text);
    uint32_t request = 4u;
    toolkit_console_native_call("Flow_SetRequest", 1, &request);
    if (old_game) {
        uint32_t delete_argument = old_game;
        toolkit_console_native_call("Task_Delete", 1, &delete_argument);
    }
    toolkit_console_level_pending = 1;
    toolkit_console_level_target = mission;
    toolkit_console_level_loading_serial = rt_loading_screen_serial();
    toolkit_console_note(RT_LOG_INFO,
                         "toolkit-console: level start %d requested (mission %d -> %d)",
                         mission, previous_mission, mission);
    return 0;
}

static int toolkit_console_level_restart(void)
{
    if (!toolkit_console_level_available("Flow_SetRequest"))
        return -1;
    int mission = Guest_MissionId();
    uint32_t request = 5u;
    toolkit_console_native_call("Flow_SetRequest", 1, &request);
    toolkit_console_level_pending = 1;
    toolkit_console_level_target = mission;
    toolkit_console_level_loading_serial = rt_loading_screen_serial();
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: restart requested (mission %d)", mission);
    return 0;
}

static int toolkit_console_level_exit(void)
{
    if (!toolkit_console_level_available("Flow_SetRequest"))
        return -1;
    uint32_t request = 6u;
    toolkit_console_native_call("Flow_SetRequest", 1, &request);
    toolkit_console_level_pending = 2;
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: exit level requested (mission %d)",
                         Guest_MissionId());
    return 0;
}

static int toolkit_console_level_command(int token_count, char **tokens)
{
    int64_t mission = 0;
    if (token_count == 2 && toolkit_console_ieq(tokens[1], "exit"))
        return toolkit_console_level_exit();
    if (token_count == 2 && toolkit_console_ieq(tokens[1], "restart"))
        return toolkit_console_level_restart();
    if (token_count == 2 && toolkit_parse_value(tokens[1], &mission) &&
        mission > 0 && mission <= 100000)
        return toolkit_console_level_start((int)mission);
    if (token_count != 3 || !toolkit_console_ieq(tokens[1], "start") ||
        !toolkit_parse_value(tokens[2], &mission) || mission <= 0 || mission > 100000) {
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: level needs 'level start <n>', "
                                          "'level <n>' or 'level exit'");
        return -1;
    }
    return toolkit_console_level_start((int)mission);
}

void toolkit_console_level_tick(void)
{
    if (!toolkit_console_level_pending)
        return;
    if (toolkit_console_level_pending == 2) {
        uint32_t flow = toolkit_console_native_call("Flow_Get", 0, NULL);
        uint32_t request = 1u;
        if (flow && Guest_MemoryReadU32(flow + 0x2cu, &request) && request != 0u)
            return;
        toolkit_console_level_pending = 0;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-console: level exit complete (mission %d, returned to menu)",
                       Guest_MissionId());
        return;
    }
    if (rt_loading_screen_serial() == toolkit_console_level_loading_serial)
        return;
    toolkit_console_level_pending = 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-console: level loaded (mission %d, target %d)",
                   Guest_MissionId(), toolkit_console_level_target);
}

static int toolkit_console_weapon_command(int argument_count, char **arguments)
{
    if (argument_count < 1) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: weapon needs an id or name and an optional amount");
        return -1;
    }
    int64_t amount = 100;
    int weapon_id = 0;
    int64_t numeric = 0;
    int first_is_numeric = toolkit_parse_value(arguments[0], &numeric) && numeric >= 0 &&
                           numeric <= 0xFFFF;
    if (first_is_numeric) {
        if (argument_count > 2) {
            toolkit_console_note(RT_LOG_WARN,
                           "toolkit-console: weapon needs an id or name and an optional amount");
            return -1;
        }
        weapon_id = (int)numeric;
        if (argument_count == 2 &&
            (!toolkit_parse_value(arguments[1], &amount) || amount <= 0 || amount > 100000)) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: weapon: bad amount '%s'",
                           arguments[1]);
            return -1;
        }
    } else {
        size_t name_length = 0;
        char name[128] = { 0 };
        int name_end = argument_count;
        int64_t trailing_amount = 0;
        if (argument_count > 1 &&
            toolkit_parse_value(arguments[argument_count - 1], &trailing_amount) &&
            trailing_amount > 0 && trailing_amount <= 100000) {
            amount = trailing_amount;
            name_end = argument_count - 1;
        }
        for (int index = 0; index < name_end; index++) {
            size_t token_length = strlen(arguments[index]);
            if (name_length + token_length + 2 >= sizeof(name))
                break;
            if (name_length > 0)
                name[name_length++] = ' ';
            memcpy(name + name_length, arguments[index], token_length);
            name_length += token_length;
            name[name_length] = '\0';
        }
        weapon_id = toolkit_menu_find_weapon_id(name);
        if (weapon_id <= 0) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: weapon: unknown '%s'", name);
            return -1;
        }
    }
    int result = toolkit_cheat_weapon(weapon_id, (int)amount);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: weapon %d (+%d) armed",
                   weapon_id, (int)amount);
    return result;

}

int toolkit_console_execute(const char *line)
{
    char buffer[512];
    if (!line)
        return -1;
    snprintf(buffer, sizeof(buffer), "%s", line);
    char *cursor = buffer;
    while (*cursor && isspace((unsigned char)*cursor))
        cursor++;
    char *end = cursor + strlen(cursor);
    while (end > cursor && isspace((unsigned char)end[-1]))
        *--end = '\0';
    if (!*cursor || *cursor == '#' || *cursor == ';')
        return 0;

    char *tokens[6];
    int token_count = 0;
    while (*cursor && token_count < 6) {
        tokens[token_count++] = cursor;
        while (*cursor && !isspace((unsigned char)*cursor))
            cursor++;
        if (*cursor)
            *cursor++ = '\0';
        while (*cursor && isspace((unsigned char)*cursor))
            cursor++;
    }
    const char *command = tokens[0];

    if (toolkit_console_ieq(command, "help") || toolkit_console_ieq(command, "h") ||
        strcmp(command, "?") == 0) {
        toolkit_console_help();
        return 0;
    }
    if (toolkit_console_ieq(command, "set")) {
        if (token_count != 3) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: set needs a name and a value");
            return -1;
        }
        int64_t value = 0;
        if (!toolkit_parse_value(tokens[2], &value)) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: set: bad value '%s'", tokens[2]);
            return -1;
        }
        if (strlen(tokens[1]) >= TOOLKIT_CONSOLE_NAME) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: set: name too long");
            return -1;
        }
        ToolkitConsoleVariable *variable = toolkit_find_variable(tokens[1], 1);
        if (!variable) {
            toolkit_console_note(RT_LOG_WARN,
                           "toolkit-console: set: all %d variables are in use", TOOLKIT_CONSOLE_VARIABLES);
            return -1;
        }
        variable->value = value;
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: set %s = %lld", variable->name,
                       (long long)variable->value);
        return 0;
    }
    if (toolkit_console_ieq(command, "get")) {
        if (token_count != 2) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: get needs a name");
            return -1;
        }
        ToolkitConsoleVariable *variable = toolkit_find_variable(tokens[1], 0);
        if (!variable) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: get: no variable named '%s'",
                           tokens[1]);
            return -1;
        }
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s = %lld", variable->name,
                       (long long)variable->value);
        return 0;
    }
    if (toolkit_console_ieq(command, "call")) {
        if (token_count < 2) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: call needs a native name");
            return -1;
        }
        return toolkit_console_call(tokens[1], &tokens[2], token_count - 2);
    }
    if (toolkit_console_ieq(command, "warn"))
        return toolkit_console_show_game_message(0, token_count, tokens);
    if (toolkit_console_ieq(command, "error"))
        return toolkit_console_show_game_message(1, token_count, tokens);
    if (toolkit_console_ieq(command, "spawn")) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: spawn is a stub in this wave; it lands with the cheats wave");
        return -1;
    }
    if (toolkit_console_ieq(command, "fps")) {
        int64_t fps = 0;
        if (token_count != 2 || !toolkit_parse_value(tokens[1], &fps) ||
            (fps != 30 && fps != 60 && fps != 120 && fps != 240)) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: fps needs 30, 60, 120 or 240");
            return -1;
        }
        toolkit_menu_set_fps_limit((int)fps);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: fps %d", (int)fps);
        return 0;
    }
    if (toolkit_console_ieq(command, "overlay")) {
        if (token_count == 2 && toolkit_console_ieq(tokens[1], "status")) {
            toolkit_menu_set_overlay_mode(1);
            toolkit_console_note(RT_LOG_INFO, "toolkit-console: overlay status");
            return 0;
        }
        if (token_count == 2 && toolkit_console_ieq(tokens[1], "dialogue")) {
            toolkit_menu_set_overlay_mode(0);
            toolkit_console_note(RT_LOG_INFO, "toolkit-console: overlay dialogue");
            return 0;
        }
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: overlay needs status or dialogue");
        return -1;
    }
    if (toolkit_console_ieq(command, "debug")) {
        int toggle = token_count == 2 ? toolkit_console_toggle(tokens[1]) : -1;
        if (toggle < 0) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: debug needs on or off");
            return -1;
        }
        if (toolkit_menu_overlay_active() != toggle)
            toolkit_menu_overlay_toggle();
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: debug %s",
                             toolkit_menu_overlay_active() ? "on" : "off");
        return 0;
    }
    if (toolkit_console_ieq(command, "health"))
        return toolkit_console_toggle_mod(token_count, tokens, "health", toolkit_cheat_health,
                                          toolkit_cheat_health_enabled);
    if (toolkit_console_ieq(command, "ammo"))
        return toolkit_console_toggle_mod(token_count, tokens, "ammo", toolkit_cheat_ammo,
                                          toolkit_cheat_ammo_enabled);
    if (toolkit_console_ieq(command, "magz"))
        return toolkit_console_toggle_mod(token_count, tokens, "magz", toolkit_cheat_magz,
                                          toolkit_cheat_magz_enabled);
    if (toolkit_console_ieq(command, "anaconda"))
        return toolkit_console_toggle_mod(token_count, tokens, "anaconda",
                                          toolkit_cheat_anaconda,
                                          toolkit_cheat_anaconda_enabled);
    if (toolkit_console_ieq(command, "slow"))
        return toolkit_console_slow(token_count, tokens);
    if (toolkit_console_ieq(command, "weather")) {
        int mode = -1;
        if (token_count == 2) {
            if (toolkit_console_ieq(tokens[1], "off"))
                mode = TOOLKIT_WEATHER_OFF;
            else if (toolkit_console_ieq(tokens[1], "rain"))
                mode = TOOLKIT_WEATHER_RAIN;
            else if (toolkit_console_ieq(tokens[1], "snow"))
                mode = TOOLKIT_WEATHER_SNOW;
        }
        if (mode < 0) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: weather needs off, rain or snow");
            return -1;
        }
        toolkit_cheat_weather(mode);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: weather %s",
                             toolkit_cheat_weather_name());
        return 0;
    }
    if (toolkit_console_ieq(command, "jump"))
        return toolkit_console_human_parameter(token_count, tokens, "jump", 1);
    if (toolkit_console_ieq(command, "speed"))
        return toolkit_console_human_parameter(token_count, tokens, "speed", 0);
    if (toolkit_console_ieq(command, "country")) {
        int mode = -1;
        if (token_count == 2) {
            if (toolkit_console_ieq(tokens[1], "stock"))
                mode = TOOLKIT_CHEAT_COUNTRY_STOCK;
            else if (toolkit_console_ieq(tokens[1], "germany"))
                mode = TOOLKIT_CHEAT_COUNTRY_GERMANY;
            else if (toolkit_console_ieq(tokens[1], "usa"))
                mode = TOOLKIT_CHEAT_COUNTRY_USA;
        }
        if (mode < 0) {
            toolkit_console_note(RT_LOG_WARN,
                                 "toolkit-console: country needs stock, germany or usa");
            return -1;
        }
        toolkit_cheat_country(mode);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: country %s (country='%s' german=%d)",
                             toolkit_cheat_country_name(), toolkit_cheat_country_value(),
                             toolkit_cheat_country_german());
        return 0;
    }
    if (toolkit_console_ieq(command, "hardcore")) {
        int toggle = token_count == 2 ? toolkit_console_toggle(tokens[1]) : -1;
        if (toggle < 0) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: hardcore needs on or off");
            return -1;
        }
        toolkit_cheat_hardcore(toggle);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: hardcore %s (german=%d)",
                             toolkit_cheat_hardcore_enabled() ? "on" : "off",
                             toolkit_cheat_country_german());
        return 0;
    }
    if (toolkit_console_ieq(command, "wininput")) {
        int toggle = token_count == 2 ? toolkit_console_toggle(tokens[1]) : -1;
        if (toggle < 0) {
            toolkit_console_note(RT_LOG_WARN, "toolkit-console: wininput needs on or off");
            return -1;
        }
        toolkit_cheat_win_input(toggle);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: wininput %s (win_input=%d)",
                             toolkit_cheat_win_input_enabled() ? "on" : "off",
                             toolkit_cheat_win_input_value());
        return 0;
    }
    if (toolkit_console_ieq(command, "status"))
        return toolkit_console_state();
    if (toolkit_console_ieq(command, "reset")) {
        toolkit_cheats_reset();
#if defined(IGI_MODS_ADVANCED)
        toolkit_menu_weapons_reset();
#endif
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: all mods reset to stock");
        return 0;
    }
    if (toolkit_console_ieq(command, "level"))
        return toolkit_console_level_command(token_count, tokens);
    if (toolkit_console_ieq(command, "restart"))
        return toolkit_console_level_restart();
    if (toolkit_console_ieq(command, "exit"))
        return toolkit_console_level_exit();
    if (toolkit_console_ieq(command, "teleport")) {
        if (token_count != 4) {
            toolkit_console_note(RT_LOG_WARN,
                           "toolkit-console: teleport needs x y z (world units)");
            return -1;
        }
        double coordinates[3];
        for (int index = 0; index < 3; index++) {
            char *end = NULL;
            coordinates[index] = strtod(tokens[index + 1], &end);
            if (!end || *end) {
                toolkit_console_note(RT_LOG_WARN, "toolkit-console: teleport: bad coordinate '%s'",
                               tokens[index + 1]);
                return -1;
            }
        }
        int result = toolkit_cheat_teleport(coordinates[0], coordinates[1], coordinates[2]);
        toolkit_console_note(RT_LOG_INFO, "toolkit-console: teleport %.2f %.2f %.2f armed",
                       coordinates[0], coordinates[1], coordinates[2]);
        return result;
    }
    if (toolkit_console_ieq(command, "weapon"))
        return toolkit_console_weapon_command(token_count - 1, tokens + 1);
    if (toolkit_console_ieq(command, "add")) {
        if (token_count < 2 || !toolkit_console_ieq(tokens[1], "weapon")) {
            toolkit_console_note(RT_LOG_WARN,
                           "toolkit-console: add only supports: add weapon <name> [amount]");
            return -1;
        }
        return toolkit_console_weapon_command(token_count - 2, tokens + 2);
    }
#if defined(IGI_MODS_ADVANCED)
    {
        int handled = 0;
        int result = toolkit_menu_weapons_console_command(command, token_count, tokens, &handled);
        if (handled)
            return result;
    }
#endif
    toolkit_console_note(RT_LOG_WARN, "toolkit-console: unknown command '%s'", command);
    return -1;
}

int toolkit_console_run_file(const char *path)
{
    if (!path || !*path)
        return -1;
    FILE *file = fopen(path, "r");
    if (!file)
        return -1;
    char line[512];
    int failures = 0;
    int commands = 0;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '\0')
            continue;
        int result = toolkit_console_execute(line);
        if (result < 0)
            failures++;
        else if (line[0] != '\n')
            commands++;
    }
    fclose(file);
    toolkit_console_note(RT_LOG_INFO, "toolkit-console: %s: %d command(s), %d failed", path,
                   commands, failures);
    return failures;
}

void toolkit_console_run_startup(void)
{
    if (!toolkit_console_enabled())
        return;
    const char *path = g_rt_config.toolkit_console_file;
    if (!path[0]) {
        toolkit_console_note(RT_LOG_WARN,
                       "toolkit-console: console is enabled but no console_file is configured");
        return;
    }
    if (toolkit_console_run_file(path) < 0)
        toolkit_console_note(RT_LOG_WARN, "toolkit-console: cannot open command file '%s'",
                       path);
}


/* ---- interactive prompt --------------------------------------------------- */

int toolkit_console_prompt_open(void)
{
    return toolkit_console_prompt_shown && toolkit_console_enabled();
}

void toolkit_console_prompt_toggle(void)
{
    if (!toolkit_console_enabled())
        return;
    toolkit_console_prompt_shown = !toolkit_console_prompt_shown;
    toolkit_console_input[0] = '\0';
    toolkit_console_history_index = -1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: prompt %s",
                   toolkit_console_prompt_shown ? "open" : "closed");
}

void toolkit_console_prompt_type(const char *text)
{
    if (!toolkit_console_prompt_open() || !text)
        return;
    size_t length = strlen(toolkit_console_input);
    for (; *text && length + 1 < sizeof(toolkit_console_input); text++) {
        unsigned char ch = (unsigned char)*text;
        if (ch < 0x20 || ch > 0x7E)
            continue;
        if (ch == '\x60' || ch == '~')
            continue;   /* the prompt toggle key's own text input, not a typed character */
        toolkit_console_history_index = -1;
        toolkit_console_input[length++] = (char)ch;
    }
    toolkit_console_input[length] = '\0';
}

/* Up (step -1) and Down (step +1) walk the submitted lines, newest first. */
int toolkit_console_history_walk(int *index, int step, char *out, size_t size)
{
    if (out && size > 0)
        out[0] = '\0';
    if (!index || toolkit_console_history_count == 0)
        return 0;
    int current = *index;
    if (current < 0)
        current = toolkit_console_history_count;
    current += step;
    if (current < 0)
        current = 0;
    if (current >= toolkit_console_history_count) {
        *index = -1;
        return 1;
    }
    *index = current;
    if (out && size > 0)
        snprintf(out, size, "%s", toolkit_console_history[current]);
    return 1;
}

static void toolkit_console_prompt_scroll_history(int step)
{
    char recalled[TOOLKIT_CONSOLE_INPUT_CHARS];
    if (!toolkit_console_history_walk(&toolkit_console_history_index, step, recalled,
                                      sizeof(recalled)))
        return;
    snprintf(toolkit_console_input, sizeof(toolkit_console_input), "%s", recalled);
}

int toolkit_console_submit_line(const char *line)
{
    if (!line)
        return -1;
    char command_line[TOOLKIT_CONSOLE_INPUT_CHARS];
    char shown[TOOLKIT_CONSOLE_CHARS];
    snprintf(command_line, sizeof(command_line), "%s", line);
    snprintf(shown, sizeof(shown), "> %s", command_line);
    toolkit_console_scrollback_add(shown);
    const char *command = command_line;
    while (*command == ' ' || *command == '\t')
        command++;
    if (!*command)
        return 0;
    if (toolkit_console_history_count == TOOLKIT_CONSOLE_HISTORY) {
        memmove(toolkit_console_history[0], toolkit_console_history[1],
                sizeof(toolkit_console_history[0]) * (TOOLKIT_CONSOLE_HISTORY - 1));
        toolkit_console_history_count--;
    }
    snprintf(toolkit_console_history[toolkit_console_history_count],
             sizeof(toolkit_console_history[0]), "%s", command);
    toolkit_console_history_count++;
    toolkit_console_command_output[0] = '\0';
    toolkit_console_command_output_set = 0;
    toolkit_console_capturing_output = 1;
    int result = toolkit_console_execute(command);
    toolkit_console_capturing_output = 0;
    toolkit_console_scrollback_add(result < 0 ? "FAILED" : "OK");
    if (toolkit_console_entry_count == TOOLKIT_CONSOLE_HISTORY) {
        memmove(&toolkit_console_entries[0], &toolkit_console_entries[1],
                sizeof(toolkit_console_entries[0]) * (TOOLKIT_CONSOLE_HISTORY - 1));
        toolkit_console_entry_count--;
    }
    ToolkitConsoleEntry *entry = &toolkit_console_entries[toolkit_console_entry_count++];
    snprintf(entry->command, sizeof(entry->command), "%s", command);
    snprintf(entry->output, sizeof(entry->output), "%s",
             toolkit_console_command_output_set ? toolkit_console_command_output : "");
    entry->failed = result < 0;
    return result;
}

static void toolkit_console_prompt_submit(void)
{
    char line[TOOLKIT_CONSOLE_INPUT_CHARS];
    snprintf(line, sizeof(line), "%s", toolkit_console_input);
    toolkit_console_input[0] = '\0';
    toolkit_console_history_index = -1;
    toolkit_console_submit_line(line);
}

int toolkit_console_scrollback_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines)
{
    if (!lines || max_lines <= 0)
        return 0;
    int first = 0;
    if (toolkit_console_scrollback_count > max_lines)
        first = toolkit_console_scrollback_count - max_lines;
    int count = toolkit_console_scrollback_count - first;
    for (int row = 0; row < count; row++)
        snprintf(lines[row], TOOLKIT_CONSOLE_CHARS, "%s", toolkit_console_scrollback[first + row]);
    return count;
}

int toolkit_console_history_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines)
{
    if (!lines || max_lines <= 0)
        return 0;
    int first = 0;
    if (toolkit_console_entry_count > max_lines)
        first = toolkit_console_entry_count - max_lines;
    int count = toolkit_console_entry_count - first;
    for (int row = 0; row < count; row++) {
        const ToolkitConsoleEntry *entry = &toolkit_console_entries[first + row];
        const char *status = entry->failed ? "FAILED" : "OK";
        if (entry->output[0])
            snprintf(lines[row], TOOLKIT_CONSOLE_CHARS, "> %s %s %s", entry->command, status,
                     entry->output);
        else
            snprintf(lines[row], TOOLKIT_CONSOLE_CHARS, "> %s %s", entry->command, status);
    }
    return count;
}

int toolkit_console_prompt_key(uint8_t dik, int down)
{
    if (!toolkit_console_enabled() || !down)
        return 0;
    if (dik == 0x29) {   /* the backquote key opens and closes the prompt */
        toolkit_console_prompt_toggle();
        return 1;
    }
    if (!toolkit_console_prompt_open())
        return 0;
    switch (dik) {
    case 0x01:   /* Esc closes it */
        toolkit_console_prompt_toggle();
        break;
    case 0x1C:   /* Enter runs the typed line */
        toolkit_console_prompt_submit();
        break;
    case 0x0E: { /* Backspace edits the input line */
        size_t length = strlen(toolkit_console_input);
        if (length > 0)
            toolkit_console_input[length - 1] = '\0';
        break;
    }
    case 0xC8:   /* Up */
        toolkit_console_prompt_scroll_history(-1);
        break;
    case 0xD0:   /* Down */
        toolkit_console_prompt_scroll_history(1);
        break;
    default:
        break;
    }
    return 1;   /* the game sees no keys while the prompt is open */
}

int toolkit_console_prompt_lines(char lines[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS])
{
    if (!toolkit_console_prompt_open())
        return 0;
    for (int row = 0; row < toolkit_console_scrollback_count; row++)
        snprintf(lines[row], TOOLKIT_CONSOLE_CHARS, "%s", toolkit_console_scrollback[row]);
    snprintf(lines[toolkit_console_scrollback_count], TOOLKIT_CONSOLE_CHARS, "> %s_",
             toolkit_console_input);
    return toolkit_console_scrollback_count + 1;
}
