"""Reversed Mods - weather controller tests.

The runtime owns the weather mode; the rain effect object is the level's
RainEffect task, created through the recovered Task_NewHead native and driven
by the recovered RainEffect_Changed / RainEffect_Run handlers.  This harness
replaces the guest dispatch with a recorder and asserts the exact sequence:
task creation, the RainEffect parameter fields, the changed-event broadcast,
the Rain_Enable call and the delete on Off.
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
    SYMBOL_TASK_DELETE = 7,
    SYMBOL_TASK_FIND_CHILD = 8,
    SYMBOL_TASK_FIND_NEXT = 9,
    SYMBOL_MEM_ALLOC = 10
};

/* A minimal model of the guest task tree: the level's child list holds each
 * task created through Task_NewHead until the engine (Task_Delete) removes it. */
#define TEST_TASKS 16
static struct {
    uint32_t task;
    uint32_t parent;
    uint16_t type;
} test_tasks[TEST_TASKS];
static int test_task_list_count;

static void test_task_list_add(uint32_t task, uint32_t parent, uint16_t type)
{
    if (test_task_list_count >= TEST_TASKS)
        return;
    test_tasks[test_task_list_count].task = task;
    test_tasks[test_task_list_count].parent = parent;
    test_tasks[test_task_list_count].type = type;
    test_task_list_count++;
}

static void test_task_list_remove(uint32_t task)
{
    for (int index = 0; index < test_task_list_count; index++) {
        if (test_tasks[index].task != task)
            continue;
        test_tasks[index] = test_tasks[test_task_list_count - 1];
        test_task_list_count--;
        return;
    }
}

static uint32_t test_task_find_child(uint32_t parent, uint16_t type)
{
    for (int index = 0; index < test_task_list_count; index++) {
        if (test_tasks[index].parent == parent && test_tasks[index].type == type)
            return test_tasks[index].task;
    }
    return 0u;
}

static uint32_t test_task_find_next(uint32_t task, uint16_t type)
{
    for (int index = 0; index < test_task_list_count; index++) {
        if (test_tasks[index].task != task)
            continue;
        for (int next = index + 1; next < test_task_list_count; next++) {
            if (test_tasks[next].parent == test_tasks[index].parent &&
                test_tasks[next].type == type)
                return test_tasks[next].task;
        }
        break;
    }
    return 0u;
}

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
    if (strcmp(function_name, "Task_Delete") == 0)
        return SYMBOL_TASK_DELETE;
    if (strcmp(function_name, "Task_FindChild") == 0)
        return SYMBOL_TASK_FIND_CHILD;
    if (strcmp(function_name, "Task_FindNext") == 0)
        return SYMBOL_TASK_FIND_NEXT;
    if (strcmp(function_name, "Mem_Alloc") == 0)
        return SYMBOL_MEM_ALLOC;
    return 0;
}

static uint32_t test_level = 0x00200000u;
static uint32_t test_task_next = 0x00300000u;
static uint32_t test_task_created;
static uint16_t test_task_type;
static uint16_t test_task_created_type;
static uint32_t test_type_name_address;
static int test_calls;
static int test_type_find_count;
static int test_task_new_count;
static int test_broadcast_count;
static int test_delete_count;
static uint32_t test_broadcast_task;
static uint32_t test_broadcast_event;
static uint32_t test_broadcast_flag;
static uint32_t test_deleted_task;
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
        test_task_list_add(task, arguments[0], test_task_type);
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
    case SYMBOL_TASK_DELETE:
        test_delete_count++;
        test_deleted_task = arguments[0];
        test_task_list_remove(arguments[0]);
        memset(g_mem + arguments[0] + 0x1cu, 0, 2u);
        return 0;
    case SYMBOL_TASK_FIND_CHILD:
        return test_task_find_child(arguments[0], (uint16_t)arguments[1]);
    case SYMBOL_TASK_FIND_NEXT:
        return test_task_find_next(arguments[0], (uint16_t)arguments[1]);
    case SYMBOL_MEM_ALLOC:
        return scratch_strdup_permanent("");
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
    uint32_t expression = u32_at(task + 0x38u);
    check(expression != 0 && strcmp((const char *)(g_mem + expression), "1") == 0,
          "Is Active is the constant 1 expression");
    check(test_broadcast_count == 1 && test_broadcast_task == task &&
              test_broadcast_event == 7u && test_broadcast_flag != 0 &&
              u8_at(test_broadcast_flag) == 1u,
          "the Changed event builds the rain object");
    check(test_rain_enable_count == 1 && test_rain_enable_last == 1u,
          "the rain draw pass is enabled");

    /* Same mode on the next frame: nothing is rebuilt. */
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 1 && test_broadcast_count == 1 &&
              test_rain_enable_count == 1,
          "rain stays applied across frames");

    /* Snow: the same task is switched to snow through a Changed event. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_SNOW);
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 1 && test_broadcast_count == 2 &&
              u8_at(task + 0x24u) == 0u,
          "switching to snow updates the same task");
    check(test_deleted_task == 0 && test_delete_count == 0,
          "switching snow keeps the task alive");

    /* Off: the created task is deleted and the tick goes quiet. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_OFF);
    toolkit_cheats_note_player(human);
    check(test_delete_count == 1 && test_deleted_task == task,
          "off deletes the created RainEffect task");
    calls_before = test_calls;
    toolkit_cheats_note_player(human);
    check(test_calls == calls_before, "off is stable after the delete");

    /* A new level builds a fresh task when a weather mode is active. */
    toolkit_cheat_weather(TOOLKIT_WEATHER_RAIN);
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 2, "rain spawns a task on the new level");
    test_level = 0x00220000u;
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 3 && test_task_created == 0x00300400u,
          "a level change is detected and a new task is built");

    /* Level teardown: release deletes the task while its owner is alive. */
    uint32_t live_task = test_task_created;
    int deletes_before = test_delete_count;
    toolkit_weather_release();
    check(test_delete_count == deletes_before + 1 && test_deleted_task == live_task,
          "release deletes the live RainEffect task before level teardown");
    toolkit_cheats_note_player(human);
    check(test_task_new_count == 4, "the next tick rebuilds the task after release");

    /* Stale pointer: the engine freed the task with its level while the cached
     * pointer stayed; deleting it would fault in Task_Unlink. The tick must
     * drop it without calling Task_Delete, and rebuild when the mode is on. */
    uint32_t stale_task = test_task_created;
    test_task_list_remove(stale_task);
    memset(g_mem + stale_task, 0xCD, 0x20u);
    deletes_before = test_delete_count;
    toolkit_cheat_weather(TOOLKIT_WEATHER_OFF);
    toolkit_cheats_note_player(human);
    check(test_delete_count == deletes_before,
          "a stale RainEffect pointer is dropped, never passed to Task_Delete");
    check(test_task_new_count == 4, "dropping a stale task does not rebuild while off");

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
