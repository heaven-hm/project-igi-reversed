/* Reversed Mods advanced edition: World and System pages.
 *
 * Every row is backed by the game's own recovered natives:
 *   - World Hour / Mission Time / Mission Time Limit / Pause / Reset write the
 *     LevelFlow clock through the active HumanPlayer_UpdateFenceTimer gate
 *     helper (src/igi.h -> igi_world_clock_tick), because a runtime host poke
 *     of guest memory is not allowed;
 *   - Load Mission uses Game_SetMission + Flow_SetRequest(4) (the same path
 *     Game_RunHandler takes when a mission completes);
 *   - Restart Mission asks Flow for its own restart (Flow_SetRequest(5));
 *   - Game Pause writes Game_SetPaused and keeps the pause after the Mods
 *     page closes;
 *   - Refresh Display calls Game_SetDisplayMode;
 *   - Exit Game posts the window-close message the window manager sends.
 */
#include "toolkit_menu_world.h"

#ifdef IGI_MODS_ADVANCED

#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_console.h"
#include "runtime.h"

#include "../../src/core/core.h"
#include "../../src/qtask/qtask.h"
#include "../../src/script/script.h"
#include "../../src/toolkit_guest.h"
#include "platform.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORLD_EXPRESSION_BYTES 40u
#define WORLD_MISSION_MIN 1
#define WORLD_MISSION_MAX 14
#define WORLD_SECONDS_MAX (24 * 60 * 60)
#define WORLD_REQUEST_RESTART (-1)

static int world_screen = TOOLKIT_MENU_WORLD_SCREEN_ID;
static int system_screen = TOOLKIT_MENU_SYSTEM_SCREEN_ID;

/* Armed clock changes, applied on the next active-native tick. */
static int world_pending_hour_hundredths = -1;
static int world_pending_seconds = -1;
static int world_pending_limit_seconds = -1;
static int world_reset_pending;
static int world_clock_paused;
static int world_paused_n_tick = -1;
static int world_game_pause_hold;

/* Live LevelFlow values seen by the gate helper (for the page displays). */
static int world_live_valid;
static int world_live_minutes;
static int world_live_elapsed_seconds;
static int world_live_limit_seconds;
static int world_live_mission;
static unsigned world_input_touched;

/* Queued level change: 0 none, WORLD_REQUEST_RESTART restart, otherwise the
 * mission id to load once the Mods page has closed. */
static int world_level_request;
/* Exit request queued until the Mods page closed (posting the window-close
 * message from inside a menu script callback re-entered the game loop and
 * crashed the exit path). */
static int world_exit_request;

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int toolkit_menu_active_screen(void)
{
    return 0;
}
__attribute__((weak)) int toolkit_menu_screen_input_text(int screen_id, int input_id,
                                                         char *out, size_t size)
{
    (void)screen_id;
    (void)input_id;
    if (out && size)
        out[0] = '\0';
    return 0;
}
__attribute__((weak)) void toolkit_menu_screen_input_set(int screen_id, int input_id,
                                                         const char *text)
{
    (void)screen_id;
    (void)input_id;
    (void)text;
}
#else
int toolkit_menu_active_screen(void)
{
    return 0;
}
int toolkit_menu_screen_input_text(int screen_id, int input_id, char *out, size_t size)
{
    (void)screen_id;
    (void)input_id;
    if (out && size)
        out[0] = '\0';
    return 0;
}
void toolkit_menu_screen_input_set(int screen_id, int input_id, const char *text)
{
    (void)screen_id;
    (void)input_id;
    (void)text;
}
#endif

int toolkit_menu_world_screen_id(void)
{
    return world_screen;
}

int toolkit_menu_system_screen_id(void)
{
    return system_screen;
}

