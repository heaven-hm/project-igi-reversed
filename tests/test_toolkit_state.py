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

uint32_t src_symbol_address(const char *name)
{
    if (name && strcmp(name, "Game_GetPlayer") == 0)
        return 0x00416A70u;
    return 0u;
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context; (void)address; (void)argument_count; (void)arguments;
    return 0x00100000u;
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
