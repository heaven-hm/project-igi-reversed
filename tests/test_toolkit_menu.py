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

static char log_output[65536];
static size_t log_used;

static int status_calls;
static char last_status[256];

void toolkit_status_message(const char *text)
{
    status_calls++;
    snprintf(last_status, sizeof(last_status), "%s", text ? text : "");
}

void toolkit_status_message_clear(void)
{
}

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
void Task_Delete(void *task);
static uint32_t scratch_next = 0x00400000u;

int Task_GetCount(void)
{
    return (int)RD32(0x00567C58u);
}

int Human_GetState(void *human)
{
    (void)human;
    return 0;
}

char Human_IsCrouching(void *human)
{
    (void)human;
    return 0;
}

void Human_GetEyePos(double *out, void *human)
{
    (void)human;
    out[0] = out[1] = out[2] = out[3] = 0.0;
}

uint8_t Human_IsDead(int32_t human)
{
    (void)human;
    return 0;
}

void *Game_Get(void)
{
    return (void *)(uintptr_t)RD32(0x0057BABCu);
}

char Game_IsPaused(void)
{
    return 0;
}

void MenuManager_Run(void *menu_manager)
{
    (void)menu_manager;
}

uint32_t Mem_Alloc(int32_t size, int32_t align)
{
    return scratch_alloc_permanent((uint32_t)size, (uint32_t)align);
}

void MenuScreen_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BC04u); }
void MenuFrame_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BC10u); }
void MenuText_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BBF4u); }
void ToggleBox_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BBD0u); }
void ListBox_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BBDCu); }
void InputBox_GetParams(void *data, void **out) { (void)data; *(uint32_t *)out = RD32(0x0057BBC4u); }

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

