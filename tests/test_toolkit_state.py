"""Reversed Mods - experimental save/load heuristic snapshot tests.

The snapshot stores the player position (read through the recovered Human
position fields) and the active toolkit cheats, and restores the position by
arming the recovered teleport branch that owns the player position write.  The
harness compiles the state and cheat modules with the real config parser and
seeds a fake player entity in guest memory, then checks the save file content,
the restored teleport target and cheat gates, the default-off gate and the
F5/F6 hotkey codes.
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
#include "toolkit_state.h"
#include "toolkit_cheats.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

int toolkit_enabled(void)
{
    return g_rt_config.toolkit_enabled;
}

static Ctx fake_context;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

static const struct { const char *name; uint32_t address; } symbols[] = {
    { "Game_GetPlayer", 0x00416A70u },
    { "Task_FindById", 0x004F1030u },
    { "Task_GetId", 0x004F1050u },
    { "TaskType_Find", 0x00401A70u },
    { "TaskType_IsA", 0x00401CF0u },
    { "Vehicle_SaveState", 0x004F46E0u },
    { "Vehicle_LoadState", 0x004F4780u },
};

uint32_t src_symbol_address(const char *name)
{
    for (unsigned index = 0; name && index < sizeof(symbols) / sizeof(symbols[0]); index++)
        if (strcmp(symbols[index].name, name) == 0)
            return symbols[index].address;
    return 0u;
}

#define FAKE_PLAYER 0x00100000u
#define FAKE_VEHICLE 0x00120000u
#define FAKE_VEHICLE_TYPE 5u
#define FAKE_VEHICLE_TASK_ID 7

static uint32_t heap_top = 0x00200000u;
static int vehicle_load_calls;
static uint8_t vehicle_load_state[0x78];

uint32_t scratch_strdup_permanent(const char *text)
{
    (void)text;
    return 0x00180000u;
}

uint32_t heap_alloc(uint32_t size)
{
    uint32_t address = heap_top;
    heap_top = (heap_top + size + 15u) & ~15u;
    return address;
}

void heap_free(uint32_t pointer)
{
    (void)pointer;
}

int Guest_MemoryReadBytes(uint32_t address, void *out, uint32_t length)
{
    if (!out || address + length > g_guest_mem_size)
        return 0;
    memcpy(out, g_mem + address, length);
    return 1;
}

int Guest_MemoryWriteBytes(uint32_t address, const void *in, uint32_t length)
{
    if (!in || address + length > g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, in, length);
    return 1;
}

int Guest_MemoryWriteU32(uint32_t address, uint32_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 4u);
}

int Guest_MemoryFill(uint32_t address, uint32_t length, uint8_t value)
{
    if (address + length > g_guest_mem_size)
        return 0;
    memset(g_mem + address, value, length);
    return 1;
}

int Guest_TaskType(uint32_t task, uint16_t *type)
{
    if (task != FAKE_VEHICLE)
        return 0;
    *type = FAKE_VEHICLE_TYPE;
    return 1;
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context;
    if (address == 0x00416A70u)
        return FAKE_PLAYER;
    if (address == 0x00401A70u)
        return FAKE_VEHICLE_TYPE;
    if (address == 0x00401CF0u)
        return argument_count >= 2 && arguments[0] == FAKE_VEHICLE_TYPE &&
                       arguments[1] == FAKE_VEHICLE_TYPE
                   ? 1u
                   : 0u;
    if (address == 0x004F1030u)
        return argument_count >= 1 && arguments[0] == (uint32_t)FAKE_VEHICLE_TASK_ID ? FAKE_VEHICLE : 0u;
    if (address == 0x004F1050u)
        return (uint32_t)FAKE_VEHICLE_TASK_ID;
    if (address == 0x004F46E0u) {
        uint32_t message = arguments[1];
        uint32_t primary = 0u;
        memcpy(&primary, g_mem + message, 4u);
        if (primary) {
            for (uint32_t index = 0; index < 0x78u; index++)
                g_mem[primary + index] = (uint8_t)(index ^ 0x5A);
        }
        return 0u;
    }
    if (address == 0x004F4780u) {
        uint32_t message = arguments[1];
        uint32_t primary = 0u;
        memcpy(&primary, g_mem + message, 4u);
        if (primary) {
            memcpy(vehicle_load_state, g_mem + primary, sizeof(vehicle_load_state));
            vehicle_load_calls++;
        }
        return 0u;
    }
    return 0u;
}

int Guest_HumanPosition(uint32_t human, double *x, double *y, double *z)
{
    if (!human || human + 0x38u > g_guest_mem_size)
        return 0;
    memcpy(x, g_mem + human + 0x20u, 8u);
    memcpy(y, g_mem + human + 0x28u, 8u);
    memcpy(z, g_mem + human + 0x30u, 8u);
    return 1;
}

int Guest_HumanSetPosition(uint32_t human, double x, double y, double z)
{
    if (!human || human + 0x38u > g_guest_mem_size)
        return 0;
    memcpy(g_mem + human + 0x20u, &x, 8u);
    memcpy(g_mem + human + 0x28u, &y, 8u);
    memcpy(g_mem + human + 0x30u, &z, 8u);
    return 1;
}

uint32_t Human_GetState(void *human)
{
    (void)human;
    return 0x00000003u;
}

uint32_t Human_IsDead(void *human)
{
    (void)human;
    return 0u;
}

uint32_t Human_IsCrouching(void *human)
{
    (void)human;
    return 0u;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static void set_player_position(double x, double y, double z)
{
    memcpy(g_mem + 0x00100000u + 0x20u, &x, 8u);
    memcpy(g_mem + 0x00100000u + 0x28u, &y, 8u);
    memcpy(g_mem + 0x00100000u + 0x30u, &z, 8u);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    g_guest_mem_size = 0x400000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    snprintf(g_rt_config.toolkit_state_file, sizeof(g_rt_config.toolkit_state_file), "%s", argv[1]);

    check(toolkit_state_enabled() == 0, "the experimental feature is off by default");
    set_player_position(0.0, 0.0, 0.0);
    check(toolkit_state_save_now() == 0 && toolkit_state_load_now() == 0,
          "save and load do nothing while the feature is off");

    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_state = 1;
    check(toolkit_state_enabled() == 1, "the feature turns on with [toolkit] state");

    /* World units are 1/4096 of the stored fixed-point position. */
    set_player_position(12.5 * 4096.0, -3.0 * 4096.0, 7.25 * 4096.0);
    toolkit_cheat_health(1);
    toolkit_cheat_ammo(0);
    toolkit_cheat_magz(1);
    toolkit_cheat_anaconda(0);
    toolkit_cheat_slow(50);
    toolkit_state_request_save();
    check(toolkit_state_save_requested() == 1, "the save request is recorded");
    check(toolkit_state_tick() == 1, "the frame boundary runs the save");
    check(toolkit_state_save_requested() == 0 && toolkit_state_saved() == 1,
          "the save request was consumed and the file marked saved");

    FILE *file = fopen(argv[1], "r");
    check(file != NULL, "the save file exists");
    char text[2048];
    size_t used = 0;
    if (file) {
        used = fread(text, 1, sizeof(text) - 1, file);
        text[used] = '\0';
        fclose(file);
    }
    check(strstr(text, "magic=IGISTAT1") != NULL, "the file carries the snapshot magic");
    check(strstr(text, "version=1") != NULL, "the file carries the version");
    check(strstr(text, "x=12.500000") != NULL && strstr(text, "y=-3.000000") != NULL &&
              strstr(text, "z=7.250000") != NULL,
          "the player world position is written");
    check(strstr(text, "cheat_health=1") != NULL && strstr(text, "cheat_magz=1") != NULL &&
              strstr(text, "slow_percent=50") != NULL,
          "the active cheats are written");
    check(strstr(text, "vehicle_count=1") != NULL, "one vehicle task is captured");
    check(strstr(text, "vehicle.0.id=7") != NULL, "the vehicle task id is recorded");
    check(strstr(text, "vehicle.0.state=5a5b") != NULL,
          "the vehicle SaveState block is hex-encoded in the file");

    /* Change the live state, then load: the position arms the teleport branch
     * and the cheats return to the saved gates. */
    toolkit_cheat_health(0);
    toolkit_cheat_magz(0);
    toolkit_cheat_slow(100);
    set_player_position(1.0, 2.0, 3.0);
    toolkit_state_request_load();
    check(toolkit_state_load_requested() == 1, "the load request is recorded");
    check(toolkit_state_tick() == 1, "the frame boundary runs the load");
    double x = 0.0, y = 0.0, z = 0.0;
    check(Guest_HumanPosition(0x00100000u, &x, &y, &z) && x == 12.5 * 4096.0 &&
              y == -3.0 * 4096.0 && z == 7.25 * 4096.0,
          "the load restores the saved player position");
    check(toolkit_cheat_health_enabled() == 1 && toolkit_cheat_magz_enabled() == 1 &&
              toolkit_cheat_slow_percent() == 50,
          "the load restores the active cheats");
    check(vehicle_load_calls == 1, "the load calls Vehicle_LoadState for the captured vehicle");
    check(vehicle_load_state[0] == (uint8_t)(0x00 ^ 0x5A) &&
              vehicle_load_state[0x77] == (uint8_t)(0x77 ^ 0x5A),
          "Vehicle_LoadState receives the unchanged saved block");

    check(toolkit_state_save_key_dik() == 0x3Fu, "F5 is the save hotkey");
    check(toolkit_state_load_key_dik() == 0x40u, "F6 is the load hotkey");
    snprintf(g_rt_config.toolkit_save_key, sizeof(g_rt_config.toolkit_save_key), "F7");
    snprintf(g_rt_config.toolkit_load_key, sizeof(g_rt_config.toolkit_load_key), "F8");
    check(toolkit_state_save_key_dik() == 0x41u, "a configured save key is honoured");
    check(toolkit_state_load_key_dik() == 0x42u, "a configured load key is honoured");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit state checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_state_heuristic_save_round_trip(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_state_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_state_harness"
    save_file = tmp_path / "savedstate.txt"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_state.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
        cwd=tmp_path,
    )
    proc = subprocess.run([str(binary), str(save_file)], capture_output=True, text=True,
                          cwd=tmp_path)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert save_file.is_file()