void toolkit_menu_set_world_screen_ids(int world_screen_id, int system_screen_id)
{
    if (world_screen_id <= 0 || system_screen_id <= 0 ||
        world_screen_id == system_screen_id)
        return;
    ToolkitMenuScreen *world = toolkit_menu_find_screen(world_screen);
    if (world)
        world->screen_id = world_screen_id;
    ToolkitMenuScreen *system = toolkit_menu_find_screen(system_screen);
    if (system)
        system->screen_id = system_screen_id;
    world_screen = world_screen_id;
    system_screen = system_screen_id;
}

int toolkit_menu_world_pause_hold(void)
{
    return world_game_pause_hold;
}

void toolkit_menu_world_reset_state(void)
{
    world_pending_hour_hundredths = -1;
    world_pending_seconds = -1;
    world_pending_limit_seconds = -1;
    world_reset_pending = 0;
    world_clock_paused = 0;
    world_paused_n_tick = -1;
    world_game_pause_hold = 0;
    world_live_valid = 0;
    world_live_minutes = 0;
    world_live_elapsed_seconds = 0;
    world_live_limit_seconds = 0;
    world_live_mission = 0;
    world_input_touched = 0;
    world_level_request = 0;
    world_exit_request = 0;
}

void toolkit_menu_world_define_pages(void)
{
    ToolkitMenuScreen *world = toolkit_menu_create_screen(world_screen, "World");
    if (world) {
        toolkit_menu_add_input(world, "Mission", TOOLKIT_MENU_INPUT_MISSION);
        toolkit_menu_add_action(world, "Load Mission", TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION);
        toolkit_menu_add_input(world, "World Time", TOOLKIT_MENU_INPUT_WORLD_CLOCK);
        toolkit_menu_add_input(world, "World Hour", TOOLKIT_MENU_INPUT_WORLD_HOUR);
        toolkit_menu_add_action(world, "Set World Hour", TOOLKIT_MENU_ACTION_WORLD_SET_HOUR);
        toolkit_menu_add_input(world, "Mission Time", TOOLKIT_MENU_INPUT_MISSION_TIME);
        toolkit_menu_add_action(world, "Set Mission Time",
                                TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME);
        toolkit_menu_add_toggle(world, "Pause Mission Time", TOOLKIT_MENU_TOGGLE_MISSION_PAUSE);
        toolkit_menu_add_action(world, "Reset Mission Time",
                                TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME);
        toolkit_menu_add_input(world, "Mission Time Limit", TOOLKIT_MENU_INPUT_TIME_LIMIT);
        toolkit_menu_add_action(world, "Set Time Limit",
                                TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT);
        toolkit_menu_add_action(world, "Restart Mission",
                                TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION);
        toolkit_menu_add_toggle(world, "Game Pause", TOOLKIT_MENU_TOGGLE_PAUSE);
        toolkit_menu_add_action(world, "Refresh Display",
                                TOOLKIT_MENU_ACTION_WORLD_REFRESH_DISPLAY);
        toolkit_menu_add_action(world, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(world, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *system = toolkit_menu_create_screen(system_screen, "System");
    if (system) {
        toolkit_menu_add_action(system, "Exit Game", TOOLKIT_MENU_ACTION_SYSTEM_EXIT);
        toolkit_menu_add_action(system, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(system, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }
}

/* ---- recovered-native calls ---------------------------------------------- */

static uint32_t world_symbol_call(const char *name, int argument_count,
                                  const uint32_t *arguments)
{
    if (!name)
        return 0u;
    uint32_t address = src_symbol_address(name);
    if (!address)
        return 0u;
    Ctx *context = rt_current_ctx();
    if (!context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static void world_set_game_paused(int paused)
{
    uint32_t value = paused ? 1u : 0u;
    world_symbol_call("Game_SetPaused", 1, &value);
}

static void world_refresh_display(void)
{
    uint32_t result = world_symbol_call("Game_SetDisplayMode", 0, NULL);
    (void)result;
}

static uint32_t world_build_mission_args(int mission_id)
{
    static uint32_t block;
    if (!block)
        block = scratch_alloc_permanent(WORLD_EXPRESSION_BYTES + 16u, 4);
    if (!block)
        return 0;
    uint32_t expression = block;
    uint32_t script_args = block + WORLD_EXPRESSION_BYTES;
    uint32_t argument_list = script_args + 12u;
    if (!Guest_MemoryFill(expression, WORLD_EXPRESSION_BYTES, 0) ||
        !Guest_MemoryWriteU8(expression, 1u) || !Guest_MemoryWriteU8(expression + 1u, 0u) ||
        !Guest_MemoryWriteU32(expression + 8u, (uint32_t)mission_id))
        return 0;
    if (!Guest_MemoryWriteU32(argument_list, expression) ||
        !Guest_MemoryWriteU32(script_args, 1u) || !Guest_MemoryWriteU32(script_args + 4u, 0u) ||
        !Guest_MemoryWriteU32(script_args + 8u, argument_list))
        return 0;
    return script_args;
}

/* Select the mission through the game's own Game_SetMission script command. */
static int world_set_mission(int mission_id)
{
    uint32_t script_args = world_build_mission_args(mission_id);
    uint32_t result = scratch_alloc_permanent(24u, 4);
    if (!script_args || !result)
        return 0;
    Game_SetMission((ScriptValue *)(uintptr_t)result, NULL, (void *)(uintptr_t)script_args);
    return 1;
}

/* ---- value parsing ------------------------------------------------------- */

static int world_parse_int(const char *text, int minimum, int maximum, int *out)
{
    if (!text || !out)
        return 0;
    while (*text == ' ' || *text == '\t')
        text++;
    char *end = NULL;
    long value = strtol(text, &end, 10);
    if (end == text)
        return 0;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end || value < minimum || value > maximum)
        return 0;
    *out = (int)value;
    return 1;
}

static int world_parse_hour_hundredths(const char *text, int *out)
{
    if (!text || !out)
        return 0;
    while (*text == ' ' || *text == '\t')
        text++;
    char *end = NULL;
    double value = strtod(text, &end);
    if (end == text)
        return 0;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end || value < 0.0 || value > 24.0)
        return 0;
    *out = (int)(value * 100.0 + 0.5);
    return 1;
}

static float world_bits_to_float(uint32_t bits)
{
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static uint32_t world_float_to_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* ---- the active-native clock gate ---------------------------------------- */

void toolkit_menu_world_note_mission(int mission_id)
{
    if (mission_id == world_live_mission)
        return;
    world_live_mission = mission_id;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-world: mission id %d", mission_id);
}

void toolkit_menu_world_clock_step(int32_t n_tick, uint32_t start_hour_bits,
                                   uint32_t time_limit_bits, int32_t *out_n_tick,
                                   uint32_t *out_start_hour_bits,
                                   uint32_t *out_time_limit_bits)
{
    if (!out_n_tick || !out_start_hour_bits || !out_time_limit_bits)
        return;
    int fps = Flow_GetFps();
    if (fps <= 0)
        fps = 30;
    float start_hour = world_bits_to_float(start_hour_bits);
    float time_limit = world_bits_to_float(time_limit_bits);

    int32_t new_n_tick = n_tick;
    double elapsed_hours = (double)new_n_tick / ((double)fps * 3600.0);
    double current_hour = (double)start_hour + elapsed_hours;
    float new_start_hour = start_hour;
    float new_time_limit = time_limit;

    int clock_changed = 0;
    if (world_pending_seconds >= 0) {
        new_n_tick = (int32_t)((int64_t)world_pending_seconds * fps);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-world: mission time set to %d s (%d ticks)",
                       world_pending_seconds, (int)new_n_tick);
        world_pending_seconds = -1;
        clock_changed = 1;
    }
    if (world_reset_pending) {
        new_n_tick = 0;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-world: mission time reset");
        world_reset_pending = 0;
        clock_changed = 1;
    }
    if (world_clock_paused) {
        if (world_paused_n_tick < 0) {
            world_paused_n_tick = new_n_tick;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-world: mission time paused at %d ticks",
                           world_paused_n_tick);
        }
        new_n_tick = world_paused_n_tick;
        clock_changed = 1;
    }
    if (clock_changed) {
        /* Keep the world hour where it is when only the mission clock moves. */
        double new_elapsed = (double)new_n_tick / ((double)fps * 3600.0);
        new_start_hour = (float)(current_hour - new_elapsed);
    }
    if (world_pending_hour_hundredths >= 0) {
        double target_hour = (double)world_pending_hour_hundredths / 100.0;
        double new_elapsed = (double)new_n_tick / ((double)fps * 3600.0);
        new_start_hour = (float)(target_hour - new_elapsed);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-world: world hour set to %.2f (start hour %.4f)",
                       target_hour, (double)new_start_hour);
        world_pending_hour_hundredths = -1;
    }
    if (world_pending_limit_seconds >= 0) {
        new_time_limit = (float)world_pending_limit_seconds;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-world: mission time limit set to %d s",
                       world_pending_limit_seconds);
        world_pending_limit_seconds = -1;
    }

    *out_n_tick = new_n_tick;
    *out_start_hour_bits = world_float_to_bits(new_start_hour);
    *out_time_limit_bits = world_float_to_bits(new_time_limit);

    double live_elapsed_hours = (double)new_n_tick / ((double)fps * 3600.0);
    double live_hour = (double)new_start_hour + live_elapsed_hours;
    int live_minutes = (int)(live_hour * 60.0 + 0.5);
    if (live_minutes < 0)
        live_minutes = 0;
    world_live_minutes = live_minutes;
    world_live_elapsed_seconds = new_n_tick / fps;
    world_live_limit_seconds = (int)(new_time_limit + 0.5);
    world_live_valid = 1;
}

/* ---- page behaviour ------------------------------------------------------- */

int toolkit_menu_world_handles_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_OPEN_WORLD:
    case TOOLKIT_MENU_ACTION_OPEN_SYSTEM:
    case TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION:
    case TOOLKIT_MENU_ACTION_WORLD_SET_HOUR:
    case TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME:
    case TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME:
    case TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT:
    case TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION:
    case TOOLKIT_MENU_ACTION_WORLD_REFRESH_DISPLAY:
    case TOOLKIT_MENU_ACTION_SYSTEM_EXIT:
        return 1;
    default:
        return 0;
    }
}

