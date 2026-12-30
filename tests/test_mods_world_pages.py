"""Reversed Mods advanced edition - World and System pages behind IGI_MODS_ADVANCED.

The advanced binary adds two pages on top of the basic Reversed Mods set.  These
host-compiled checks pin the page registration, the LevelFlow clock gate math
(World Hour / Mission Time / Pause / Reset / Time Limit), the toggles, the level
change queue and the advanced console commands; a second compile without the
macro asserts the basic page set is unchanged.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_menu.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;
char g_game_dir[1024];

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

int toolkit_state_enabled(void) { return 0; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}

int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{
    (void)fps; (void)lines;
    return 0;
}

int toolkit_console_scrollback_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines)
{
    (void)lines; (void)max_lines;
    return 0;
}

int toolkit_console_submit_line(const char *line)
{
    (void)line;
    return 0;
}

static Ctx fake_context;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

static int symbol_calls;
static char last_symbol[64];
uint32_t guest_call(Ctx *context, uint32_t address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context;
    (void)address;
    (void)argument_count;
    (void)arguments;
    return 0;
}

uint32_t src_symbol_address(const char *function_name)
{
    if (!function_name)
        return 0u;
    symbol_calls++;
    snprintf(last_symbol, sizeof(last_symbol), "%s", function_name);
    if (strcmp(function_name, "Game_SetMission") == 0)
        return 0x00415890u;
    if (strcmp(function_name, "Game_SetDisplayMode") == 0)
        return 0x00416010u;
    if (strcmp(function_name, "Game_SetPaused") == 0)
        return 0x00416D60u;
    if (strcmp(function_name, "Game_IsPaused") == 0)
        return 0x00416D80u;
    return 0u;
}

static uint32_t scratch_bump = 0x500000u;
uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    uint32_t address = scratch_bump;
    if (align > 1u)
        address = (address + align - 1u) & ~(align - 1u);
    scratch_bump = address + ((size + 3u) & ~3u);
    return address;
}

int Flow_GetFps(void)
{
    return 30;
}

static int flow_requests[8];
static int flow_request_count;
void Flow_SetRequest(int event)
{
    if (flow_request_count < 8)
        flow_requests[flow_request_count++] = event;
}

static int mission_set_ids[4];
static int mission_set_count;
typedef struct ScriptValue ScriptValue;
ScriptValue *Game_SetMission(ScriptValue *script_value, void *data, void *args)
{
    (void)data;
    uint32_t args_address = (uint32_t)(uintptr_t)args;
    uint32_t list_address = *(uint32_t *)(g_mem + args_address + 8u);
    uint32_t expression = *(uint32_t *)(g_mem + list_address);
    int mission_id = *(int32_t *)(g_mem + expression + 8u);
    if (mission_set_count < 4)
        mission_set_ids[mission_set_count++] = mission_id;
    return script_value;
}

typedef struct Game Game;
Game *Game_Get(void)
{
    return (Game *)(uintptr_t)0x00100000u;
}

void Task_Delete(void *task)
{
    (void)task;
}

static int close_requests;

void user32_post_message(uint32_t msg, uint32_t wparam, uint32_t lparam)
{
    (void)wparam;
    (void)lparam;
    if (msg == 0x0010u)
        close_requests++;
}

/* InputBox text the World page rows show: the harness owns the strings. */
static char input_values[16][64];

int toolkit_menu_screen_input_text(int screen_id, int input_id, char *out, size_t size)
{
    (void)screen_id;
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    if (input_id < 0 || input_id >= 16 || !input_values[input_id][0])
        return 0;
    snprintf(out, size, "%s", input_values[input_id]);
    return 1;
}

void toolkit_menu_screen_input_set(int screen_id, int input_id, const char *text)
{
    (void)screen_id;
    if (input_id < 0 || input_id >= 16)
        return;
    snprintf(input_values[input_id], sizeof(input_values[input_id]), "%s", text ? text : "");
}

static void set_input(int input_id, const char *text)
{
    toolkit_menu_screen_input_set(0, input_id, text);
}

#ifdef IGI_MODS_ADVANCED
#include "toolkit_menu_world.h"

static uint32_t float_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static float bits_float(uint32_t bits)
{
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static int compare_float(float left, float right)
{
    float difference = left - right;
    return difference < 0.01f && difference > -0.01f;
}

static int requested_screen;
static int request_count;
static void record_page(int screen_id)
{
    requested_screen = screen_id;
    request_count++;
}

static int leave_count;
static void record_leave(void)
{
    leave_count++;
}

static const ToolkitMenuRow *row_named(ToolkitMenuScreen *screen, const char *label)
{
    for (int index = 0; index < screen->row_count; index++)
        if (strcmp(screen->rows[index].label, label) == 0)
            return &screen->rows[index];
    return NULL;
}

static void run_clock_step(int32_t n_tick, float start_hour, float time_limit,
                           int32_t *out_n_tick, float *out_hour, float *out_limit)
{
    int32_t new_n_tick = n_tick;
    uint32_t new_start_hour = float_bits(start_hour);
    uint32_t new_time_limit = float_bits(time_limit);
    toolkit_menu_world_clock_step(n_tick, float_bits(start_hour), float_bits(time_limit),
                                  &new_n_tick, &new_start_hour, &new_time_limit);
    *out_n_tick = new_n_tick;
    *out_hour = bits_float(new_start_hour);
    *out_limit = bits_float(new_time_limit);
}

static void check_pages(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root && root->row_count == 20, "root page has World/System rows");
    check(root && strcmp(root->rows[17].label, "World") == 0, "World row before Resume");
    check(root && strcmp(root->rows[18].label, "System") == 0, "System row before Resume");
    check(root && strcmp(root->rows[19].label, "Resume") == 0, "Resume stays last");
    check(root && root->rows[17].kind == TOOLKIT_MENU_ROW_ACTION &&
              root->rows[17].identifier == TOOLKIT_MENU_ACTION_OPEN_WORLD,
          "World row opens the World page");

    ToolkitMenuScreen *world = toolkit_menu_find_screen(toolkit_menu_world_screen_id());
    check(world && strcmp(world->title, "World") == 0, "World page exists");
    if (world) {
        check(world->row_count == 16, "World page row count");
        check(row_named(world, "World Time") != NULL, "World Time row");
        check(row_named(world, "World Hour") != NULL, "World Hour row");
        check(row_named(world, "Mission Time") != NULL, "Mission Time row");
        check(row_named(world, "Mission Time Limit") != NULL, "Mission Time Limit row");
        check(row_named(world, "Restart Mission") != NULL, "Restart Mission row");
        check(row_named(world, "Game Pause") != NULL, "Game Pause row");
        check(row_named(world, "Refresh Display") != NULL, "Refresh Display row");
        check(row_named(world, "Pause Mission Time") != NULL, "Pause Mission Time toggle");
    }
    ToolkitMenuScreen *system = toolkit_menu_find_screen(toolkit_menu_system_screen_id());
    check(system && strcmp(system->title, "System") == 0, "System page exists");
    check(system && row_named(system, "Exit Game") != NULL, "Exit Game row");

    toolkit_menu_set_request_handler(record_page);
    toolkit_menu_set_leave_handler(record_leave);
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_OPEN_WORLD);
    check(request_count == 1 && requested_screen == toolkit_menu_world_screen_id(),
          "Open World requests the World page");
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_OPEN_SYSTEM);
    check(request_count == 2 && requested_screen == toolkit_menu_system_screen_id(),
          "Open System requests the System page");
}

static void check_world_clock(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(record_page);
    toolkit_menu_set_leave_handler(record_leave);

    int32_t out_n_tick;
    float out_hour, out_limit;

    /* World Hour 0..24 sets startHour so the live clock reads the target. */
    set_input(TOOLKIT_MENU_INPUT_WORLD_HOUR, "14.5");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_SET_HOUR) == 1,
          "Set World Hour armed");
    run_clock_step(0, 0.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(compare_float(out_hour, 14.5f), "World Hour updates startHour");

    /* Mission Time sets nTick = seconds * fps and keeps the world hour. */
    set_input(TOOLKIT_MENU_INPUT_MISSION_TIME, "120");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME) == 1,
          "Set Mission Time armed");
    run_clock_step(0, 10.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 120 * 30, "Mission Time sets nTick to seconds * fps");
    check(compare_float(out_hour + 120.0f / 3600.0f, 10.0f),
          "Mission Time keeps the world hour");

    /* Time Limit writes the LevelFlow timeLimit float. */
    set_input(TOOLKIT_MENU_INPUT_TIME_LIMIT, "300");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT) == 1,
          "Set Time Limit armed");
    run_clock_step(0, 0.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(compare_float(out_limit, 300.0f), "Time Limit updates timeLimit");

    /* Pause holds nTick; resume lets it advance again. */
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE, 1) == 1,
          "Pause Mission Time toggle on");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE) == 1,
          "Pause Mission Time reports on");
    run_clock_step(900, 12.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 900, "Pause captures the mission tick");
    run_clock_step(960, 12.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 900, "Pause holds the mission tick");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE, 0) == 1,
          "Pause Mission Time toggle off");
    run_clock_step(1020, 12.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 1020, "Resume lets the mission clock advance");

    /* Reset sets nTick to 0 and keeps the world hour. */
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME) == 1,
          "Reset Mission Time armed");
    run_clock_step(3600, 10.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 0, "Reset Mission Time clears nTick");
    check(compare_float(out_hour, 10.0f + 3600.0f / (30.0f * 3600.0f)),
          "Reset Mission Time keeps the world hour");

    /* Out-of-range input is rejected loudly. */
    set_input(TOOLKIT_MENU_INPUT_WORLD_HOUR, "25");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_SET_HOUR) == 0,
          "World Hour above 24 is rejected");
    set_input(TOOLKIT_MENU_INPUT_MISSION_TIME, "-5");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME) == 0,
          "negative Mission Time is rejected");
}

static void check_pause_and_console(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(record_page);
    toolkit_menu_set_leave_handler(record_leave);

    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_PAUSE) == 0, "Game Pause starts off");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_PAUSE, 1) == 1, "Game Pause on");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_PAUSE) == 1, "Game Pause reports on");
    check(toolkit_menu_world_pause_hold() == 1, "Game Pause holds the pause");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_PAUSE, 0) == 1, "Game Pause off");

    char *tokens[4];
    int result = 0;
    tokens[0] = (char *)"worldtime";
    tokens[1] = (char *)"6.5";
    check(toolkit_menu_world_console(2, tokens, &result) == 1 && result == 0,
          "console worldtime handled");
    int32_t out_n_tick;
    float out_hour, out_limit;
    run_clock_step(0, 0.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(compare_float(out_hour, 6.5f), "console worldtime applied");

    tokens[0] = (char *)"missiontime";
    tokens[1] = (char *)"60";
    check(toolkit_menu_world_console(2, tokens, &result) == 1 && result == 0,
          "console missiontime handled");
    run_clock_step(0, 10.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(out_n_tick == 60 * 30, "console missiontime applied");

    tokens[0] = (char *)"missiontime";
    tokens[1] = (char *)"pause";
    check(toolkit_menu_world_console(2, tokens, &result) == 1, "console missiontime pause");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE) == 1,
          "console pause sets the toggle");

    tokens[0] = (char *)"missiontime";
    tokens[1] = (char *)"resume";
    check(toolkit_menu_world_console(2, tokens, &result) == 1, "console missiontime resume");
    tokens[0] = (char *)"missiontime";
    tokens[1] = (char *)"reset";
    check(toolkit_menu_world_console(2, tokens, &result) == 1, "console missiontime reset");

    tokens[0] = (char *)"timelimit";
    tokens[1] = (char *)"45";
    check(toolkit_menu_world_console(2, tokens, &result) == 1, "console timelimit handled");
    run_clock_step(0, 0.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(compare_float(out_limit, 45.0f), "console timelimit applied");

    tokens[0] = (char *)"pause";
    tokens[1] = (char *)"on";
    check(toolkit_menu_world_console(2, tokens, &result) == 1, "console pause on");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_PAUSE) == 1,
          "console pause sets the Game Pause toggle");

    tokens[0] = (char *)"refresh";
    int before = symbol_calls;
    check(toolkit_menu_world_console(1, tokens, &result) == 1, "console refresh handled");
    check(symbol_calls > before, "console refresh calls Game_SetDisplayMode");

    int quit_before = close_requests;
    tokens[0] = (char *)"quit";
    check(toolkit_menu_world_console(1, tokens, &result) == 1, "console quit handled");
    toolkit_menu_world_tick();
    check(close_requests == quit_before + 1, "console quit posts WM_CLOSE");

    tokens[0] = (char *)"mission";
    tokens[1] = (char *)"15";
    check(toolkit_menu_world_console(2, tokens, &result) == 1 && result == -1,
          "console mission rejects 15");

    /* Reset All clears the World page state too. */
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_PAUSE, 1);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE, 1);
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_RESET);
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_PAUSE) == 0, "Reset All clears pause");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_MISSION_PAUSE) == 0,
          "Reset All clears mission clock pause");
}

static void check_level_change(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(record_page);
    toolkit_menu_set_leave_handler(record_leave);
    flow_request_count = 0;
    mission_set_count = 0;
    leave_count = 0;

    /* Restart: closes the page, then Flow request 5 on the next tick. */
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION) == 1,
          "Restart Mission action");
    check(leave_count == 1, "Restart closes the Mods page first");
    toolkit_menu_world_tick();
    check(flow_request_count == 1 && flow_requests[0] == 5,
          "Restart sends Flow request 5 once the menu is closed");

    /* Mission select: Game_SetMission + Flow request 4 + Game task delete. */
    set_input(TOOLKIT_MENU_INPUT_MISSION, "7");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION) == 1,
          "Load Mission action");
    check(leave_count == 2, "Load Mission closes the Mods page first");
    toolkit_menu_world_tick();
    check(flow_request_count == 2 && flow_requests[1] == 4,
          "Load Mission sends Flow request 4");
    check(mission_set_count == 1 && mission_set_ids[0] == 7,
          "Load Mission selects the typed mission id");
}

static void check_prefill_and_submit(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(record_page);
    toolkit_menu_set_leave_handler(record_leave);
    int32_t out_n_tick;
    float out_hour, out_limit;
    run_clock_step(1800, 12.0f, 300.0f, &out_n_tick, &out_hour, &out_limit);

    char text[64];
    check(toolkit_menu_world_prefill_text(TOOLKIT_MENU_INPUT_WORLD_CLOCK, text, sizeof(text)) ==
              1 && strcmp(text, "12:01") == 0, "World Time prefill shows the live clock");
    check(toolkit_menu_world_prefill_text(TOOLKIT_MENU_INPUT_TIME_LIMIT, text, sizeof(text)) ==
              1 && strcmp(text, "300") == 0, "Time Limit prefill shows the live limit");
    check(toolkit_menu_world_prefill_text(TOOLKIT_MENU_INPUT_MISSION_TIME, text, sizeof(text)) ==
              1 && strcmp(text, "60") == 0, "Mission Time prefill shows elapsed seconds");

    /* Submitting the World Hour input applies it straight away. */
    check(toolkit_menu_world_submit_input(TOOLKIT_MENU_INPUT_WORLD_HOUR, "4") == 1,
          "World Hour input submit handled");
    run_clock_step(0, 12.0f, 0.0f, &out_n_tick, &out_hour, &out_limit);
    check(compare_float(out_hour, 4.0f), "World Hour input submit applies the hour");
    check(toolkit_menu_world_prefill_text(TOOLKIT_MENU_INPUT_WORLD_HOUR, text, sizeof(text)) ==
              0, "A typed World Hour is not overwritten by the prefill");
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem) {
        printf("no memory\n");
        return 2;
    }

    check_pages();
    check_world_clock();
    check_pause_and_console();
    check_level_change();
    check_prefill_and_submit();

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("world page checks passed\n");
    return 0;
}
#else
int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root && root->row_count == 18, "basic root page keeps 18 rows");
    check(root && strcmp(root->rows[17].label, "Resume") == 0,
          "basic root page ends on Resume");
    check(toolkit_menu_find_screen(TOOLKIT_MENU_SCREEN_ID_MIN + 4) == NULL,
          "basic build has no World page");
    check(toolkit_menu_find_screen(TOOLKIT_MENU_SCREEN_ID_MIN + 5) == NULL,
          "basic build has no System page");
    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("basic edition checks passed\n");
    return 0;
}
#endif
"""


def _build_harness(tmp_path: Path, advanced: bool) -> Path:
    source = tmp_path / ("world_harness_advanced.c" if advanced else "world_harness_basic.c")
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / ("world_harness_advanced" if advanced else "world_harness_basic")
    command = [
        "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
        str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
        str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
        str(ROOT / "runtime" / "src" / "toolkit_menu_world.c"),
        str(ROOT / "src" / "toolkit_guest.c"),
        f"-I{ROOT / 'runtime' / 'include'}",
        f"-I{ROOT / 'src'}",
        f"-I{ROOT / 'shim' / 'include'}",
    ]
    if advanced:
        command.insert(3, "-DIGI_MODS_ADVANCED=1")
    subprocess.run(command, check=True)
    return binary


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_world_pages_advanced(tmp_path: Path) -> None:
    binary = _build_harness(tmp_path, advanced=True)
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "world page checks passed" in proc.stdout


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_basic_edition_unchanged(tmp_path: Path) -> None:
    binary = _build_harness(tmp_path, advanced=False)
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "basic edition checks passed" in proc.stdout
