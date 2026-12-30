"""First-party accessor tests for the player weapon state machine.

These accessors are not recovered US-retail functions: they carry no retail
address and no golden vector.  The portable test compiles the accessor source on
the host with a seeded guest image and proves every getter/setter against the
recovered HumanPlayer layout (weapon state machine at HumanPlayer + 0xCF8).
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "human_weapon_state.h"
#include "igi.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

#define HUMAN_ADDR 0x00100000u
#define TABLE_ADDR 0x00120000u
#define MACHINE_BASE 0xCF8u
#define HUMAN_SPAN 0xDF0u

static int failures;

static void check(int ok, const char *what)
{
    if (!ok) {
        printf("FAIL %s\n", what);
        failures++;
    }
}

static void put32(uint32_t address, uint32_t value)
{
    memcpy(g_mem + address, &value, 4u);
}

static uint32_t get32(uint32_t address)
{
    uint32_t value;
    memcpy(&value, g_mem + address, 4u);
    return value;
}

static void seed_machine(void)
{
    uint32_t handler;
    memset(g_mem, 0, 0x200000u);
    put32(HUMAN_ADDR + 0xCFC, TABLE_ADDR);
    for (handler = 0; handler < 13u; handler++)
        put32(TABLE_ADDR + handler * 4u, 0x00400000u + handler);
    put32(HUMAN_ADDR + 0xD00, 0x11223344u);
    put32(HUMAN_ADDR + 0xD04, 7);
    put32(HUMAN_ADDR + 0xD08, 3);
    put32(HUMAN_ADDR + 0xD0C, 0x00400000u + 3u);
    put32(HUMAN_ADDR + 0xD58, 4);
    put32(HUMAN_ADDR + 0xD5C, 5);
    put32(HUMAN_ADDR + 0xD60, 120);
    put32(HUMAN_ADDR + 0xD64, 30);
    memset(g_mem + HUMAN_ADDR + 0xD80, 0xA5, 0x40u);
}

int main(void)
{
    HumanPlayer *human = (HumanPlayer *)(uintptr_t)HUMAN_ADDR;

    g_guest_mem_size = 0x200000u;
    g_mem = (uint8_t *)calloc(1u, g_guest_mem_size);
    if (!g_mem)
        return 2;

    seed_machine();

    check(Human_GetWeaponState(human) == 3, "state getter returns the state id");
    check(Human_GetWeaponInput(human) == 0x11223344u, "input getter returns the input bits");
    check(Human_GetWeaponTimer(human) == 120, "timer getter returns actionFrames");
    check(Human_GetWeaponTimerFrame(human) == 30, "timer frame getter returns actionFrame");
    check(Human_GetWeaponAnimFrame(human) == 4, "animation frame getter returns weaponAnim");
    check(Human_GetWeaponAnimRequest(human) == 5, "animation request getter returns weaponAnimReq");

    check(Human_SetWeaponState(human, 5) == 1, "state setter accepts state 5");
    check(Human_GetWeaponState(human) == 5, "state setter writes the state id");
    check(get32(HUMAN_ADDR + 0xD04) == 3u, "state setter moves the old state to previous");
    check(get32(HUMAN_ADDR + 0xD0C) == 0x00400005u, "state setter installs the state handler");

    check(Human_SetWeaponState(human, 0) == 1, "state setter accepts state 0");
    check(Human_GetWeaponState(human) == 0, "state setter writes state 0");
    check(Human_SetWeaponState(human, 12) == 1, "state setter accepts state 12");
    check(Human_GetWeaponState(human) == 12, "state setter writes state 12");
    check(Human_SetWeaponState(human, -1) == 0, "state setter refuses a negative state");
    check(Human_SetWeaponState(human, 13) == 0, "state setter refuses state 13");
    check(Human_GetWeaponState(human) == 12, "refused state leaves the state unchanged");

    check(Human_SetWeaponInput(human, 0xFFFFFFFFu) == 1, "input setter accepts all bits");
    check(Human_GetWeaponInput(human) == 0xFFFFFFFFu, "input setter writes the input bits");
    check(Human_SetWeaponTimer(human, 0) == 1, "timer setter accepts zero");
    check(Human_GetWeaponTimer(human) == 0, "timer setter writes zero");
    check(Human_SetWeaponTimer(human, 1000) == 1, "timer setter accepts a larger timer");
    check(Human_GetWeaponTimer(human) == 1000, "timer setter writes 1000");
    check(Human_SetWeaponTimerFrame(human, 999) == 1, "timer frame setter accepts a frame");
    check(Human_GetWeaponTimerFrame(human) == 999, "timer frame setter writes 999");
    check(Human_SetWeaponAnimFrame(human, 9) == 1, "animation frame setter accepts 9");
    check(Human_GetWeaponAnimFrame(human) == 9, "animation frame setter writes 9");
    check(Human_SetWeaponAnimRequest(human, 10) == 1, "animation request setter accepts 10");
    check(Human_GetWeaponAnimRequest(human) == 10, "animation request setter writes 10");

    check(Human_SetWeaponTimer(human, -1) == 0, "timer setter refuses a negative timer");
    check(Human_SetWeaponAnimFrame(human, -1) == 0, "animation setter refuses a negative frame");

    check(memcmp(g_mem + HUMAN_ADDR + 0xD80, "\xA5\xA5\xA5\xA5", 4u) == 0,
          "setters leave the neighbouring fields untouched");

    check(Human_GetWeaponState(NULL) == -1, "state getter refuses a null human");
    check(Human_GetWeaponTimer(NULL) == -1, "timer getter refuses a null human");
    check(Human_GetWeaponAnimFrame(NULL) == -1, "animation getter refuses a null human");
    check(Human_SetWeaponState(NULL, 1) == 0, "state setter refuses a null human");
    check(Human_SetWeaponInput(NULL, 1) == 0, "input setter refuses a null human");
    check(Human_GetWeaponState((const HumanPlayer *)(uintptr_t)0x100u) == -1,
          "state getter refuses the null guard region");
    check(Human_GetWeaponState((const HumanPlayer *)(uintptr_t)(g_guest_mem_size - 0x10u)) == -1,
          "state getter refuses a block that crosses the end of guest memory");

    put32(HUMAN_ADDR + 0xCFC, 0);
    check(Human_SetWeaponState(human, 1) == 0, "state setter refuses a null state table");
    put32(HUMAN_ADDR + 0xCFC, TABLE_ADDR);
    put32(TABLE_ADDR + 4u, 0);
    check(Human_SetWeaponState(human, 1) == 0, "state setter refuses a null handler");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("human weapon state accessor checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_human_weapon_state_accessors(tmp_path: Path) -> None:
    source = tmp_path / "human_weapon_state_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "human_weapon_state_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "src" / "human_weapon_state.c"),
            f"-I{ROOT / 'src'}",
        ],
        check=True,
        cwd=tmp_path,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True, cwd=tmp_path)
    assert proc.returncode == 0, proc.stdout + proc.stderr