static int world_read_input(int input_id, char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    return toolkit_menu_screen_input_text(world_screen, input_id, out, size) && out[0];
}

static void world_input_mark_touched(int input_id)
{
    if (input_id >= 0 && input_id < 32)
        world_input_touched |= 1u << (unsigned)input_id;
}

static int world_input_touched_flag(int input_id)
{
    if (input_id < 0 || input_id >= 32)
        return 0;
    return (world_input_touched & (1u << (unsigned)input_id)) != 0u;
}

int toolkit_menu_world_run_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_OPEN_WORLD:
        toolkit_menu_open_page(world_screen);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: World opened");
        return 1;
    case TOOLKIT_MENU_ACTION_OPEN_SYSTEM:
        toolkit_menu_open_page(system_screen);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: System opened");
        return 1;
    case TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION: {
        char text[64];
        int mission = 0;
        if (!world_read_input(TOOLKIT_MENU_INPUT_MISSION, text, sizeof(text)) ||
            !world_parse_int(text, WORLD_MISSION_MIN, WORLD_MISSION_MAX, &mission)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-menu: mission must be a level number 1..14");
            return 0;
        }
        world_level_request = mission;
        world_live_mission = mission;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission %d requested",
                       mission);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_WORLD_SET_HOUR: {
        char text[64];
        int hour_hundredths = 0;
        if (!world_read_input(TOOLKIT_MENU_INPUT_WORLD_HOUR, text, sizeof(text)) ||
            !world_parse_hour_hundredths(text, &hour_hundredths)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-menu: world hour must be 0..24");
            return 0;
        }
        world_pending_hour_hundredths = hour_hundredths;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: world hour %.2f armed",
                       (double)hour_hundredths / 100.0);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME: {
        char text[64];
        int seconds = 0;
        if (!world_read_input(TOOLKIT_MENU_INPUT_MISSION_TIME, text, sizeof(text)) ||
            !world_parse_int(text, 0, WORLD_SECONDS_MAX, &seconds)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-menu: mission time must be 0..86400 seconds");
            return 0;
        }
        world_pending_seconds = seconds;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission time %d s armed",
                       seconds);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME:
        world_reset_pending = 1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission time reset armed");
        return 1;
    case TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT: {
        char text[64];
        int seconds = 0;
        if (!world_read_input(TOOLKIT_MENU_INPUT_TIME_LIMIT, text, sizeof(text)) ||
            !world_parse_int(text, 0, WORLD_SECONDS_MAX, &seconds)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-menu: mission time limit must be 0..86400 seconds");
            return 0;
        }
        world_pending_limit_seconds = seconds;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission time limit %d s armed",
                       seconds);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION:
        world_level_request = WORLD_REQUEST_RESTART;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission restart requested");
        return 1;
    case TOOLKIT_MENU_ACTION_WORLD_REFRESH_DISPLAY:
        world_refresh_display();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: display mode refreshed");
        return 1;
    case TOOLKIT_MENU_ACTION_SYSTEM_EXIT:
        world_exit_request = 1;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: exit game requested");
        return 1;
    default:
        return 0;
    }
}

