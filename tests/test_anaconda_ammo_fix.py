"""Reversed Mods - Anaconda Ammo gate maps the Colt Anaconda to the .44 pool.

The retail weapon record gives the Colt Anaconda the same calibre (357) as the
Desert Eagle, so both resolve to one ammo pool.  With the gate on,
``Gun_ParamChangedHandler`` (src/weapon/Gun_ParamChangedHandler.c) must resolve
the Anaconda's pool by the .44 magnum calibre (44) instead while leaving the
Desert Eagle and the gate-off path on the retail lookup.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "weapon/weapon.h"
#include "anim/anim.h"
#include "mem/mem.h"
#include "qtask/qtask.h"
#include "virmodel/virmodel.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

#define WEAPON_TYPE_COLT 0x00200000u
#define WEAPON_TYPE_EAGLE 0x00200800u
#define GUN 0x00201000u
#define AMMO_357 0x00202000u
#define AMMO_44 0x00203000u

static int anaconda_gate;
static int current_weapon_id;
static int magnum_ammo_loaded = 1;
static int failures;

int toolkit_cheat_anaconda_enabled(void)
{
    return anaconda_gate;
}

uint32_t Mem_PushMode(uint8_t mode)
{
    (void)mode;
    return 0u;
}

void Mem_PopMode(void)
{
}

int Script_EvalExpr(const char *text)
{
    (void)text;
    return current_weapon_id;
}

WeaponType *WeaponType_Find(int item_id)
{
    if (item_id == 21)
        return (WeaponType *)(g_mem + WEAPON_TYPE_COLT);
    if (item_id == 3)
        return (WeaponType *)(g_mem + WEAPON_TYPE_EAGLE);
    return NULL;
}

AmmoType *AmmoType_FindByCaliber(int caliber)
{
    if (caliber == 357)
        return (AmmoType *)(g_mem + AMMO_357);
    if (caliber == 44 && magnum_ammo_loaded)
        return (AmmoType *)(g_mem + AMMO_44);
    return NULL;
}

VirModel *VirModel_Find(const char *text)
{
    (void)text;
    return NULL;
}

void RigidDynCubeObj_SetModel(RigidDynCubeObj *object, void **model)
{
    (void)object;
    (void)model;
}

void Task_DeleteChildren(Task *task)
{
    (void)task;
}

uint32_t RigidDynCubeObj_CreateMagicObjs()
{
    return 0u;
}

static void write_u32(uint32_t address, uint32_t value)
{
    memcpy(g_mem + address, &value, sizeof(value));
}

static uint32_t read_u32(uint32_t address)
{
    uint32_t value = 0;
    memcpy(&value, g_mem + address, sizeof(value));
    return value;
}

static void seed_weapon_types(void)
{
    memset(g_mem, 0, g_guest_mem_size);
    strcpy((char *)(g_mem + WEAPON_TYPE_COLT + 0x110), "Colt Anaconda");
    write_u32(WEAPON_TYPE_COLT + 0x00, 21u);
    write_u32(WEAPON_TYPE_COLT + 0x63c, 357u);
    strcpy((char *)(g_mem + WEAPON_TYPE_EAGLE + 0x110), "Desert Eagle");
    write_u32(WEAPON_TYPE_EAGLE + 0x00, 3u);
    write_u32(WEAPON_TYPE_EAGLE + 0x63c, 357u);
    write_u32(AMMO_357 + 0x00, 1u);
    write_u32(AMMO_357 + 0x04, 357u);
    write_u32(AMMO_44 + 0x00, 10u);
    write_u32(AMMO_44 + 0x04, 44u);
}

static uint32_t resolve_pool(int weapon_id, int gate)
{
    current_weapon_id = weapon_id;
    anaconda_gate = gate;
    write_u32(GUN + 0x128, 0u);
    write_u32(GUN + 0x12c, 0u);
    Gun_ParamChangedHandler((Gun *)(g_mem + GUN));
    return read_u32(GUN + 0x12c);
}

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    uintptr_t reservation_size = 0x600000ull + 0x100000000ull;
    void *reservation = mmap(NULL, reservation_size, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (reservation == MAP_FAILED)
        return 2;
    uintptr_t aligned = ((uintptr_t)reservation + 0xFFFFFFFFull) & ~0xFFFFFFFFull;
    g_mem = (uint8_t *)aligned;

    seed_weapon_types();

    check(resolve_pool(21, 0) == AMMO_357,
          "gate off keeps the Anaconda on the retail .357 pool");
    check(resolve_pool(3, 0) == AMMO_357,
          "gate off keeps the Desert Eagle on the retail .357 pool");

    check(resolve_pool(21, 1) == AMMO_44,
          "gate on resolves the Anaconda to the .44 magnum pool");
    check(resolve_pool(3, 1) == AMMO_357,
          "gate on leaves the Desert Eagle on its .357 pool");
    check(resolve_pool(21, 1) != resolve_pool(3, 1),
          "gate on gives the Anaconda and the Desert Eagle different pools");
    check(read_u32(GUN + 0x100) == 3u && read_u32(GUN + 0x128) == WEAPON_TYPE_EAGLE,
          "the gun recorded its weapon id and type");

    magnum_ammo_loaded = 0;
    check(resolve_pool(21, 1) == AMMO_357,
          "gate on falls back to the retail pool when no .44 ammo type is loaded");
    magnum_ammo_loaded = 1;

    check(resolve_pool(21, 0) == AMMO_357,
          "turning the gate off restores retail behaviour");

    munmap(reservation, reservation_size);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("anaconda ammo fix checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_anaconda_ammo_fix_resolves_the_magnum_pool(tmp_path: Path) -> None:
    source = tmp_path / "anaconda_ammo_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "anaconda_ammo_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1",
            "-Wno-int-conversion", "-Wno-incompatible-pointer-types",
            "-Wno-incompatible-function-pointer-types", "-Wno-deprecated-non-prototype",
            "-o", str(binary), str(source),
            str(ROOT / "src" / "weapon" / "Gun_ParamChangedHandler.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
            f"-I{ROOT / 'src' / 'weapon'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "anaconda ammo fix checks passed" in proc.stdout


WEAPON_TYPE_HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "weapon/weapon.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

#define TYPE_COLT 0x00200000u
#define TYPE_EAGLE 0x00200800u
#define CALIBER_OFFSET 0x63c
#define NAME_OFFSET 0x110

static int anaconda_gate;
static int failures;

int toolkit_cheat_anaconda_enabled(void)
{
    return anaconda_gate;
}

void rt_native_method_enter(uint32_t addr, const char *name, unsigned arg_count, ...)
{
    (void)addr;
    (void)name;
    (void)arg_count;
}

int WeaponType_GetCount(void)
{
    return 2;
}

WeaponType *WeaponType_Get(int index)
{
    return (WeaponType *)(uintptr_t)(index == 0 ? TYPE_COLT : TYPE_EAGLE);
}

static int32_t read_caliber(uint32_t base)
{
    int32_t value = 0;
    memcpy(&value, g_mem + base + CALIBER_OFFSET, sizeof(value));
    return value;
}

static void write_caliber(uint32_t base, int32_t value)
{
    memcpy(g_mem + base + CALIBER_OFFSET, &value, sizeof(value));
}

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    uint32_t id = 21u;
    memcpy(g_mem + TYPE_COLT, &id, sizeof(id));
    id = 3u;
    memcpy(g_mem + TYPE_EAGLE, &id, sizeof(id));
    strcpy((char *)(g_mem + TYPE_COLT + NAME_OFFSET), "Colt Anaconda");
    strcpy((char *)(g_mem + TYPE_EAGLE + NAME_OFFSET), "Desert Eagle");
    write_caliber(TYPE_COLT, 357);
    write_caliber(TYPE_EAGLE, 357);

    anaconda_gate = 0;
    check(WeaponType_Find(21) != NULL, "the Anaconda weapon type is found");
    check(read_caliber(TYPE_COLT) == 357,
          "gate off keeps the retail .357 Anaconda calibre");
    check(WeaponType_Find(99) == NULL, "an unknown weapon id is not found");

    anaconda_gate = 1;
    WeaponType_Find(21);
    check(read_caliber(TYPE_COLT) == 44,
          "gate on changes the Anaconda calibre to the .44 magnum calibre");
    WeaponType_Find(3);
    check(read_caliber(TYPE_EAGLE) == 357,
          "gate on leaves the Desert Eagle on the .357 calibre");

    write_caliber(TYPE_COLT, 357);
    WeaponType_Find(21);
    check(read_caliber(TYPE_COLT) == 44,
          "gate on reapplies the .44 calibre after a weapon config reload");
    anaconda_gate = 0;
    WeaponType_Find(21);
    check(read_caliber(TYPE_COLT) == 357,
          "gate off restores the retail .357 calibre");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("anaconda weapon type checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_weapon_type_find_switches_the_anaconda_calibre(tmp_path: Path) -> None:
    source = tmp_path / "weapon_type_harness.c"
    source.write_text(WEAPON_TYPE_HARNESS_SOURCE)
    binary = tmp_path / "weapon_type_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1",
            "-Wno-int-conversion", "-Wno-incompatible-pointer-types",
            "-Wno-incompatible-function-pointer-types", "-Wno-deprecated-non-prototype",
            "-o", str(binary), str(source),
            str(ROOT / "src" / "weapon" / "WeaponType_Find.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "anaconda weapon type checks passed" in proc.stdout
