"""Reversed Mods - weather controller tests.

The runtime owns the weather mode; the rain effect object is the level's
RainEffect task, created through the recovered Task_NewHead native and driven
by the recovered RainEffect_Changed / RainEffect_Run handlers.  This harness
replaces the guest dispatch with a recorder and asserts the exact sequence:
task creation, the RainEffect parameter fields, the changed-event broadcast,
the Rain_Enable call and the falling flag the tick drives on and off.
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

void *Game_Get(void)
{
    return NULL;
}

void toolkit_status_message(const char *text)
{
    (void)text;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat;
    (void)sev;
    (void)fmt;
}

const SrcFuncMeta g_src_active_meta[] = { { 0, "", "", 0, 0, 0 } };
const uint32_t g_src_active_meta_count = 0u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    (void)address;
    return NULL;
}

static Ctx fake_context;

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
    static uint32_t scratch = 0x00400000u;
    uint32_t length = (uint32_t)strlen(text) + 1u;
    uint32_t address = scratch;
    scratch += (length + 15u) & ~15u;
    if (scratch >= g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, text, length);
    return address;
}

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

enum {
    SYMBOL_TASK_TYPE_FIND = 1,
    SYMBOL_LEVEL_GET = 2,
    SYMBOL_TASK_NEW_HEAD = 3,
    SYMBOL_PARAM_CHANGED = 4,
    SYMBOL_TASK_BROADCAST = 5,
    SYMBOL_RAIN_ENABLE = 6,
    SYMBOL_RAIN_SET_FALLING = 7,
    SYMBOL_TASK_FIND_CHILD = 8,
    SYMBOL_TASK_FIND_NEXT = 9,
    SYMBOL_TASK_FIND_BY_ID = 10
};

uint32_t src_symbol_address(const char *function_name)
{
    if (strcmp(function_name, "TaskType_Find") == 0)
        return SYMBOL_TASK_TYPE_FIND;
    if (strcmp(function_name, "Level_Get") == 0)
        return SYMBOL_LEVEL_GET;
    if (strcmp(function_name, "Task_NewHead") == 0)
        return SYMBOL_TASK_NEW_HEAD;
    if (strcmp(function_name, "Param_GetChangedEvent") == 0)
        return SYMBOL_PARAM_CHANGED;
    if (strcmp(function_name, "Task_Broadcast") == 0)
        return SYMBOL_TASK_BROADCAST;
    if (strcmp(function_name, "Rain_Enable") == 0)
        return SYMBOL_RAIN_ENABLE;
    if (strcmp(function_name, "Rain_SetFalling") == 0)
        return SYMBOL_RAIN_SET_FALLING;
    if (strcmp(function_name, "Task_FindChild") == 0)
        return SYMBOL_TASK_FIND_CHILD;
    if (strcmp(function_name, "Task_FindNext") == 0)
        return SYMBOL_TASK_FIND_NEXT;
    if (strcmp(function_name, "Task_FindById") == 0)
        return SYMBOL_TASK_FIND_BY_ID;
    return 0;
}

static uint32_t harness_tick_ms;
uint32_t win32_tick_count(void)
{
    harness_tick_ms += 50u;
    return harness_tick_ms;
}

static uint32_t test_level = 0x00200000u;
static uint32_t test_level_child;
static uint32_t test_table_task;
static uint32_t test_table_id;
static int test_find_child_count;
static uint32_t test_task_next = 0x00300000u;
static uint32_t test_task_created;
static uint16_t test_task_type;
static uint16_t test_task_created_type;
static uint32_t test_type_name_address;
static int test_calls;
static int test_type_find_count;
static int test_task_new_count;
static int test_broadcast_count;
static int test_falling_count;
static uint32_t test_falling_last;
static uint32_t test_falling_enabled;
static uint32_t test_broadcast_task;
static uint32_t test_broadcast_event;
static uint32_t test_broadcast_flag;
static int test_rain_enable_count;
static uint32_t test_rain_enable_last;

uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context;
    (void)argument_count;
    test_calls++;
    switch (function_address) {
    case SYMBOL_TASK_TYPE_FIND:
        test_type_find_count++;
        test_type_name_address = arguments[0];
        return 0x42u;
    case SYMBOL_LEVEL_GET:
        return test_level;
    case SYMBOL_TASK_NEW_HEAD: {
        test_task_new_count++;
        uint32_t task = test_task_next;
        test_task_next += 0x200u;
        test_task_created = task;
        test_task_created_type = (uint16_t)arguments[1];
        test_task_type = (uint16_t)arguments[1];
        memcpy(g_mem + task + 0x1cu, &test_task_type, 2u);
        uint32_t rain = task + 0x100u;
        memcpy(g_mem + task + 0x20u, &rain, 4u);
        return task;
    }
    case SYMBOL_PARAM_CHANGED:
        return 7u;
    case SYMBOL_TASK_BROADCAST:
        test_broadcast_count++;
        test_broadcast_task = arguments[0];
        test_broadcast_event = arguments[1];
        test_broadcast_flag = arguments[2];
        return 0;
    case SYMBOL_RAIN_ENABLE:
        test_rain_enable_count++;
        test_rain_enable_last = arguments[0];
        return 0;
    case SYMBOL_RAIN_SET_FALLING:
        test_falling_count++;
        test_falling_last = arguments[0];
        test_falling_enabled = arguments[1];
        return 0;
    case SYMBOL_TASK_FIND_CHILD:
        test_find_child_count++;
        return test_level_child;
    case SYMBOL_TASK_FIND_NEXT:
        return 0;
    case SYMBOL_TASK_FIND_BY_ID:
        return test_table_task && arguments[0] == test_table_id ? test_table_task : 0;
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

static uint32_t u32_at(uint32_t address)
{
    uint32_t value = 0;
    memcpy(&value, g_mem + address, 4u);
    return value;
}

static uint8_t u8_at(uint32_t address)
{
    return g_mem[address];
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    toolkit_cheats_reset();
    uint32_t human = 0x00100000u;

    /* Default off: the weather tick does not touch the game. */
    check(toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_OFF, "weather starts off");
    int calls_before = test_calls;
    toolkit_cheats_note_player(human);
    check(test_calls == calls_before, "off leaves the game untouched");

    /* Rain: create the RainEffect task, configure it and broadcast Changed. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_RAIN);
    toolkit_cheats_note_player(human);
    check(test_type_find_count == 1 &&
              strcmp((const char *)(g_mem + test_type_name_address), "RainEffect") == 0,
          "the RainEffect task type is resolved by name");
    check(test_task_new_count == 1 && test_task_created == 0x00300000u &&
              test_task_created_type == 0x42u,
          "Task_NewHead builds the RainEffect task under the level");
    uint32_t task = test_task_created;
    check(u8_at(task + 0x24u) == 1u, "the task is configured for rain");
    check(u32_at(task + 0x28u) == 0x42480000u, "traceline start defaults to 50");
    check(u32_at(task + 0x2cu) == 0x41A00000u, "traceline end defaults to 20");
    check(u32_at(task + 0x30u) == 0x3EA00000u, "rain alpha defaults to 0.3125");
    check(u32_at(task + 0x34u) == 0x3EA00000u, "last alpha matches the rain alpha");
    check(u32_at(task + 0x38u) == 0u,
          "the task's VarString stays the level's empty one");
    check(test_broadcast_count == 1 && test_broadcast_task == task &&
              test_broadcast_event == 7u && test_broadcast_flag != 0 &&
              u8_at(test_broadcast_flag) == 1u,
          "the Changed event builds the rain object");
    check(test_rain_enable_count == 1 && test_rain_enable_last == 1u,
          "the rain draw pass is enabled");
    check(test_falling_count == 1 && test_falling_last == task + 0x100u &&
              test_falling_enabled == 1u,
          "the rain object is told to fall");

    /* Same mode on the next frame: nothing is rebuilt, the falling flag is
     * refreshed for the live rain object. */
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 1 && test_broadcast_count == 1 &&
              test_rain_enable_count == 1,
          "rain stays applied across frames");
    check(test_falling_count == 2 && test_falling_enabled == 1u,
          "the falling flag is driven every frame");

    /* Snow: the same task is switched to snow through a Changed event. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_SNOW);
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 1 && test_broadcast_count == 2 &&
              u8_at(task + 0x24u) == 0u,
          "switching to snow updates the same task");
    check(test_task_new_count == 1 && test_broadcast_count == 2,
          "switching snow keeps the task alive");

    /* Off: the level's own task is stopped (falling down, draw off) and is
     * never deleted by the weather module. */
    test_rain_enable_last = 1u;
    toolkit_cheat_weather(TOOLKIT_WEATHER_OFF);
    toolkit_cheats_note_player(human);
    check(test_falling_enabled == 0u && test_falling_last == task + 0x100u,
          "off lowers the falling flag on the created task");
    check(test_rain_enable_last == 0u,
          "off turns the rain draw pass back off");
    calls_before = test_calls;
    toolkit_cheats_note_player(human);
    check(test_calls == calls_before, "off is quiet after the task is stopped");

    /* A new level builds a fresh task when a weather mode is active. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_RAIN);
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 2, "rain spawns a task on the new level");
    test_level = 0x00220000u;
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 3 && test_task_created == 0x00300400u,
          "a level change is detected and a new task is built");

    /* A level that already owns a RainEffect task (the snow levels do) is
     * converted in place; no second effect is created beside it. */
    uint32_t level_task = 0x00320000u;
    uint32_t level_rain = level_task + 0x100u;
    uint16_t level_type = 0x42u;
    uint8_t level_snow = 0u;
    memcpy(g_mem + level_task + 0x1cu, &level_type, 2u);
    memcpy(g_mem + level_task + 0x20u, &level_rain, 4u);
    memcpy(g_mem + level_task + 0x24u, &level_snow, 1u);
    test_level_child = level_task;
    test_level = 0x00240000u;
    int find_child_before = test_find_child_count;
    test_task_new_count = 0;
    test_broadcast_count = 0;
    test_broadcast_task = 0u;
    toolkit_cheat_weather(TOOLKIT_WEATHER_RAIN);
    toolkit_cheats_note_player(human);
    check(test_find_child_count == find_child_before + 1,
          "the level's RainEffect children are enumerated");
    check(test_task_new_count == 0 && test_task_created != level_task,
          "the level's own effect is adopted, never duplicated");
    check(u8_at(level_task + 0x24u) == 1u && test_broadcast_task == level_task &&
              test_broadcast_count == 1,
          "the level's snow effect is turned into rain through its Changed event");
    check(test_falling_last == level_rain && test_falling_enabled == 1u,
          "the adopted rain object is told to fall");
    test_level_child = 0u;

    /* A level effect that is not a child of the level task is still found by
     * the id scan of the task table. */
    uint32_t table_task = 0x00340000u;
    uint32_t table_rain = table_task + 0x100u;
    memcpy(g_mem + table_task + 0x1cu, &level_type, 2u);
    memcpy(g_mem + table_task + 0x20u, &table_rain, 4u);
    memcpy(g_mem + table_task + 0x24u, &level_snow, 1u);
    test_table_id = 77u;
    test_table_task = table_task;
    test_level = 0x00260000u;
    test_task_new_count = 0;
    test_broadcast_task = 0u;
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 0, "the table-scanned level effect is adopted");
    check(u8_at(table_task + 0x24u) == 1u && test_broadcast_task == table_task,
          "the table-scanned effect is switched through its Changed event");
    test_table_task = 0u;

    /* Console: the weather command drives the same mode. */
    check(toolkit_console_execute("weather snow") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_SNOW,
          "console weather snow selects snow");
    check(toolkit_console_execute("weather bogus") == -1, "console weather rejects bad input");
    check(toolkit_console_execute("reset") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_OFF,
          "reset returns the weather mode to off");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit weather checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_weather_task_lifecycle(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_weather_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_weather_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit weather checks passed" in proc.stdout


def test_weather_gate_is_in_the_active_rain_bodies() -> None:
    """The flag reaches the recovered rain bodies through igi_weather_mode()."""
    falling = (ROOT / "src" / "fx" / "Rain_SetFalling.c").read_text()
    enable = (ROOT / "src" / "fx" / "Rain_Enable.c").read_text()
    create = (ROOT / "src" / "fx" / "RainEffect_Create.c").read_text()
    assert "igi_weather_mode()" in falling
    assert "igi_weather_mode()" in enable
    assert "igi_weather_mode()" in create