int toolkit_menu_world_toggle_value(int toggle_id)
{
    if (toggle_id == TOOLKIT_MENU_TOGGLE_PAUSE)
        return world_game_pause_hold ? 1 : 0;
    if (toggle_id == TOOLKIT_MENU_TOGGLE_MISSION_PAUSE)
        return world_clock_paused ? 1 : 0;
    return -1;
}

int toolkit_menu_world_set_toggle(int toggle_id, int enabled)
{
    int on = enabled ? 1 : 0;
    if (toggle_id == TOOLKIT_MENU_TOGGLE_PAUSE) {
        world_game_pause_hold = on;
        if (on)
            world_set_game_paused(1);
        else if (!toolkit_menu_active_screen())
            world_set_game_paused(0);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: game pause %s",
                       on ? "on" : "off");
        return 1;
    }
    if (toggle_id == TOOLKIT_MENU_TOGGLE_MISSION_PAUSE) {
        world_clock_paused = on;
        world_paused_n_tick = -1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission time %s",
                       on ? "paused" : "resumed");
        return 1;
    }
    return 0;
}

/* ---- per-frame service ---------------------------------------------------- */

void toolkit_menu_world_tick(void)
{
    if (world_exit_request && toolkit_menu_active_screen() == 0) {
        world_exit_request = 0;
        user32_post_message(0x0010u, 0u, 0u);   /* WM_CLOSE, the window manager path */
        return;
    }
    if (!world_level_request)
        return;
    if (toolkit_menu_active_screen() != 0)
        return;
    int request = world_level_request;
    world_level_request = 0;
    if (request == WORLD_REQUEST_RESTART) {
        /* Flow request 5 is the game's own restart: LevelRestart + FramesSet. */
        Flow_SetRequest(5);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission restart dispatched");
        return;
    }
    if (!world_set_mission(request)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-menu: mission %d not set",
                       request);
        return;
    }
    Flow_SetRequest(4);
    Game *game = Game_Get();
    if (game)
        Task_Delete((Task *)(uintptr_t)igi_guest_addr(game));
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission %d loading", request);
}