uint32_t src_symbol_address(const char *function_name)
{
    if (strcmp(function_name, "Task_NewHead") == 0)
        return 0x004013B0u;
    if (strcmp(function_name, "Script_RegisterFunction") == 0)
        return 0x004B8890u;
    if (strcmp(function_name, "Script_RegisterIntFunction") == 0)
        return 0x004B88C0u;
    if (strcmp(function_name, "Mem_Alloc") == 0)
        return 0x004B0C60u;
    if (strcmp(function_name, "VarString_Bind") == 0)
        return 0x004F1400u;
    if (strcmp(function_name, "InputBox_Activate") == 0)
        return 0x0041DB30u;
    if (strcmp(function_name, "MenuManager_Run") == 0)
        return 0x00418080u;
    if (strcmp(function_name, "Game_IsPaused") == 0)
        return 0x00416D50u;
    if (strcmp(function_name, "Game_SetPaused") == 0)
        return 0x00416D60u;
    if (strcmp(function_name, "Task_Delete") == 0)
        return 0xF0000001u;
    return 0;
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

static uint32_t fake_manager = 0x00300000u;
static uint32_t current_manager = 0x00300000u;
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

static int used_task_ids[64];
static uintptr_t used_task_tasks[64];
static int used_task_count;
int Flow_GetFps(void) { return 60; }
uint32_t win32_tick_count(void) { return 0u; }
void *Task_FindById(int task_id)
{
    for (int index = 0; index < used_task_count; index++)
        if (used_task_ids[index] == task_id)
            return (void *)used_task_tasks[index];
    return NULL;
}
void *Task_FindChild(void *task, uint16_t type) { (void)task; (void)type; return (void *)(uintptr_t)current_manager; }
void *Task_FindLastChild(void *task, uint16_t type) { (void)task; (void)type; return (void *)(uintptr_t)0x00320000u; }
uint16_t TaskType_Find(const char *name) { (void)name; return 99u; }
uint16_t MenuManager_GetType(void) { return 42u; }
void *MenuManager_RequestScreen(void *out, void *manager, void *data)
{
    (void)out;
    request_calls++;
    requested_manager_seen = (int)(uintptr_t)manager;
    requested_screen = (int)script_args_int_value((uint32_t)(uintptr_t)data, 0);
    WR32(fake_manager + 0x20u, (uint32_t)requested_screen);
    WR32(fake_manager + 0x28u, 1u);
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
void ListBox_Clear(void *list_box) { (void)list_box; }
void ListBox_Layout(void *list_box) { (void)list_box; }
uint32_t Script_RegisterFunction(uint32_t name, uint32_t callback, uint32_t data, uint32_t argc)
{ (void)name; (void)callback; (void)data; (void)argc; registered_functions++; return 0; }
void Script_RegisterIntFunction(const char *text, void *data, void *data2, int argc)
{ (void)text; (void)data; (void)data2; (void)argc; registered_int_functions++; }
uint8_t Param_GetChangedEvent(void) { return 3u; }
int Script_GetArgInt(void *args, int index) { return (int)script_args_int_value((uint32_t)(uintptr_t)args, index); }
uint32_t Script_GetArgString(int32_t args, int32_t index, uint32_t buffer, uint32_t size)
{ (void)args; (void)index; snprintf((char *)(g_mem + buffer), size, "set menu_probe 9"); return buffer; }

static uint32_t script_args_int_value(uint32_t script_args, int index)
{
    uint32_t list = RD32(script_args + 8u);
    uint32_t expression = RD32(list + (uint32_t)index * 4u);
    return RD32(expression + 8u);
}

static uintptr_t next_task_address = 0x00330000u;

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context; (void)argument_count; (void)arguments;
    if (address == 0x004013B0u) {   /* Task_NewHead */
        task_new_calls++;
        next_task_address += 0x1000u;
        return (uint32_t)next_task_address;
    }
    if (address == 0x004B0C60u)     /* Mem_Alloc for VarString text */
        return scratch_alloc_permanent(64u, 4u);
    if (address == 0x004B8890u) {   /* Script_RegisterFunction */
        registered_functions++;
        return 0;
    }
    if (address == 0x004B88C0u) {   /* Script_RegisterIntFunction */
        registered_int_functions++;
        return 0;
    }
    if (address == 0x004F1400u)     /* VarString_Bind */
        return 0;
    if (address == 0xF0000001u) {   /* Task_Delete */
        Task_Delete((void *)(uintptr_t)arguments[0]);
        return 0;
    }
    return 0;
}

void Task_New_004F0780(int32_t *out, uint32_t parent, uint32_t args)
{
    (void)out;
    (void)parent;
    (void)args;
}

void *Task_NewHead(void *parent, uint16_t type, void *arg)
{
    (void)parent; (void)type; (void)arg;
    task_new_calls++;
    next_task_address += 0x1000u;
    return (void *)next_task_address;
}

uint16_t MenuWindow_GetType(void) { return 99u; }
char TaskType_IsA(uint16_t task_type, uint16_t ancestor) { return task_type == ancestor; }

void Level_SetTaskId(int task_id, void *task)
{
    if (used_task_count < 64) {
        used_task_ids[used_task_count] = task_id;
        used_task_tasks[used_task_count] = (uintptr_t)task;
        used_task_count++;
    }
}
void VarString_Init(void *var_string) { (void)var_string; }
void VarString_Bind(void *var_string, void *task) { (void)var_string; (void)task; }
void InputBox_Activate(void *input_box) { (void)input_box; }
void Game_SetPaused(char paused) { (void)paused; }
void MenuManager_DisableInput(void *manager) { (void)manager; }
void MenuManager_EnableInput(void *manager) { (void)manager; }
void Task_Delete(void *task)
{
    for (int index = 0; index < used_task_count; index++) {
        if (used_task_tasks[index] != (uintptr_t)task)
            continue;
        for (int shift = index; shift + 1 < used_task_count; shift++) {
            used_task_ids[shift] = used_task_ids[shift + 1];
            used_task_tasks[shift] = used_task_tasks[shift + 1];
        }
        used_task_count--;
        return;
    }
}
void toolkit_status_message_suppress(int suppress) { (void)suppress; }
int toolkit_state_enabled(void) { return 1; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}
void Mem_Free(void *data) { (void)data; }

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

    /* 0. ListBox script binding is safe for a real task and bad widget ids. */
    uint32_t list_task = scratch_alloc_permanent(0xd00u, 4u);
    check(toolkit_menu_bind_script_field(list_task + 0xbf8u, list_task,
                                          "IGI_RM_FillList(0)") == 1,
          "ListBox fill script binds to valid task storage");
    check(RD32(list_task + 0xbf8u) != 0u && RD32(list_task + 0xc48u) == 0u,
          "ListBox binding writes the fill field and leaves empty fields zero");
    check(toolkit_menu_bind_script_field(0xFFFFFFFFu, 0xFFFFFFFFu, "x") == 0,
          "invalid widget id does not fault");
    check(toolkit_menu_bind_script_field(list_task + 0xbf8u, 0x00310000u, "x") == 0,
          "colliding widget id does not overwrite the ListBox field");

    /* 1. The model has the three pages and the rows the owner asked for. */
    toolkit_menu_init();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root != NULL, "root Reversed Mods page exists");
    check(root && root->row_count == 22, "root page has the twenty-two mod rows");
    check(root && strcmp(root->rows[0].label, "Health") == 0 &&
              root->rows[0].kind == TOOLKIT_MENU_ROW_TOGGLE &&
              root->rows[0].identifier == TOOLKIT_MENU_TOGGLE_HEALTH,
          "row 0 is the Health toggle");
    check(root && strcmp(root->rows[1].label, "Ammo") == 0 &&
              root->rows[1].kind == TOOLKIT_MENU_ROW_TOGGLE &&
              root->rows[1].identifier == TOOLKIT_MENU_TOGGLE_AMMO,
          "row 1 is the Ammo toggle");
    check(root && strcmp(root->rows[2].label, "Magz") == 0 &&
              root->rows[2].kind == TOOLKIT_MENU_ROW_TOGGLE &&
              root->rows[2].identifier == TOOLKIT_MENU_TOGGLE_MAGZ,
          "row 2 is the Magz toggle");
    check(root && strcmp(root->rows[3].label, "Anaconda Ammo") == 0 &&
              root->rows[3].kind == TOOLKIT_MENU_ROW_TOGGLE &&
              root->rows[3].identifier == TOOLKIT_MENU_TOGGLE_ANACONDA,
          "row 3 is the Anaconda Ammo toggle");
    check(root && strcmp(root->rows[4].label, "Slow Motion") == 0 &&
              root->rows[4].kind == TOOLKIT_MENU_ROW_STRIP &&
              root->rows[4].identifier == TOOLKIT_MENU_STRIP_SLOW,
          "row 4 is the Slow Motion strip");
    check(root && strcmp(root->rows[5].label, "FPS Limit") == 0 &&
              root->rows[5].kind == TOOLKIT_MENU_ROW_STRIP &&
              root->rows[5].identifier == TOOLKIT_MENU_STRIP_FPS,
          "row 5 is the FPS Limit option bar");
    check(root && strcmp(root->rows[6].label, "Weather") == 0 &&
              root->rows[6].kind == TOOLKIT_MENU_ROW_STRIP &&
              root->rows[6].identifier == TOOLKIT_MENU_STRIP_WEATHER,
          "row 6 is the Weather option bar");
    check(root && strcmp(root->rows[7].label, "Jump") == 0 &&
              root->rows[7].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[7].identifier == TOOLKIT_MENU_INPUT_JUMP,
          "row 7 sets the literal jump value");
    check(root && strcmp(root->rows[8].label, "Speed") == 0 &&
              root->rows[8].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[8].identifier == TOOLKIT_MENU_INPUT_SPEED,
          "row 8 sets the literal speed value");
    check(root && strcmp(root->rows[9].label, "Teleport") == 0 &&
              root->rows[9].kind == TOOLKIT_MENU_ROW_ACTION &&
              root->rows[9].identifier == TOOLKIT_MENU_ACTION_TELEPORT,
          "row 9 teleports to the set coordinate");
    check(root && strcmp(root->rows[10].label, "Teleport X") == 0 &&
              root->rows[10].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[10].identifier == TOOLKIT_MENU_INPUT_TELEPORT_X,
          "row 10 sets the teleport X coordinate");
    check(root && strcmp(root->rows[11].label, "Teleport Y") == 0 &&
              root->rows[11].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[11].identifier == TOOLKIT_MENU_INPUT_TELEPORT_Y,
          "row 11 sets the teleport Y coordinate");
    check(root && strcmp(root->rows[12].label, "Teleport Z") == 0 &&
              root->rows[12].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[12].identifier == TOOLKIT_MENU_INPUT_TELEPORT_Z,
          "row 12 sets the teleport Z coordinate");
    check(root && strcmp(root->rows[13].label, "Weapon") == 0 &&
              root->rows[13].kind == TOOLKIT_MENU_ROW_LIST &&
              root->rows[13].identifier == TOOLKIT_MENU_LIST_WEAPONS,
          "row 13 shows the weapon list");
    check(root && strcmp(root->rows[14].label, "Ammo Amount") == 0 &&
              root->rows[14].kind == TOOLKIT_MENU_ROW_INPUT &&
              root->rows[14].identifier == TOOLKIT_MENU_INPUT_WEAPON_AMMO,
          "row 14 sets the weapon ammo amount");
    check(root && strcmp(root->rows[15].label, "Add Weapon") == 0 &&
              root->rows[15].kind == TOOLKIT_MENU_ROW_ACTION &&
              root->rows[15].identifier == TOOLKIT_MENU_ACTION_WEAPON,
          "row 15 grants the selected weapon");
    check(root && strcmp(root->rows[16].label, "Reset All") == 0 &&
              root->rows[16].kind == TOOLKIT_MENU_ROW_ACTION &&
              root->rows[16].identifier == TOOLKIT_MENU_ACTION_RESET,
          "row 16 resets every mod");
    check(root && strcmp(root->rows[17].label, "Debug Overlay") == 0 &&
              root->rows[17].kind == TOOLKIT_MENU_ROW_TOGGLE &&
              root->rows[17].identifier == TOOLKIT_MENU_TOGGLE_OVERLAY,
          "row 17 toggles the persistent Debug Overlay");
    check(root && strcmp(root->rows[18].label, "Console") == 0 &&
              root->rows[18].identifier == TOOLKIT_MENU_ACTION_OPEN_CONSOLE,
          "row 18 opens the Console page");
    check(root && strcmp(root->rows[19].label, "Experimental") == 0 &&
              root->rows[19].identifier == TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL,
          "row 19 opens the Experimental page");
    check(root && strcmp(root->rows[20].label, "Cheats") == 0 &&
              root->rows[20].kind == TOOLKIT_MENU_ROW_ACTION &&
              root->rows[20].identifier == TOOLKIT_MENU_ACTION_OPEN_CHEATS,
          "row 20 opens the Cheats page");
    check(root && strcmp(root->rows[21].label, "Resume") == 0 &&
              root->rows[21].identifier == TOOLKIT_MENU_ACTION_RESUME,
          "row 21 resumes the game");
    ToolkitMenuScreen *cheats_page = toolkit_menu_find_screen(toolkit_menu_cheats_screen_id());
    check(cheats_page != NULL && strcmp(cheats_page->title, "Cheats") == 0,
          "the Cheats page exists");
    check(cheats_page && cheats_page->row_count == 5 &&
              strcmp(cheats_page->rows[0].label, "Country") == 0 &&
              cheats_page->rows[0].kind == TOOLKIT_MENU_ROW_STRIP &&
              cheats_page->rows[0].identifier == TOOLKIT_MENU_STRIP_COUNTRY &&
              strcmp(cheats_page->rows[1].label, "Hardcore") == 0 &&
              cheats_page->rows[1].identifier == TOOLKIT_MENU_TOGGLE_HARDCORE &&
              strcmp(cheats_page->rows[2].label, "Win Input") == 0 &&
              cheats_page->rows[2].identifier == TOOLKIT_MENU_TOGGLE_WININPUT &&
              strcmp(cheats_page->rows[3].label, "Back") == 0 &&
              strcmp(cheats_page->rows[4].label, "Resume") == 0,
          "the Cheats page lists the built-in switches");
    ToolkitMenuScreen *overlay_page = toolkit_menu_find_screen(toolkit_menu_overlay_screen_id());
    check(overlay_page != NULL, "Debug Overlay page exists");
    check(overlay_page && strcmp(overlay_page->title, "Debug Overlay Settings") == 0,
          "the F9 page is titled Debug Overlay Settings");
    check(toolkit_menu_find_screen(toolkit_menu_console_screen_id()) != NULL,
          "Console page exists");

    int old_root_id = toolkit_menu_root_screen_id();
    int old_overlay_id = toolkit_menu_overlay_screen_id();
    int old_console_id = toolkit_menu_console_screen_id();
    toolkit_menu_set_screen_ids(2002, 2040, 2039);
    ToolkitMenuScreen *renamed_root =
        toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    ToolkitMenuScreen *renamed_console =
        toolkit_menu_find_screen(toolkit_menu_console_screen_id());
    check(renamed_root && renamed_root->row_count == 22,
          "screen id remap keeps the twenty-two rows on the root page");
    check(renamed_console && renamed_console->row_count == 9 &&
              renamed_console->rows[0].kind == TOOLKIT_MENU_ROW_LABEL &&
              renamed_console->rows[7].kind == TOOLKIT_MENU_ROW_LABEL &&
              renamed_console->rows[8].kind == TOOLKIT_MENU_ROW_INPUT,
          "screen id remap keeps the eight console history rows and command input on the console page");
    toolkit_menu_set_screen_ids(old_root_id, old_overlay_id, old_console_id);
    /* A chosen id can equal another page's default id while the ids are being
     * reassigned; the role setters must rename the intended page. */
    int experimental_now = toolkit_menu_experimental_screen_id();
    toolkit_menu_set_screen_ids(experimental_now, 2040, 2039);
    toolkit_menu_set_experimental_screen_id(2038);
    ToolkitMenuScreen *after_root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    ToolkitMenuScreen *after_experimental =
        toolkit_menu_find_screen(toolkit_menu_experimental_screen_id());
    check(after_root && strcmp(after_root->title, "Reversed Mods") == 0,
          "root stays the root page when its id collides with another default id");
    check(after_experimental && strcmp(after_experimental->title, "Experimental") == 0,
          "Experimental stays the Experimental page after the id collision");
    toolkit_menu_set_screen_ids(old_root_id, old_overlay_id, old_console_id);
    toolkit_menu_set_experimental_screen_id(experimental_now);

    /* 2. The row click expressions carry the retail MenuManager calls. */
    char action_script[192];
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_TELEPORT, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(0)") == 0,
          "Teleport calls the runtime action callback");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_WEAPON, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(1)") == 0,
          "Add Weapon calls the runtime action callback");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_SLOW_CYCLE, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(6)") == 0,
          "Slow Motion calls the runtime action callback");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESET, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(7)") == 0,
          "Reset All calls the runtime action callback");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_OPEN_OVERLAY, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(2)") == 0,
          "the overlay row requests the Debug Overlay page");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_OPEN_CONSOLE, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(3)") == 0,
          "the console row requests the Console page");
    check(toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESUME, action_script,
                                     sizeof(action_script)) > 0 &&
              strcmp(action_script, "IGI_RM_Action(4)") == 0,
          "the Close row leaves the retail in-game menu");

    /* 3. Toggle and action dispatch into the existing cheat gates. */
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 1) == 1, "Health Mode toggle accepted");
    check(toolkit_cheat_health_enabled() == 1 && toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_HEALTH) == 1,
          "Health Mode toggle flips the gate the death body reads");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 0);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_AMMO, 1);
    check(toolkit_cheat_ammo_enabled() == 1, "Unlimited Ammo toggle flips the ammo gate");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_AMMO, 0);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_ANACONDA, 1);
    check(toolkit_cheat_anaconda_enabled() == 1 &&
              toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ANACONDA) == 1,
          "Anaconda Ammo toggle flips the gate the ammo-pool mapping reads");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_ANACONDA, 0);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 1);
    check(toolkit_cheat_slow_percent() == 50, "Slow Motion toggle selects half speed");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 0);
    check(toolkit_cheat_slow_percent() == 100, "Slow Motion toggle off restores 100%");

    /* Built-in cheat rows dispatch into the native-backed switches. */
    check(toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_STOCK,
          "country starts at stock");
    check(toolkit_menu_step_country(1) == TOOLKIT_CHEAT_COUNTRY_GERMANY &&
              strcmp(toolkit_cheat_country_name(), "germany") == 0,
          "the Country strip steps to Germany");
    check(toolkit_menu_step_country(1) == TOOLKIT_CHEAT_COUNTRY_USA &&
              strcmp(toolkit_cheat_country_name(), "usa") == 0,
          "the Country strip steps to USA");
    check(toolkit_menu_step_country(1) == TOOLKIT_CHEAT_COUNTRY_STOCK &&
              strcmp(toolkit_cheat_country_name(), "stock") == 0,
          "the Country strip wraps back to Stock");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HARDCORE, 1) == 1 &&
              toolkit_cheat_hardcore_enabled() == 1 &&
              toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_HARDCORE) == 1,
          "Hardcore toggle flips the built-in switch");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HARDCORE, 0) == 1 &&
              toolkit_cheat_hardcore_enabled() == 0,
          "Hardcore toggle off clears the built-in switch");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_WININPUT, 1) == 1 &&
              toolkit_cheat_win_input_enabled() == 1 &&
              toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_WININPUT) == 1,
          "Win Input toggle flips the built-in switch");
    check(toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_WININPUT, 0) == 1 &&
              toolkit_cheat_win_input_enabled() == 0,
          "Win Input toggle off clears the built-in switch");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_COUNTRY_UP) == 1 &&
              toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_GERMANY,
          "the Country strip right button steps through the action id");
    toolkit_menu_step_country(1);
    toolkit_menu_step_country(1);

    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 0);
    check(toolkit_menu_cycle_slow_motion() == 75, "Slow Motion row steps to 75%");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_SLOW_CYCLE) == 1 &&
              toolkit_cheat_slow_percent() == 50,
          "Slow Motion row steps to 50%");
    check(toolkit_menu_cycle_slow_motion() == 25, "Slow Motion row steps to 25%");
    check(toolkit_menu_cycle_slow_motion() == 100, "Slow Motion row wraps back to 100%");

    toolkit_menu_set_teleport_text("12.5 -3.0 7.25");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_TELEPORT) == 1, "Teleport action runs");
    double tx = 0, ty = 0, tz = 0;
    check(toolkit_cheat_teleport_take(&tx, &ty, &tz) == 1, "Teleport armed the body target");
    check(tx == 12.5 && ty == -3.0 && tz == 7.25, "Teleport target carries the world coordinates");
    check(toolkit_menu_set_teleport_text("12.5 -3.0") == 0, "a partial coordinate is rejected");
    check(toolkit_menu_set_teleport_text("12.5 -3.0 7.25 extra") == 0,
          "trailing text after the coordinate is rejected");
    toolkit_menu_set_weapon_grant(7, 30);
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON) == 1, "Weapon action runs");
    check(toolkit_cheat_weapon_pending() == 1, "Weapon action armed the grant");

    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 1);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_AMMO, 1);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_ANACONDA, 1);
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_SLOW, 1);
    toolkit_menu_set_teleport_text("1 2 3");
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_TELEPORT);
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON);
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_RESET) == 1, "Reset All action runs");
    check(toolkit_cheat_health_enabled() == 0 && toolkit_cheat_ammo_enabled() == 0 &&
              toolkit_cheat_anaconda_enabled() == 0 &&
              toolkit_cheat_slow_percent() == 100 && toolkit_cheat_teleport_pending() == 0 &&
              toolkit_cheat_weapon_pending() == 0,
          "Reset All returns every gate to stock");
    check(toolkit_menu_run_action(TOOLKIT_MENU_ACTION_TELEPORT) == 0,
          "Reset All clears the armed teleport target");

    int requested_hook = 0;
    toolkit_menu_set_request_handler((void (*)(int))0);
    (void)requested_hook;

    /* 4. Live bridge: a seeded Game/MenuManager tree opens the page. */
    WR32(0x0057BABCu, fake_game);
    WR32(fake_game + 0x44u, fake_root);
    WR32(fake_root + 8u, 0x00281000u);
    WR32(fake_manager + 0x28u, 9u);   /* manager idle: the page may open */
    toolkit_menu_key(0x42, 1);   /* F8: open the Reversed Mods page */
    toolkit_menu_tick();
    check(task_new_calls >= 4, "the page tasks are created in C with Task_New");
    int input_boxes = 0;
    int input_mirrors_on_top = 0;
    for (const char *scan = log_output;
         (scan = strstr(scan, "toolkit-menu: create InputBox")) != NULL; scan++) {
        unsigned int input_type = 0, input_parent = 0;
        int input_id = -1;
        if (sscanf(scan, "toolkit-menu: create InputBox type %u parent %X id %d",
                   &input_type, &input_parent, &input_id) != 3)
            continue;
        input_boxes++;
        const char *after = scan;
        while ((after = strstr(after + 1, "toolkit-menu: create MenuText")) != NULL) {
            unsigned int text_type = 0, text_parent = 0;
            int text_id = -1;
            if (sscanf(after, "toolkit-menu: create MenuText type %u parent %X id %d",
                       &text_type, &text_parent, &text_id) != 3)
                continue;
            if (text_id < 0 && text_parent == input_parent) {
                input_mirrors_on_top++;
                break;
            }
        }
    }
    check(input_boxes >= 5 && input_mirrors_on_top == input_boxes,
          "every input mirror is created after its InputBox so the typed text draws on top");
    check(RD32(fake_manager + 0x20u) == (uint32_t)toolkit_menu_root_screen_id() &&
              RD32(fake_manager + 0x28u) == 1u,
          "the manager was pointed at the root page open state");
    check(registered_functions + registered_int_functions == 8,
          "eight script callbacks are registered");

    /* 5. The registered script callbacks reach the same dispatch. */
    GuestFn set_toggle = find_thunk("IGI_RM_SetToggle");
    GuestFn get_toggle = find_thunk("IGI_RM_GetToggle");
    GuestFn action_toggle = find_thunk("IGI_RM_Action");
    check(set_toggle && get_toggle && action_toggle, "the menu callbacks registered thunks");
    if (set_toggle && get_toggle && action_toggle) {
        int set_args[2] = { TOOLKIT_MENU_TOGGLE_HEALTH, 1 };
        uint32_t call_args = build_call_args(set_args, 2);
        uint32_t out = invoke_script_fn(set_toggle, call_args);
        check(RD32(out) == 1, "IGI_RM_SetToggle reports success");
        check(toolkit_cheat_health_enabled() == 1, "IGI_RM_SetToggle(0,1) enables Health Mode");
        int get_args[1] = { TOOLKIT_MENU_TOGGLE_HEALTH };
        out = invoke_script_fn(get_toggle, build_call_args(get_args, 1));
        check(RD32(out) == 1, "IGI_RM_GetToggle(0) reads the live gate");
        toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 0);
        toolkit_menu_set_teleport_target(1.0, 2.0, 3.0);
        int action_args[1] = { TOOLKIT_MENU_ACTION_TELEPORT };
        out = invoke_script_fn(action_toggle, build_call_args(action_args, 1));
        check(RD32(out) == 1 && toolkit_cheat_teleport_pending(), "IGI_RM_Action arms the action");
        check(leave_calls == 1, "Teleport action leaves the menu like Resume");
        leave_calls = 0;
    }

    /* 6. Request/leave wrappers carry their screen ids to the manager. */
    check(toolkit_menu_request(toolkit_menu_console_screen_id()) == 1, "request wrapper succeeds");
    check(RD32(fake_manager + 0x20u) == (uint32_t)toolkit_menu_console_screen_id() &&
              RD32(fake_manager + 0x28u) == 1u,
          "request wrapper points the manager at the console page");
    check(toolkit_menu_leave(TOOLKIT_MENU_IN_GAME_SCREEN_ID, 9) == 1, "leave wrapper succeeds");
    check(leave_calls == 1 && left_screen == 900 && left_reason == 9,
          "leave wrapper passes the in-game screen and idle reason to MenuManager_LeaveMenus");

    /* 6b. A level load creates a new MenuManager task: the old manager's
     * screens are freed and the new manager gets freshly chosen free ids. */
    int stale_root_id = toolkit_menu_root_screen_id();
    uint32_t new_manager = 0x00340000u;
    WR32(fake_manager + 0x28u, 9u);
    WR32(new_manager + 0x28u, 9u);
    current_manager = new_manager;
    /* An unrelated task still holds the old root id: the new page must not
     * be requested under an id that maps to someone else's task. */
    Level_SetTaskId(stale_root_id, (void *)(uintptr_t)0x003F0000u);
    toolkit_menu_key(0x42, 1);
    toolkit_menu_tick();
    check(toolkit_menu_root_screen_id() != stale_root_id,
          "a new manager gets freshly chosen screen ids");
    check(RD32(new_manager + 0x20u) == (uint32_t)toolkit_menu_root_screen_id() &&
              RD32(new_manager + 0x28u) == 1u,
          "the new manager is pointed at the freshly built root page");
    check(toolkit_menu_active_screen() == toolkit_menu_root_screen_id(),
          "the live manager holds our freshly built root screen");

    /* 7. Dynamic lists: overlay lines and console scrollback. */
    WR32(0x00567C58u, 77u);
    toolkit_menu_set_frame_rate(60.0);
    collected_count = 0;
    int overlay_rows = toolkit_menu_fill_list(TOOLKIT_MENU_LIST_OVERLAY, collect_line, NULL);
    check(overlay_rows >= 3, "the overlay list offers its lines");
    int found_tasks = 0;
    for (int index = 0; index < collected_count; index++)
        if (strstr(collected_lines[index], "TASKS 77") != NULL)
            found_tasks = 1;
    check(found_tasks, "the overlay list shows the task count the overlay module reads");

    collected_count = 0;
    int weapon_rows = toolkit_menu_fill_list(TOOLKIT_MENU_LIST_WEAPONS, collect_line, NULL);
    check(weapon_rows >= 8 && strstr(collected_lines[0], "Knife") != NULL,
          "the weapon list offers selectable weapons");
    toolkit_menu_set_weapon_grant(5, 42);
    check(toolkit_menu_selected_weapon_id() == 5 && toolkit_menu_selected_weapon_amount() == 42,
          "the weapon selection and ammo amount are retained by the model");
    static const int model_ids[] = { 1, 2, 7, 21 };
    static const char *const model_names[] = { "Knife", "Glock 17", "AK47", "Colt Anaconda" };
    toolkit_menu_set_weapon_list(model_ids, model_names, 4);
    check(toolkit_menu_weapon_count() == 4, "the menu stores the resolved weapon list");
    check(toolkit_menu_find_weapon_id("ak47") == 7,
          "the weapon name resolves case-insensitively to its id");
    check(toolkit_menu_find_weapon_id("colt anaconda") == 21,
          "the full weapon name resolves to its id");
    check(toolkit_menu_find_weapon_id("21") == 21,
          "the numeric weapon id fallback resolves");
    check(toolkit_menu_find_weapon_id("nope") == 0,
          "an unknown weapon name is rejected");

    toolkit_console_reset();
    check(toolkit_console_submit_line("set menu_probe 9") == 0, "console command line runs");
    collected_count = 0;
    int console_rows = toolkit_menu_fill_list(TOOLKIT_MENU_LIST_CONSOLE, collect_line, NULL);
    check(console_rows == 3, "the console list shows the echoed command, output, and status");
    check(strstr(collected_lines[0], "> set menu_probe 9") != NULL,
          "the first console row echoes the command");
    check(strcmp(collected_lines[2], "OK") == 0,
          "the console list shows the immediate status row");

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

    /* 9. The console input mirror follows typed text while the focused
     * InputBox has paused the manager (state 3 is MenuManager_Pause). */
    ToolkitMenuScreen *console_screen =
        toolkit_menu_find_screen(toolkit_menu_console_screen_id());
    int console_widget = -1;
    if (console_screen)
        for (int index = 0; index < console_screen->row_count; index++)
            if (console_screen->rows[index].kind == TOOLKIT_MENU_ROW_INPUT &&
                console_screen->rows[index].identifier == TOOLKIT_MENU_INPUT_CONSOLE)
                console_widget = console_screen->rows[index].widget_id;
    uint32_t console_input_task =
        console_widget >= 0 ? (uint32_t)(uintptr_t)Task_FindById(console_widget) : 0u;
    check(console_input_task != 0u, "the console InputBox task was built and registered");
    WR32(current_manager + 0x20u, (uint32_t)toolkit_menu_console_screen_id());
    WR32(current_manager + 0x28u, 3u);   /* MenuManager_Pause while the InputBox has focus */
    toolkit_menu_tick();                 /* focuses the input and records the page active */
    if (console_input_task) {
        memset(g_mem + console_input_task + 0x54u, 0, 16u);
        memcpy(g_mem + console_input_task + 0x54u, "set prompt 7", 12u);
        g_mem[console_input_task + 0x195u] = 1u;
        toolkit_menu_tick();
        int found_mirror = 0;
        for (uint32_t address = 0x00400000u; address + 13u < g_guest_mem_size; address++)
            if (memcmp(g_mem + address, "set prompt 7|", 13u) == 0) {
                found_mirror = 1;
                break;
            }
        check(found_mirror,
              "the console input mirror shows typed text and caret while the page is paused");
    }

    status_calls = 0;
    last_status[0] = '\0';
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 1);
    check(status_calls == 0 && strstr(log_output, "Health: ON") != NULL,
          "a menu toggle logs feedback instead of publishing a status box");
    toolkit_menu_set_toggle(TOOLKIT_MENU_TOGGLE_HEALTH, 0);
    status_calls = 0;
    last_status[0] = '\0';
    toolkit_menu_run_action(TOOLKIT_MENU_ACTION_SLOW_CYCLE);
    check(status_calls == 0 && strstr(log_output, "Slow Motion:") != NULL,
          "a menu action logs feedback instead of publishing a status box");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit menu checks passed\n");
    return 0;
}
"""


def test_console_enter_clears_input_text() -> None:
    source = (ROOT / "runtime" / "src" / "toolkit_menu_game.c").read_text()
    submit = source[source.index("static void toolkit_menu_submit_console_input"):]
    submit = submit[:submit.index("\n}\n")]
    assert "toolkit_menu_clear_console_input" in submit
    focus = source[source.index("static void toolkit_menu_focus_console_input"):]
    focus = focus[:focus.index("\n}\n")]
    assert "toolkit_menu_focus_input_task" in focus
    clear = source[source.index("static void toolkit_menu_clear_console_input"):]
    clear = clear[:clear.index("\n}\n")]
    assert 'Guest_TaskNameWrite(task, "")' in clear


def test_focus_value_input_keeps_existing_text() -> None:
    source = (ROOT / "runtime" / "src" / "toolkit_menu_game.c").read_text()
    focus = source[source.index("static void toolkit_menu_focus_input("):]
    focus = focus[:focus.index("\n}\n")]
    assert "toolkit_menu_input_clear" not in focus
    assert "Guest_TaskNameClear" not in focus
    assert "toolkit_menu_focus_input_task" in focus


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
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary), str(game_dir)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit menu checks passed" in proc.stdout
