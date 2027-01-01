"""Reversed Mods - Code below here updated to add mods to original game command console tests.

The console is gated by [toolkit] enabled + console and driven by a command
file.  These tests compile the console module with the host compiler and drive
it headless against a seeded guest memory image and a fake native dispatch:
memory read/write, call resolution and argument checks, variables, the
spawn/teleport stubs and file execution are all asserted without a game.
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
#include "toolkit_cheats.h"
#include "toolkit_console.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

int Human_GetState(void *human)
{
    (void)human;
    return 0;
}

uint8_t Human_IsDead(int32_t human)
{
    (void)human;
    return 0;
}

void *Game_Get(void)
{
    return NULL;
}

static char console_output[16384];
static size_t console_output_used;

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat;
    (void)sev;
    va_list arguments;
    va_start(arguments, fmt);
    int written = vsnprintf(console_output + console_output_used,
                            sizeof(console_output) - console_output_used, fmt, arguments);
    va_end(arguments);
    if (written > 0) {
        size_t room = sizeof(console_output) - console_output_used;
        console_output_used += (size_t)written < room ? (size_t)written : room - 1u;
        if (console_output_used + 1u < sizeof(console_output))
            console_output[console_output_used++] = '\n';
    }
}

const SrcFuncMeta g_src_active_meta[] = {
    { 0x00401A60u, "qtask", "Task_GetCount", 0xFFFFFFFFu, 0u, 0u },
    { 0x004109A0u, "human", "HumanPlayer_Update", 0u, 1u, 1u },
};
const uint32_t g_src_active_meta_count = 2u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    for (uint32_t index = 0; index < g_src_active_meta_count; index++)
        if (g_src_active_meta[index].addr == address)
            return &g_src_active_meta[index];
    return NULL;
}

static Ctx fake_context;
static uint32_t last_call_address;
static int last_call_argument_count;
static uint32_t last_call_arguments[TOOLKIT_CONSOLE_MAX_ARGS];

static int status_calls;
static char last_status[256];

void toolkit_status_message(const char *text)
{
    status_calls++;
    snprintf(last_status, sizeof(last_status), "%s", text ? text : "");
}

static int menu_fps_limit;
static int menu_overlay_active;
static int menu_overlay_mode = -1;

void toolkit_menu_set_fps_limit(int fps)
{
    menu_fps_limit = fps;
}

int toolkit_menu_overlay_active(void)
{
    return menu_overlay_active;
}

void toolkit_menu_overlay_toggle(void)
{
    menu_overlay_active = !menu_overlay_active;
}

void toolkit_menu_set_overlay_mode(int mode)
{
    menu_overlay_mode = mode ? 1 : 0;
}

static uint32_t console_scratch_next = 0x00400000u;

uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    static uint32_t scratch = 0x00480000u;
    uint32_t address = (scratch + align - 1u) & ~(align - 1u);
    scratch = address + size;
    if (scratch >= g_guest_mem_size)
        return 0;
    memset(g_mem + address, 0, size);
    return address;
}

uint32_t scratch_strdup_permanent(const char *text)
{
    uint32_t length = (uint32_t)strlen(text) + 1u;
    uint32_t address = console_scratch_next;
    console_scratch_next += (length + 15u) & ~15u;
    if (console_scratch_next >= g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, text, length);
    return address;
}

uint32_t src_symbol_address(const char *name)
{
    if (name && strcmp(name, "Warning_Show") == 0)
        return 0x004AF810u;
    if (name && strcmp(name, "Error_Show") == 0)
        return 0x004AF7B0u;
    if (name && strcmp(name, "Mission_Find") == 0)
        return 0x00485170u;
    if (name && strcmp(name, "Game_ParseLevelArg") == 0)
        return 0x00415B10u;
    if (name && strcmp(name, "Flow_SetRequest") == 0)
        return 0x004028A0u;
    if (name && strcmp(name, "Game_Get") == 0)
        return 0x00416D40u;
    if (name && strcmp(name, "Task_Delete") == 0)
        return 0x004015F0u;
    if (name && strcmp(name, "Flow_Get") == 0)
        return 0x00402880u;
    if (name && strcmp(name, "Level_Get") == 0)
        return 0x004F17C0u;
    if (name && strcmp(name, "Game_GetPlayer") == 0)
        return 0x00416A70u;
    return 0;
}

static uint32_t harness_tick_ms;
uint32_t win32_tick_count(void)
{
    harness_tick_ms += 50u;
    return harness_tick_ms;
}

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

#define HARNESS_FLOW_ADDRESS 0x00500000u

uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context;
    last_call_address = function_address;
    last_call_argument_count = argument_count;
    for (int index = 0; index < argument_count && index < TOOLKIT_CONSOLE_MAX_ARGS; index++)
        last_call_arguments[index] = arguments[index];
    if (function_address == 0x00485170u)   /* Mission_Find */
        return argument_count == 1 && arguments[0] >= 1u && arguments[0] <= 14u ? 0x00100000u
                                                                                 : 0u;
    if (function_address == 0x00415B10u) { /* Game_ParseLevelArg */
        int mission = atoi((const char *)(g_mem + arguments[0]));
        *(int32_t *)(g_mem + 0x00539560u) = mission;
        return (uint32_t)mission;
    }
    if (function_address == 0x004028A0u) { /* Flow_SetRequest */
        *(uint32_t *)(g_mem + HARNESS_FLOW_ADDRESS + 0x2cu) = arguments[0];
        return 0u;
    }
    if (function_address == 0x00402880u)   /* Flow_Get */
        return HARNESS_FLOW_ADDRESS;
    if (function_address == 0x00416D40u)   /* Game_Get: no level in the harness */
        return 0u;
    return 0x1234u;
}

static unsigned fake_loading_serial;

unsigned rt_loading_screen_serial(void)
{
    return fake_loading_serial;
}

void AmmoList_Add(void *ammo_list, int weapon_id, int amount)
{
    (void)ammo_list;
    (void)weapon_id;
    (void)amount;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static void check_has(const char *needle, const char *what)
{
    if (!strstr(console_output, needle)) {
        printf("FAIL: %s (missing '%s')\n--- output ---\n%s\n", what, needle, console_output);
        failures++;
    }
}

static void reset_output(void)
{
    console_output_used = 0;
    console_output[0] = '\0';
}

int main(int argc, char **argv)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;

    /* 1. Defaults: the console is off and nothing runs. */
    check(!toolkit_console_enabled(), "console off by default");
    g_rt_config.toolkit_enabled = 1;
    check(!toolkit_console_enabled(), "console still off without [toolkit] console");
    g_rt_config.toolkit_console = 1;
    check(toolkit_console_enabled(), "console enabled with both switches");
    g_rt_config.toolkit_console_key[0] = '\0';
    check(toolkit_console_key_dik() == 0x44, "default console key is F10");
    snprintf(g_rt_config.toolkit_console_key, sizeof(g_rt_config.toolkit_console_key), "F11");
    check(toolkit_console_key_dik() == 0x57, "configured console key replaces F10");
    snprintf(g_rt_config.toolkit_console_key, sizeof(g_rt_config.toolkit_console_key), "F12");
    check(toolkit_console_key_dik() == 0x58, "F12 maps to its DirectInput code");
    snprintf(g_rt_config.toolkit_console_key, sizeof(g_rt_config.toolkit_console_key), "G");
    check(toolkit_console_key_dik() == 0, "non function keys have no DirectInput mapping");

    /* 2. Variables: set/get, decimal and hex values, unknown name fails. */
    toolkit_console_reset();
    reset_output();
    check(toolkit_console_execute("set speed 0x20") == 0, "set accepts a hex value");
    check_has("set speed = 32", "set is echoed");
    check(toolkit_console_execute("get speed") == 0, "get of a set variable succeeds");
    check_has("speed = 32", "get echoes the value");
    check(toolkit_console_execute("get missing") == -1, "get of an unknown variable fails");
    check_has("no variable named 'missing'", "unknown variable is reported");
    check(toolkit_console_execute("set speed 1 2") == -1, "set rejects extra tokens");

    /* 3. Raw-memory debug commands are not part of the mod toolkit. */
    reset_output();
    check(toolkit_console_execute("mem.write 200000 0x11223344") == -1, "mem.write is not available");
    check_has("unknown command 'mem.write'", "mem.write is reported unknown");
    check(toolkit_console_execute("mem.read 200000 4") == -1, "mem.read is not available");

    /* 4. call: name and address resolution, registered natives only. */
    reset_output();
    check(toolkit_console_execute("call Task_GetCount") == 0, "call by name");
    check(last_call_address == 0x00401A60u && last_call_argument_count == 0, "name resolved to the address");
    check_has("call Task_GetCount @ 00401A60 (0 args) = 00001234", "call result is echoed");
    check(toolkit_console_execute("call 0x4109A0 0x200000") == 0, "call by address with one argument");
    check(last_call_address == 0x004109A0u && last_call_argument_count == 1 &&
              last_call_arguments[0] == 0x200000u,
          "address and argument reached the dispatch");
    reset_output();
    check(toolkit_console_execute("call HumanPlayer_Update 0") == -1,
          "a null guest pointer argument is refused instead of crashing the native");
    check_has("argument 1 ('0') is not a guest pointer", "the bad pointer is reported");
    check(toolkit_console_execute("call HumanPlayer_Update 0x7FFFFFFF") == -1,
          "a pointer argument outside guest memory is refused");
    check(toolkit_console_execute("call HumanPlayer_Update 0x100000") == 0,
          "a pointer argument inside guest memory is accepted");
    check(toolkit_console_execute("call 0x4109A0 1 2") == -1, "more arguments than the signature fails");
    check_has("takes 1 argument(s), 2 given", "argument count mismatch is reported");
    check(toolkit_console_execute("call NotANative") == -1, "unregistered name fails");
    check_has("is not a registered native", "unregistered native is reported");
    check(toolkit_console_execute("call 0x0040D000") == -1, "unregistered address fails");

    /* 4b. warn/error drive the game's own Warning_Show/Error_Show by symbol. */
    reset_output();
    check(toolkit_console_execute("warn disk full") == 0, "warn command succeeds");
    check(last_call_address == 0x004AF810u && last_call_argument_count == 2,
          "warn calls Warning_Show with the format and the message");
    check(strcmp((const char *)(g_mem + last_call_arguments[0]), "%s") == 0 &&
              strcmp((const char *)(g_mem + last_call_arguments[1]), "disk full") == 0,
          "warn passes a %s format and the message text as guest strings");
    check(toolkit_console_execute("error out of memory") == 0, "error command succeeds");
    check(last_call_address == 0x004AF7B0u && last_call_argument_count == 2,
          "error calls Error_Show with the format and the message");
    check(strcmp((const char *)(g_mem + last_call_arguments[1]), "out of memory") == 0,
          "error passes the message text");
    check(toolkit_console_execute("warn") == 0, "warn without a message uses the test message");
    check(strcmp((const char *)(g_mem + last_call_arguments[1]),
                 "test warning for the message box") == 0,
          "warn without a message passes the default text");

    /* 5. spawn is still a stub; teleport is a real cheat command. */
    reset_output();
    check(toolkit_console_execute("spawn 1 2 3") == -1, "spawn is a failing stub");
    check_has("spawn is a stub", "spawn stub says so");
    check(toolkit_console_execute("teleport 1 2 3") == 0, "teleport is handled by the cheats module");
    check_has("teleport to 1.00 2.00 3.00 armed", "teleport arms the request");
    reset_output();
    check(toolkit_console_execute("health on") == 0, "health on succeeds");
    check_has("health on", "health on logs the Health Mode effect");
    check(toolkit_console_execute("ammo on") == 0, "ammo on succeeds");
    check_has("ammo on", "ammo on logs the Unlimited Ammo effect");
    check(toolkit_console_execute("anaconda on") == 0, "anaconda on succeeds");
    check_has("anaconda on", "anaconda on logs the Anaconda Ammo effect");
    check(toolkit_console_execute("alarm off") == 0, "alarm off succeeds");
    check_has("alarm off", "alarm off logs the Alarm effect");
    check(toolkit_cheat_alarm_enabled() == 0, "alarm off clears the alarm gate");
    reset_output();
    check(toolkit_console_execute("alarm") == 0, "bare alarm reports the state");
    check_has("alarm off", "bare alarm reports off");
    check(toolkit_console_execute("alarm on") == 0, "alarm on succeeds");
    check(toolkit_cheat_alarm_enabled() == 1, "alarm on restores the alarm gate");
    reset_output();
    check(toolkit_console_execute("alarm") == 0, "bare alarm reports the on state");
    check_has("alarm on", "bare alarm reports on");
    check(toolkit_console_execute("camera off") == 0, "camera off succeeds");
    check_has("camera off", "camera off logs the Camera effect");
    check(toolkit_cheat_scamera_enabled() == 0, "camera off clears the camera gate");
    reset_output();
    check(toolkit_console_execute("camera") == 0, "bare camera reports the state");
    check_has("camera off", "bare camera reports off");
    check(toolkit_console_execute("camera on") == 0, "camera on succeeds");
    check(toolkit_cheat_scamera_enabled() == 1, "camera on restores the camera gate");
    reset_output();
    check(toolkit_console_execute("camera") == 0, "bare camera reports the on state");
    check_has("camera on", "bare camera reports on");
    check(toolkit_console_execute("slow 50") == 0, "slow sets a percentage");
    check_has("slow 50%", "slow logs the Slow Motion effect");
    reset_output();
    check(toolkit_console_execute("status") == 0, "cheat prints the mod state");
    check_has("status health=1 ammo=1 magz=0 anaconda=1 slow=50% teleport=1 weapon=0",
              "cheat state reports the enabled mods");
    check(toolkit_console_execute("anaconda off") == 0, "anaconda off succeeds");
    check_has("anaconda off", "anaconda off logs the Anaconda Ammo effect");
    check(toolkit_console_execute("reset") == 0, "reset succeeds");
    check_has("all mods reset to stock", "reset logs the reset");
    reset_output();
    check(toolkit_console_execute("status") == 0, "cheat prints the reset state");
    check_has("status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0",
              "cheat state reports every mod back at stock");
    /* 5c. weapon and add weapon use the same armed grant path. */
    reset_output();
    int granted_weapon = 0, granted_amount = 0;
    check(toolkit_console_execute("weapon 3 999") == 0, "weapon 3 999 succeeds");
    check_has("weapon 3 (+999) armed", "weapon command logs the resolved id and amount");
    check(toolkit_cheat_weapon_take(&granted_weapon, &granted_amount) == 1 &&
              granted_weapon == 3 && granted_amount == 999,
          "weapon 3 999 arms the grant the menu path applies");
    check(toolkit_console_execute("add weapon 3 999") == 0, "add weapon 3 999 succeeds");
    check_has("weapon 3 (+999) armed", "add weapon logs the same armed result");
    check(toolkit_cheat_weapon_take(&granted_weapon, &granted_amount) == 1 &&
              granted_weapon == 3 && granted_amount == 999,
          "add weapon uses the same grant path");
    check(toolkit_console_execute("add weapon 12") == 0, "add weapon without an amount succeeds");
    check(toolkit_cheat_weapon_take(&granted_weapon, &granted_amount) == 1 &&
              granted_weapon == 12 && granted_amount == 100,
          "add weapon without an amount uses the default ammo amount");
    check(toolkit_console_execute("weapon 12 99") == 0, "weapon id and amount still succeed");
    check(toolkit_cheat_weapon_take(&granted_weapon, &granted_amount) == 1 &&
              granted_weapon == 12 && granted_amount == 99,
          "weapon keeps its own amount handling");
    check(toolkit_console_execute("add weapon") == -1, "add weapon needs a weapon name");
    check(toolkit_console_execute("add ammo") == -1, "add only supports weapon");
    check(toolkit_console_execute("add weapon 3 0") == -1, "add weapon rejects a zero amount");
    check(toolkit_console_execute("weapon nope") == -1, "weapon rejects an unknown name");
    check(toolkit_cheat_weapon_pending() == 0,
          "rejected weapon commands do not arm a grant");
    reset_output();
    menu_fps_limit = 0;
    check(toolkit_console_execute("fps 60") == 0, "fps 60 succeeds");
    check(menu_fps_limit == 60, "fps 60 drives the menu FPS limit");
    check_has("fps 60", "fps logs the selected limit");
    check(toolkit_console_execute("fps 45") == -1, "fps rejects unsupported limits");
    check_has("fps needs 30, 60, 120 or 240", "fps explains its choices");
    check(toolkit_console_execute("fps") == -1, "fps needs a value");
    menu_overlay_active = 0;
    check(toolkit_console_execute("debug on") == 0, "debug on succeeds");
    check(menu_overlay_active == 1, "debug on turns the overlay on");
    check_has("debug on", "debug on logs the overlay state");
    check(toolkit_console_execute("debug on") == 0 && menu_overlay_active == 1,
          "debug on is idempotent");
    check(toolkit_console_execute("debug off") == 0 && menu_overlay_active == 0,
          "debug off turns the overlay off");
    check_has("debug off", "debug off logs the overlay state");
    check(toolkit_console_execute("debug") == -1, "debug needs on or off");
    check(toolkit_console_execute("overlay status") == 0 && menu_overlay_mode == 1,
          "overlay status selects the status style");
    check_has("overlay status", "overlay status logs the style");
    check(toolkit_console_execute("overlay dialogue") == 0 && menu_overlay_mode == 0,
          "overlay dialogue selects the dialogue style");
    check(toolkit_console_execute("overlay") == -1, "overlay needs a style");
    check(toolkit_console_execute("overlay green") == -1, "overlay rejects unknown styles");
    check(toolkit_console_execute("frobnicate") == -1, "unknown command fails");
    check_has("unknown command 'frobnicate'", "unknown command is reported");
    check(toolkit_console_execute("   # comment") == 0, "comment line is ignored");
    check(toolkit_console_execute("") == 0, "empty line is ignored");

    /* 5d. level console commands run through the game's own flow. */
    toolkit_console_reset();
    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_console = 1;
    *(int32_t *)(g_mem + 0x00539560u) = 4;
    reset_output();
    check(toolkit_console_execute("level start 3") == 0, "level start 3 succeeds");
    check_has("level start 3 requested (mission 4 -> 3)", "level start logs the mission change");
    check(last_call_address == 0x004028A0u && last_call_arguments[0] == 4u,
          "level start requests the flow new-game path");
    check(toolkit_console_execute("level 5") == 0, "level X alias succeeds");
    check(last_call_address == 0x004028A0u && last_call_arguments[0] == 4u,
          "level X alias requests the flow new-game path");
    check(toolkit_console_execute("level start 99") == -1, "unknown mission is refused");
    check_has("level 99 does not exist", "unknown mission is reported");
    check(toolkit_console_execute("level") == -1, "level without arguments fails");
    check_has("level needs", "level usage is reported");
    check(toolkit_console_execute("restart") == 0, "restart succeeds");
    check(last_call_address == 0x004028A0u && last_call_arguments[0] == 5u,
          "restart requests the flow restart path");
    check_has("restart requested (mission 5)", "restart logs the mission");
    check(toolkit_console_execute("level restart") == 0, "level restart alias succeeds");
    check(last_call_address == 0x004028A0u && last_call_arguments[0] == 5u,
          "level restart requests the flow restart path");
    check(toolkit_console_execute("exit") == 0, "exit succeeds");
    check(last_call_address == 0x004028A0u && last_call_arguments[0] == 6u,
          "exit requests the flow level-exit path");
    check(toolkit_console_execute("level exit") == 0, "level exit alias succeeds");
    reset_output();
    check(toolkit_console_execute("level start 3") == 0, "level start arms the load report");
    toolkit_console_level_tick();
    check(!strstr(console_output, "level loaded"), "an unfinished load holds the report");
    fake_loading_serial++;
    toolkit_console_level_tick();
    check_has("level loaded (mission 3, target 3)", "the tick reports the loaded mission");
    reset_output();
    check(toolkit_console_execute("exit") == 0, "exit arms the exit report");
    toolkit_console_level_tick();
    check(!strstr(console_output, "level exit complete"),
          "pending flow request holds the exit report");
    *(uint32_t *)(g_mem + HARNESS_FLOW_ADDRESS + 0x2cu) = 0u;
    toolkit_console_level_tick();
    check_has("level exit complete", "the tick reports the completed exit");

    /* 6. help lists the commands. */
    reset_output();
    check(toolkit_console_execute("help") == 0, "help succeeds");
    check_has("set <name> <value>", "help mentions set");
    check_has("call <native> [arg ...]", "help mentions call");
    check_has("anaconda on|off", "help mentions anaconda");
    check_has("fps 30|60|120|240", "help mentions fps");
    check_has("debug on|off", "help mentions debug");
    check_has("level start <n>", "help mentions level start");
    check_has("restart", "help mentions restart");
    check_has("overlay status|dialogue", "help mentions the overlay style command");

    /* 7. File execution: comments, blanks, a good command and a failing one. */
    toolkit_console_reset();
    if (argc > 1) {
        reset_output();
        int failed = toolkit_console_run_file(argv[1]);
        check(failed == 1, "file reports the one failing command");
        check_has("set counter = 5", "file ran the set command");
        check_has("counter = 5", "file ran the get command");
        check_has("is a stub", "file reported the stub");
        check(toolkit_console_run_file("/nonexistent/toolkit.txt") == -1,
              "missing file returns -1");
    }

    /* 8. Interactive prompt: ~ opens it, typing edits, Enter runs, history. */
    toolkit_console_reset();
    reset_output();
    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_console = 1;
    char lines[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS];
    check(!toolkit_console_prompt_open(), "prompt starts closed");
    check(toolkit_console_prompt_lines(lines) == 0, "closed prompt draws nothing");
    check(toolkit_console_prompt_key(0x1E, 1) == 0, "game keys pass while the prompt is closed");
    check(toolkit_console_prompt_key(0x29, 1) == 1, "backquote is consumed");
    check(toolkit_console_prompt_open(), "backquote opens the prompt");
    check_has("prompt open", "opening the prompt is logged");
    check(toolkit_console_prompt_key(0x1E, 1) == 1, "game keys are swallowed while open");
    toolkit_console_prompt_type("\x60");
    toolkit_console_prompt_type("~");
    check(toolkit_console_prompt_lines(lines) == 1 && strcmp(lines[0], "> _") == 0,
          "the prompt toggle key text input is not typed into the line");
    toolkit_console_prompt_type("set prompt 7");
    toolkit_console_prompt_type("\x01\x7f");   /* control characters are dropped */
    check(toolkit_console_prompt_lines(lines) == 1 && strcmp(lines[0], "> set prompt 7_") == 0,
          "the input line shows what was typed");
    check(toolkit_console_prompt_key(0x0E, 1) == 1, "backspace is consumed");
    toolkit_console_prompt_type("0");
    toolkit_console_prompt_lines(lines);
    check(strcmp(lines[0], "> set prompt 0_") == 0, "backspace edits the input line");
    reset_output();
    check(toolkit_console_prompt_key(0x1C, 1) == 1, "enter is consumed");
    check_has("set prompt = 0", "enter ran the typed command");
    check(toolkit_console_prompt_lines(lines) == 4, "scrollback holds the command and its output");
    check(strcmp(lines[0], "> set prompt 0") == 0, "the command is echoed into the scrollback");
    check(strcmp(lines[1], "set prompt = 0") == 0, "the command output is echoed into the scrollback");
    check(strcmp(lines[2], "OK") == 0, "the command status is added immediately");
    check(strcmp(lines[3], "> _") == 0, "the input line is cleared after enter");
    toolkit_console_prompt_type("get prompt");
    toolkit_console_prompt_key(0x1C, 1);
    check_has("prompt = 0", "the second typed command ran");
    char command_history[TOOLKIT_CONSOLE_HISTORY][TOOLKIT_CONSOLE_CHARS];
    check(toolkit_console_history_lines(command_history, TOOLKIT_CONSOLE_HISTORY) == 2,
          "one history frame per submitted command");
    check(strncmp(command_history[0], "> set prompt 0 OK", 17) == 0,
          "history frame carries the command and OK status");
    check(strncmp(command_history[1], "> get prompt OK", 15) == 0 &&
              strstr(command_history[1], "prompt = 0") != NULL,
          "history frame carries the command output");
    int history_walk_index = -1;
    char walked[TOOLKIT_CONSOLE_INPUT_CHARS];
    check(toolkit_console_history_walk(&history_walk_index, -1, walked, sizeof(walked)) == 1 &&
              strcmp(walked, "get prompt") == 0,
          "the history ring walks newest-first");
    check(toolkit_console_history_walk(&history_walk_index, -1, walked, sizeof(walked)) == 1 &&
              strcmp(walked, "set prompt 0") == 0,
          "the second walk recalls the older command");
    check(toolkit_console_history_walk(&history_walk_index, 1, walked, sizeof(walked)) == 1 &&
              strcmp(walked, "get prompt") == 0,
          "forward walk returns to the newer command");
    check(toolkit_console_history_walk(&history_walk_index, 1, walked, sizeof(walked)) == 1 &&
              walked[0] == '\0' && history_walk_index == -1,
          "walking past the newest clears the line and resets the cursor");
    check(toolkit_console_prompt_key(0xC8, 1) == 1, "up is consumed");
    toolkit_console_prompt_lines(lines);
    check(strcmp(lines[6], "> get prompt_") == 0, "up recalls the last command");
    toolkit_console_prompt_key(0xC8, 1);
    toolkit_console_prompt_lines(lines);
    check(strcmp(lines[6], "> set prompt 0_") == 0, "up again recalls the older command");
    toolkit_console_prompt_key(0xD0, 1);
    toolkit_console_prompt_lines(lines);
    check(strcmp(lines[6], "> get prompt_") == 0, "down walks the history back");
    toolkit_console_prompt_key(0xD0, 1);
    toolkit_console_prompt_lines(lines);
    check(strcmp(lines[6], "> _") == 0, "down past the newest command clears the input line");
    check(toolkit_console_prompt_key(0x01, 1) == 1, "escape is consumed");
    check(!toolkit_console_prompt_open(), "escape closes the prompt");
    check(toolkit_console_prompt_key(0x1E, 1) == 0, "game keys pass again once closed");
    check(toolkit_console_prompt_key(0x29, 1) == 1 && toolkit_console_prompt_open(),
          "backquote opens the prompt again");
    toolkit_console_prompt_key(0x29, 1);
    check(!toolkit_console_prompt_open(), "backquote closes the prompt again");
    status_calls = 0;
    last_status[0] = '\0';
    check(toolkit_console_submit_line("set feedback 1") == 0,
          "submit_line runs the console command");
    char history[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS];
    int history_rows = toolkit_console_scrollback_lines(history, TOOLKIT_CONSOLE_LINES);
    check(status_calls == 0 && history_rows >= 3 &&
              strcmp(history[history_rows - 3], "> set feedback 1") == 0 &&
              strcmp(history[history_rows - 1], "OK") == 0,
          "submit_line appends its command and status to scrollback without a status box");
    g_rt_config.toolkit_enabled = 0;
    check(toolkit_console_prompt_key(0x29, 1) == 0, "a disabled toolkit leaves the key to the game");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit console checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_console_commands_and_file(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_console_harness.c"
    source.write_text(HARNESS_SOURCE)
    script = tmp_path / "commands.txt"
    script.write_text(
        "# reversed-mods console script\n"
        "\n"
        "set counter 5\n"
        "get counter\n"
        "spawn 1 2 3\n"
    )
    binary = tmp_path / "toolkit_console_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary), str(script)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit console checks passed" in proc.stdout


@pytest.mark.retail
def test_toolkit_console_runs_command_file_headless(tmp_path: Path) -> None:
    """A headless igi1 run executes the configured command file at startup."""
    import os
    from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    script = tmp_path / "commands.txt"
    script.write_text(
        "set counter 7\n"
        "spawn 1 2 3\n"
    )
    config = tmp_path / "toolkit.ini"
    config.write_text(
        "[execution]\nmode = hybrid\n"
        "[toolkit]\nenabled = true\nconsole = true\n"
        f"console_file = {script}\n"
    )
    env = dict(os.environ)
    for key in list(env):
        if key.startswith(("IGI_LOG_", "IGI_TOOLKIT", "IGI_CONFIG")) or key in ("IGI_EXEC_MODE", "IGI_NATIVE"):
            env.pop(key, None)
    env.update({
        "IGI_EXE": str(exe),
        "IGI_DIR": str(tmp_path),
        "IGI_PATH": str(tmp_path),
        "IGI_HEADLESS": "1",
        "IGI_DIFFTEST": "list",
    })
    proc = subprocess.run([str(igi1), f"--config={config}"], cwd=tmp_path, env=env,
                          capture_output=True, text=True, timeout=20)
    assert proc.returncode == 0, proc.stderr
    assert "toolkit-console: set counter = 7" in proc.stderr
    assert "spawn is a stub" in proc.stderr
    assert "command(s), 1 failed" in proc.stderr