/* ---- InputBox prefill / submit ------------------------------------------- */

int toolkit_menu_world_prefill_text(int input_id, char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    if (input_id == TOOLKIT_MENU_INPUT_WORLD_CLOCK) {
        if (!world_live_valid) {
            snprintf(out, size, "--:--");
            return 1;
        }
        int minutes = world_live_minutes % (24 * 60);
        snprintf(out, size, "%02d:%02d", minutes / 60, minutes % 60);
        return 1;
    }
    if (world_input_touched_flag(input_id) || !world_live_valid)
        return 0;
    switch (input_id) {
    case TOOLKIT_MENU_INPUT_MISSION:
        if (world_live_mission <= 0)
            return 0;
        snprintf(out, size, "%d", world_live_mission);
        return 1;
    case TOOLKIT_MENU_INPUT_WORLD_HOUR: {
        int minutes = world_live_minutes % (24 * 60);
        snprintf(out, size, "%d.%02d", minutes / 60, (minutes % 60) * 100 / 60);
        return 1;
    }
    case TOOLKIT_MENU_INPUT_MISSION_TIME:
        snprintf(out, size, "%d", world_live_elapsed_seconds);
        return 1;
    case TOOLKIT_MENU_INPUT_TIME_LIMIT:
        snprintf(out, size, "%d", world_live_limit_seconds);
        return 1;
    default:
        return 0;
    }
}

