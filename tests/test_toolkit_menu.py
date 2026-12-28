"""Reversed Mods - Code below here updated to add mods to original game menu tests.

The Reversed Mods page is a small wrapper over the retail MenuManager: the
test compiles the model/script writer and the live guest bridge with the host
compiler and drives them against a seeded guest memory image and a fake native
dispatch.  It asserts the QSC task shape, the toggle/action dispatch into the
existing cheat gates, the MenuManager_RequestScreen/LeaveMenus calls, the
dynamic overlay/console list contents and the script callback plumbing.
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

static char log_output[16384];
static size_t log_used;

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev;
    va_list arguments;
    va_start(arguments, fmt);
    int written = vsnprintf(log_output + log_used, sizeof(log_output) - log_used, fmt, arguments);
    va_end(arguments);
    if (written > 0) {
        size_t room = sizeof(log_output) - log_used;
        log_used += (size_t)written < room ? (size_t)written : room - 1u;
        if (log_used + 1u < sizeof(log_output))
            log_output[log_used++] = '\n';
    }
}

const SrcFuncMeta g_src_active_meta[] = { { 0, "", "", 0, 0, 0 } };
const uint32_t g_src_active_meta_count = 0u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    (void)address;
    return NULL;
}

static Ctx fake_context;
static uint32_t scratch_next = 0x00400000u;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    (void)align;
    uint32_t result = scratch_next;
    scratch_next += (size + 15u) & ~15u;
    if (scratch_next >= g_guest_mem_size)
        return 0;
    memset(g_mem + result, 0, size);
    return result;
}

uint32_t scratch_strdup_permanent(const char *text)
{
    uint32_t length = (uint32_t)strlen(text) + 1u;
    uint32_t address = scratch_alloc_permanent(length, 1);
    if (address)
        memcpy(g_mem + address, text, length);
    return address;
}

#define MAX_THUNKS 16
static GuestFn thunk_functions[MAX_THUNKS];
static const char *thunk_names[MAX_THUNKS];
static int thunk_count;

uint32_t thunk_register(GuestFn fn, const char *name)
{
    for (int index = 0; index < thunk_count; index++)
        if (thunk_functions[index] == fn)
            return 0xFE000000u + (uint32_t)index * 4u;
    if (thunk_count >= MAX_THUNKS)
        return 0;
    thunk_functions[thunk_count] = fn;
    thunk_names[thunk_count] = name;
    thunk_count++;
    return 0xFE000000u + (uint32_t)(thunk_count - 1) * 4u;
}

#define MAX_CALLS 128
static uint32_t call_addresses[MAX_CALLS];
static uint32_t call_arguments[MAX_CALLS][4];
static int call_counts[MAX_CALLS];
static int call_count;

static uint32_t fake_manager = 0x00300000u;
static uint32_t fake_root = 0x00280000u;
static uint32_t fake_game = 0x00270000u;
static uint32_t fake_screen_task = 0x00310000u;
static int requested_screen;
static int requested_manager_seen = -1;
static int left_screen;
static int left_reason;
static int registered_functions;
static int registered_int_functions;
static int task_new_calls;
static int request_calls;
static int leave_calls;

static uint32_t script_args_int_value(uint32_t script_args, int index);

int Flow_GetFps(void) { return 60; }
void *Task_FindById(int task_id)
{
    if (task_id >= TOOLKIT_MENU_ROOT_SCREEN_ID && task_id <= TOOLKIT_MENU_CONSOLE_SCREEN_ID)
        return (void *)(uintptr_t)fake_screen_task;
    return NULL;
}
void *Task_FindChild(void *task, uint16_t type) { (void)task; (void)type; return (void *)(uintptr_t)fake_manager; }
void *Task_FindLastChild(void *task, uint16_t type) { (void)task; (void)type; return (void *)(uintptr_t)0x00320000u; }
uint16_t TaskType_Find(const char *name) { (void)name; return 99u; }
uint16_t MenuManager_GetType(void) { return 42u; }
void *MenuManager_RequestScreen(void *out, void *manager, void *data)
{
    (void)out;
    request_calls++;
    requested_manager_seen = (int)(uintptr_t)manager;
    requested_screen = (int)script_args_int_value((uint32_t)(uintptr_t)data, 0);
    return NULL;
}
void *MenuManager_LeaveMenus(void *out, void *manager, void *data)
{
    (void)out; (void)manager;
    leave_calls++;
    left_screen = (int)script_args_int_value((uint32_t)(uintptr_t)data, 0);
    left_reason = (int)script_args_int_value((uint32_t)(uintptr_t)data, 1);
    return NULL;
}
void Task_Broadcast(void *task, uint8_t event, void *data) { (void)task; (void)event; (void)data; }
void ListBox_AddItem(const char *text, int id) { (void)text; (void)id; }
void ListBox_Layout(void *list_box) { (void)list_box; }
uint32_t Script_RegisterFunction(uint32_t name, uint32_t callback, uint32_t data, uint32_t argc)
{ (void)name; (void)callback; (void)data; (void)argc; registered_functions++; return 0; }
void Script_RegisterIntFunction(const char *text, void *data, void *data2, int argc)
{ (void)text; (void)data; (void)data2; (void)argc; registered_int_functions++; }
uint8_t Param_GetChangedEvent(void) { return 3u; }
int Script_GetArgInt(void *args, int index) { return (int)script_args_int_value((uint32_t)(uintptr_t)args, index); }
uint32_t Script_GetArgString(void *args, int index, uint32_t buffer, uint32_t size)
{ (void)args; (void)index; snprintf((char *)(g_mem + buffer), size, "set menu_probe 9"); return buffer; }

static uint32_t script_args_int_value(uint32_t script_args, int index)
{
    uint32_t list = RD32(script_args + 8u);
    uint32_t expression = RD32(list + (uint32_t)index * 4u);
    return RD32(expression + 8u);
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context;
    if (call_count < MAX_CALLS) {
        call_addresses[call_count] = address;
        call_counts[call_count] = argument_count;
        for (int index = 0; index < argument_count && index < 4; index++)
            call_arguments[call_count][index] = arguments[index];
        call_count++;
    }
    switch (address) {
    case 0x00418AF0u:   /* MenuManager_GetType */
        return 42u;
    case 0x00401BE0u:   /* Task_FindChild */
        return fake_manager;
    case 0x004F1030u: { /* Task_FindById */
        int task_id = (int)arguments[0];
        if (task_id >= TOOLKIT_MENU_ROOT_SCREEN_ID &&
            task_id <= TOOLKIT_MENU_CONSOLE_SCREEN_ID)
            return fake_screen_task;
        return 0;
    }
    case 0x004F0780u:   /* Task_New (script entry): creates the task tree in C */
        task_new_calls++;
        return 0;
    case 0x00401A70u:   /* TaskType_Find */
        return 99u;
    case 0x00401C10u:   /* Task_FindLastChild */
        return 0x00320000u;
    case 0x004F1A70u:   /* Param_GetChangedEvent */
        return 3u;
    case 0x004B8890u:   /* Script_RegisterFunction */
        registered_functions++;
        return 0;
    case 0x004B88C0u:   /* Script_RegisterIntFunction */
        registered_int_functions++;
        return 0;
    case 0x004B8A20u:   /* Script_GetArgInt */
        return script_args_int_value(arguments[0], (int)arguments[1]);
    case 0x004B8A80u:   /* Script_GetArgString */
        snprintf((char *)(g_mem + arguments[2]), arguments[3], "set menu_probe 9");
        return arguments[2];
    case 0x004174A0u:   /* MenuManager_RequestScreen */
        request_calls++;
        requested_manager_seen = (int)arguments[1];
        requested_screen = (int)script_args_int_value(arguments[2], 0);
        return 0;
    case 0x00417790u:   /* MenuManager_LeaveMenus */
        leave_calls++;
        left_screen = (int)script_args_int_value(arguments[2], 0);
        left_reason = (int)script_args_int_value(arguments[2], 1);
        return 0;
    case 0x00402870u:   /* Flow_GetFps */
        return 60u;
    case 0x00416D60u:   /* Game_SetPaused */
        return 0;
    case 0x0041F2D0u:   /* ListBox_AddItem */
        return 0;
    default:
        return 0;
    }
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static GuestFn find_thunk(const char *name)
{
    for (int index = 0; index < thunk_count; index++)
        if (strcmp(thunk_names[index], name) == 0)
            return thunk_functions[index];
    return NULL;
}

/* Build a script argument list (non-QVM Expr evaluate form) for a callback. */
static uint32_t build_call_args(const int *values, int count)
{
    uint32_t base = scratch_alloc_permanent(16u + (uint32_t)count * 48u, 4);
    uint32_t argv = base;
    uint32_t script_args = base + 128u;
    for (int index = 0; index < count; index++) {
        uint32_t expression = base + 16u + (uint32_t)index * 48u;
        g_mem[expression] = 1;
        g_mem[expression + 1] = 0;
        WR32(expression + 8u, (uint32_t)values[index]);
        WR32(argv + (uint32_t)index * 4u, expression);
    }
    WR32(script_args, (uint32_t)count);
    WR32(script_args + 4u, 0u);
    WR32(script_args + 8u, argv);
    return script_args;
}

static uint32_t invoke_script_fn(GuestFn fn, uint32_t script_args)
{
    uint32_t stack = 0x00200000u;
    uint32_t out = scratch_alloc_permanent(24u, 4);
    WR32(stack, 0xFDFDFD00u);
    WR32(stack + 4u, out);
    WR32(stack + 8u, 0u);
    WR32(stack + 12u, script_args);
    memset(&fake_context, 0, sizeof(fake_context));
    fake_context.r[4] = stack;
    fn(&fake_context);
    check(fake_context.r[4] == stack + 4u, "cdecl script callback pops only its return address");
    check((uint32_t)fake_context.r[0] == out, "script callback returns the out slot");
    return out;
}

static int collected_count;
static char collected_lines[16][64];

static void collect_line(void *context, const char *label, int id)
{
    (void)context;
    (void)id;
    if (collected_count < 16)
        snprintf(collected_lines[collected_count++], sizeof(collected_lines[0]), "%s", label);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    snprintf(g_game_dir, sizeof(g_game_dir), "%s", argv[1]);

    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_overlay = 1;
    g_rt_config.toolkit_console = 1;
    toolkit_cheats_reset();
    toolkit_console_reset();

    /* 1. The model has the three pages and the rows the owner asked for. */
    toolkit_menu_init();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(TOOLKIT_MENU_ROOT_SCREEN_ID);
    check(root != NULL, "root Reversed Mods page exists");
    check(root && root->row_count >= 5, "root page has the five mod rows");
    check(root && strcmp(root->rows[0].label, "God Mode") == 0, "row 0 is God Mode");
    check(root && strcmp(root->rows[1].label, "Unlimited Ammo") == 0, "row 1 is Unlimited Ammo");
    check(root && strcmp(root->rows[2].label, "Slow Motion") == 0, "row 2 is Slow Motion");
    check(root && strcmp(root->rows[3].label, "Teleport") == 0, "row 3 is Teleport");
    check(root && strcmp(root->rows[4].label, "Weapon") == 0, "row 4 is Weapon");
    check(toolkit_menu_find_screen(TOOLKIT_MENU_OVERLAY_SCREEN_ID) != NULL,
          "Debug Overlay page exists");
    check(toolkit_menu_find_screen(TOOLKIT_MENU_CONSOLE_SCREEN_ID) != NULL,
          "Console page exists");

    /* 2. The row click expressions carry the retail MenuManager calls. */
    char action_script[192];
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_TELEPORT, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(0)") == 0,
          "Teleport calls the runtime action callback");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_OPEN_OVERLAY, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "MenuManager_RequestScreen(2001, FALSE)") == 0,
          "the overlay row requests the Debug Overlay page");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_OPEN_CONSOLE, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "MenuManager_RequestScreen(2002, FALSE)") == 0,
          "the console row requests the Console page");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESUME, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(4) - MenuManager_LeaveMenus(900, 9)") == 0,
          "the Close row leaves the retail in-game menu");

    /* 3. Toggle and action dispatch into the existing cheat gates. */
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_GOD, 1) == 1, "God Mode toggle accepted");
    check(toolkit_cheat_god_enabled() == 1 && toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_GOD) == 1,
          "God Mode toggle flips the gate the death body reads");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_GOD, 0);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_AMMO, 1);
    check(toolkit_cheat_ammo_enabled() == 1, "Unlimited Ammo toggle flips the ammo gate");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_AMMO, 0);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 1);
    check(toolkit_cheat_slow_percent() == 50, "Slow Motion toggle selects half speed");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 0);
    check(toolkit_cheat_slow_percent() == 100, "Slow Motion toggle off restores 100%");

    toolkit_menu_set_teleport_target(12.5, -3.0, 7.25);
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_TELEPORT) == 1, "Teleport action runs");
    double tx = 0, ty = 0, tz = 0;
    check(toolkit_cheat_teleport_take(&tx, &ty, &tz) == 1, "Teleport armed the body target");
    check(tx == 12.5 && ty == -3.0 && tz == 7.25, "Teleport target carries the world coordinates");
    toolkit_menu_set_weapon_grant(7, 30);
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON) == 1, "Weapon action runs");
    check(toolkit_cheat_weapon_pending() == 1, "Weapon action armed the grant");

    int requested_hook = 0;
    toolkit_menu_set_request_handler((void (*)(int))0);
    (void)requested_hook;

    /* 4. Live bridge: a seeded Game/MenuManager tree opens the page. */
    WR32(0x0057BABCu, fake_game);
    WR32(fake_game + 0x44u, fake_root);
    toolkit_menu_key(0x42, 1);   /* F8: open the Reversed Mods page */
    toolkit_menu_tick();
    check(task_new_calls >= 4, "the page tasks are created in C with Task_New");
    check(request_calls >= 1 && requested_manager_seen == (int)fake_manager,
          "MenuManager_RequestScreen was called with the live manager");
    check(requested_screen == TOOLKIT_MENU_ROOT_SCREEN_ID, "the root page was requested");
    check(registered_functions + registered_int_functions == 7,
          "seven script callbacks are registered");

    /* 5. The registered script callbacks reach the same dispatch. */
    GuestFn set_toggle = find_thunk("IGI_RM_SetToggle");
    GuestFn get_toggle = find_thunk("IGI_RM_GetToggle");
    GuestFn action_toggle = find_thunk("IGI_RM_Action");
    check(set_toggle && get_toggle && action_toggle, "the menu callbacks registered thunks");
    if (set_toggle && get_toggle && action_toggle) {
        int set_args[2] = { TOOLKIT_MENU_TOGGLE_GOD, 1 };
        uint32_t call_args = build_call_args(set_args, 2);
        uint32_t out = invoke_script_fn(set_toggle, call_args);
        check(RD32(out) == 1, "IGI_RM_SetToggle reports success");
        check(toolkit_cheat_god_enabled() == 1, "IGI_RM_SetToggle(0,1) enables God Mode");
        int get_args[1] = { TOOLKIT_MENU_TOGGLE_GOD };
        out = invoke_script_fn(get_toggle, build_call_args(get_args, 1));
        check(RD32(out) == 1, "IGI_RM_GetToggle(0) reads the live gate");
        toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_GOD, 0);
        toolkit_menu_set_teleport_target(1.0, 2.0, 3.0);
        int action_args[1] = { TOOLKIT_MENU_ACTION_TELEPORT };
        out = invoke_script_fn(action_toggle, build_call_args(action_args, 1));
        check(RD32(out) == 1 && toolkit_cheat_teleport_pending(), "IGI_RM_Action arms the action");
    }

    /* 6. Request/leave wrappers carry their screen ids through ScriptArgs. */
    request_calls = 0;
    check(toolkit_menu_request(TOOLKIT_MENU_CONSOLE_SCREEN_ID) == 1, "request wrapper succeeds");
    check(request_calls == 1 && requested_screen == TOOLKIT_MENU_CONSOLE_SCREEN_ID,
          "request wrapper passes the screen id to MenuManager_RequestScreen");
    check(toolkit_menu_leave(TOOLKIT_MENU_IN_GAME_SCREEN_ID, 9) == 1, "leave wrapper succeeds");
    check(leave_calls == 1 && left_screen == 900 && left_reason == 9,
          "leave wrapper passes the in-game screen and idle reason to MenuManager_LeaveMenus");

    /* 7. Dynamic lists: overlay lines and console scrollback. */
    WR32(TOOLKIT_TASK_COUNT_ADDRESS, 77u);
    toolkit_menu_set_frame_rate(60.0);
    collected_count = 0;
    int overlay_rows = toolkit_menu_fill_list(TOOLKIT_MENU_LIST_OVERLAY, collect_line, NULL);
    check(overlay_rows >= 4, "the overlay list offers its lines");
    int found_tasks = 0;
    for (int index = 0; index < collected_count; index++)
        if (strstr(collected_lines[index], "TASKS 77") != NULL)
            found_tasks = 1;
    check(found_tasks, "the overlay list shows the task count the overlay module reads");

    toolkit_console_reset();
    check(toolkit_console_submit_line("set menu_probe 9") == 0, "console command line runs");
    collected_count = 0;
    int console_rows = toolkit_menu_fill_list(TOOLKIT_MENU_LIST_CONSOLE, collect_line, NULL);
    check(console_rows == 2, "the console list shows the echoed command and its output");
    check(strstr(collected_lines[0], "> set menu_probe 9") != NULL,
          "the first console row echoes the command");

    /* 8. The console InputBox callback submits its text. */
    GuestFn submit = find_thunk("IGI_RM_SubmitInput");
    check(submit != NULL, "the console submit callback registered");
    if (submit) {
        int submit_args[2] = { TOOLKIT_MENU_INPUT_CONSOLE, 0 };
        uint32_t call_args = build_call_args(submit_args, 2);
        invoke_script_fn(submit, call_args);
        check(strstr(log_output, "set menu_probe = 9") != NULL,
              "the InputBox callback ran the typed console command");
    }

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit menu checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_menu_model_and_bridge(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_menu_harness.c"
    source.write_text(HARNESS_SOURCE)
    game_dir = tmp_path / "game"
    (game_dir / "menusystem").mkdir(parents=True)
    binary = tmp_path / "toolkit_menu_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
            str(ROOT / "runtime" / "src" / "toolkit_menu_game.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "runtime" / "src" / "toolkit.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary), str(game_dir)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit menu checks passed" in proc.stdout