int toolkit_menu_world_submit_input(int input_id, const char *text)
{
    int handled = 0;
    if (input_id == TOOLKIT_MENU_INPUT_MISSION) {
        handled = 1;
        world_input_mark_touched(input_id);
        return handled;
    }
    if (input_id == TOOLKIT_MENU_INPUT_WORLD_CLOCK)
        return 1;
    if (input_id == TOOLKIT_MENU_INPUT_WORLD_HOUR) {
        int hour_hundredths = 0;
        if (world_parse_hour_hundredths(text, &hour_hundredths)) {
            world_pending_hour_hundredths = hour_hundredths;
            world_input_mark_touched(input_id);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: world hour %.2f armed",
                           (double)hour_hundredths / 100.0);
        }
        return 1;
    }
    if (input_id == TOOLKIT_MENU_INPUT_MISSION_TIME) {
        int seconds = 0;
        if (world_parse_int(text, 0, WORLD_SECONDS_MAX, &seconds)) {
            world_pending_seconds = seconds;
            world_input_mark_touched(input_id);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: mission time %d s armed",
                           seconds);
        }
        return 1;
    }
    if (input_id == TOOLKIT_MENU_INPUT_TIME_LIMIT) {
        int seconds = 0;
        if (world_parse_int(text, 0, WORLD_SECONDS_MAX, &seconds)) {
            world_pending_limit_seconds = seconds;
            world_input_mark_touched(input_id);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-menu: mission time limit %d s armed", seconds);
        }
        return 1;
    }
    return 0;
}

/* ---- console commands ---------------------------------------------------- */

static int world_console_toggle(const char *text)
{
    if (!text)
        return -1;
    if (strcmp(text, "on") == 0 || strcmp(text, "1") == 0 || strcmp(text, "true") == 0)
        return 1;
    if (strcmp(text, "off") == 0 || strcmp(text, "0") == 0 || strcmp(text, "false") == 0)
        return 0;
    return -1;
}

static void world_status_line(char *out, size_t size)
{
    if (!out || size == 0)
        return;
    out[0] = '\0';
    int minutes = world_live_valid ? world_live_minutes % (24 * 60) : 0;
    snprintf(out, size,
             "clock=%02d:%02d elapsed=%ds limit=%ds paused=%d pause_hold=%d mission=%d",
             minutes / 60, minutes % 60, world_live_elapsed_seconds,
             world_live_limit_seconds, world_clock_paused, world_game_pause_hold,
             world_live_mission);
}

void toolkit_menu_world_status(char *out, size_t size)
{
    world_status_line(out, size);
}

int toolkit_menu_world_console(int token_count, char **tokens, int *result)
{
    if (token_count <= 0 || !tokens || !tokens[0])
        return 0;
    const char *command = tokens[0];
    if (result)
        *result = 0;
    if (strcmp(command, "mission") == 0) {
        int mission = 0;
        if (token_count != 2 || !world_parse_int(tokens[1], WORLD_MISSION_MIN,
                                                 WORLD_MISSION_MAX, &mission)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: mission needs a level number 1..14");
            if (result)
                *result = -1;
            return 1;
        }
        world_level_request = mission;
        world_live_mission = mission;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mission %d requested",
                       mission);
        return 1;
    }
    if (strcmp(command, "worldtime") == 0 || strcmp(command, "worldhour") == 0) {
        if (token_count == 1) {
            char status[160];
            world_status_line(status, sizeof(status));
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: world %s", status);
            return 1;
        }
        int hour_hundredths = 0;
        if (token_count != 2 || !world_parse_hour_hundredths(tokens[1], &hour_hundredths)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: worldtime needs an hour 0..24");
            if (result)
                *result = -1;
            return 1;
        }
        world_pending_hour_hundredths = hour_hundredths;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: world hour %.2f armed",
                       (double)hour_hundredths / 100.0);
        return 1;
    }
    if (strcmp(command, "missiontime") == 0) {
        if (token_count == 1) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-console: mission time %ds (%s)",
                           world_live_elapsed_seconds,
                           world_clock_paused ? "paused" : "running");
            return 1;
        }
        if (token_count == 2 && strcmp(tokens[1], "pause") == 0) {
            world_clock_paused = 1;
            world_paused_n_tick = -1;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mission time paused");
            return 1;
        }
        if (token_count == 2 && strcmp(tokens[1], "resume") == 0) {
            world_clock_paused = 0;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mission time resumed");
            return 1;
        }
        if (token_count == 2 && strcmp(tokens[1], "reset") == 0) {
            world_reset_pending = 1;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mission time reset armed");
            return 1;
        }
        int seconds = 0;
        if (token_count != 2 || !world_parse_int(tokens[1], 0, WORLD_SECONDS_MAX, &seconds)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: missiontime needs seconds, pause, resume or reset");
            if (result)
                *result = -1;
            return 1;
        }
        world_pending_seconds = seconds;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mission time %d s armed",
                       seconds);
        return 1;
    }
    if (strcmp(command, "timelimit") == 0) {
        int seconds = 0;
        if (token_count != 2 || !world_parse_int(tokens[1], 0, WORLD_SECONDS_MAX, &seconds)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: timelimit needs seconds 0..86400");
            if (result)
                *result = -1;
            return 1;
        }
        world_pending_limit_seconds = seconds;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: time limit %d s armed",
                       seconds);
        return 1;
    }
    if (strcmp(command, "restart") == 0) {
        world_level_request = WORLD_REQUEST_RESTART;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: restart requested");
        return 1;
    }
    if (strcmp(command, "pause") == 0) {
        int toggle = token_count == 2 ? world_console_toggle(tokens[1]) : -1;
        if (toggle < 0) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: pause needs on or off");
            if (result)
                *result = -1;
            return 1;
        }
        world_game_pause_hold = toggle;
        world_set_game_paused(toggle);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: pause %s",
                       toggle ? "on" : "off");
        return 1;
    }
    if (strcmp(command, "refresh") == 0) {
        world_refresh_display();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: display refreshed");
        return 1;
    }
    if (strcmp(command, "quit") == 0) {
        world_exit_request = 1;
        toolkit_menu_close_menu();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: quit requested");
        return 1;
    }
    return 0;
}

#endif /* IGI_MODS_ADVANCED */
