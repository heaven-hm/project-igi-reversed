"""Reversed Mods sandbox - the ini switches and the gates the bodies read.

The harness links the real `runtime/src/config.c` and
`runtime/src/toolkit_sandbox.c` against the recovered `src/igi.h` gates, so the
check covers the whole path the game uses: an ini line reaches
`g_rt_config.sandbox_module[]`/`sandbox_scene[]` and the gate a recovered body
reads answers with it.

The second test pins the mapping itself: every native the sandbox table names is
a recovered body that asks its gate before doing the module's work, so a rename
or a regenerated body that loses the gate fails here.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

# module -> (gate call, recovered natives the gate sits in)
MODULE_NATIVES = {
    "human": "src/human/HumanPlayer_Update.c",
    "weapons": [
        "src/human/HumanPlayer_UpdateWeaponInput.c",
        "src/weapon/Gun_RunHandler.c",
        "src/weapon/Gun_FireHandler.c",
        "src/weapon/Gun_ReloadHandler.c",
        "src/weapon/Weapon_Fire.c",
    ],
    "ammo": [
        "src/weapon/AmmoPickup_Run.c",
        "src/weapon/AmmoPickup_Update.c",
        "src/weapon/AmmoList_Find.c",
    ],
    "ai": [
        "src/human/Soldier_RunHandler.c",
        "src/human/Soldier_Update.c",
        "src/human/HumanAI_Update.c",
    ],
    "vehicles": [
        "src/vehicle/Vehicle_RunHandler.c",
        "src/vehicle/Car_Run.c",
        "src/vehicle/Heli_Run.c",
        "src/vehicle/Plane_Run.c",
        "src/vehicle/Train_Run.c",
        "src/vehicle/Rotor_Run.c",
        "src/vehicle/Wheel_Run.c",
        "src/vehicle/CarAI_Run.c",
    ],
    "world": [
        "src/object/SectorObject_Run.c",
        "src/object/MagicObj_RunHandler.c",
        "src/world/Door_RunHandler.c",
        "src/world/Switch_RunHandler.c",
        "src/world/Cabinet_Run.c",
        "src/world/Fence_Run.c",
        "src/world/Elevator_RunHandler.c",
    ],
    "script": ["src/core/LevelScript_Run.c", "src/script/Script_Run.c"],
    "camera": [
        "src/human/HumanCamera_RunHandler.c",
        "src/camera/CameraControl_Run.c",
        "src/scamera/SCamera_Run.c",
    ],
    "hud": [
        "src/menu/StatusMessageScreen_Run.c",
        "src/menu/StatusMessageScreen_Draw.c",
    ],
}

SCENE_NATIVES = {
    "render": "src/render/Scene_DrawAll.c",
    "models": "src/modelfile/ModelFile_LoadMeshes.c",
    "input": "src/human/HumanPlayer_InputHandler.c",
    "time": "src/qtask/Timer_GetMs.c",
}

HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "toolkit_sandbox.h"
#include "igi.h"

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void toolkit_status_message(const char *text)
{
    (void)text;
}

unsigned rt_loading_screen_serial(void)
{
    return 0;
}

static uint32_t harness_tick_ms;
uint32_t win32_tick_count(void)
{
    harness_tick_ms += 50u;
    return harness_tick_ms;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

/* Every gate a recovered body reads, in module order. */
static int module_gate(int index)
{
    switch (index) {
    case TOOLKIT_SANDBOX_HUMAN: return igi_sandbox_module(IGI_SANDBOX_MODULE_HUMAN);
    case TOOLKIT_SANDBOX_WEAPONS: return igi_sandbox_module(IGI_SANDBOX_MODULE_WEAPONS);
    case TOOLKIT_SANDBOX_AMMO: return igi_sandbox_module(IGI_SANDBOX_MODULE_AMMO);
    case TOOLKIT_SANDBOX_AI: return igi_sandbox_module(IGI_SANDBOX_MODULE_AI);
    case TOOLKIT_SANDBOX_VEHICLES: return igi_sandbox_module(IGI_SANDBOX_MODULE_VEHICLES);
    case TOOLKIT_SANDBOX_WORLD: return igi_sandbox_module(IGI_SANDBOX_MODULE_WORLD);
    case TOOLKIT_SANDBOX_SCRIPT: return igi_sandbox_module(IGI_SANDBOX_MODULE_SCRIPT);
    case TOOLKIT_SANDBOX_CAMERA: return igi_sandbox_module(IGI_SANDBOX_MODULE_CAMERA);
    case TOOLKIT_SANDBOX_HUD: return igi_sandbox_module(IGI_SANDBOX_MODULE_HUD);
    default: return -1;
    }
}

static int scene_gate(int index)
{
    switch (index) {
    case TOOLKIT_SANDBOX_SCENE_RENDER: return igi_sandbox_scene(IGI_SANDBOX_SCENE_RENDER);
    case TOOLKIT_SANDBOX_SCENE_MODELS: return igi_sandbox_scene(IGI_SANDBOX_SCENE_MODELS);
    case TOOLKIT_SANDBOX_SCENE_INPUT: return igi_sandbox_scene(IGI_SANDBOX_SCENE_INPUT);
    case TOOLKIT_SANDBOX_SCENE_TIME: return igi_sandbox_scene(IGI_SANDBOX_SCENE_TIME);
    default: return -1;
    }
}

static void write_ini(const char *path, const char *text)
{
    FILE *file = fopen(path, "w");
    if (!file)
        return;
    fputs(text, file);
    fclose(file);
}

int main(const int argc, char **argv)
{
    if (argc < 2)
        return 2;
    const char *directory = argv[1];
    char path[512];
    snprintf(path, sizeof(path), "%s/case.ini", directory);

    /* Stock run: the sandbox is off and every gate reads 1. */
    write_ini(path, "[toolkit]\nenabled = true\n[execution]\nmode = hybrid\n");
    check(rt_config_load(directory, path) == 0, "stock ini loads");
    check(toolkit_sandbox_enabled() == 0, "sandbox starts off");
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        check(module_gate(index) == 1, "a stock run leaves every module on");
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        check(scene_gate(index) == 1, "a stock run leaves every scene switch on");

    /* Sandbox on with no [modules] section: the minimal set - script and HUD. */
    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\nlevel = 3\n");
    check(rt_config_load(directory, path) == 0, "sandbox ini loads");
    check(toolkit_sandbox_enabled() == 1, "sandbox is on");
    check(module_gate(TOOLKIT_SANDBOX_HUMAN) == 0, "human is off by default");
    check(module_gate(TOOLKIT_SANDBOX_WEAPONS) == 0, "weapons are off by default");
    check(module_gate(TOOLKIT_SANDBOX_AMMO) == 0, "ammo is off by default");
    check(module_gate(TOOLKIT_SANDBOX_AI) == 0, "ai is off by default");
    check(module_gate(TOOLKIT_SANDBOX_VEHICLES) == 0, "vehicles are off by default");
    check(module_gate(TOOLKIT_SANDBOX_WORLD) == 0, "world is off by default");
    check(module_gate(TOOLKIT_SANDBOX_SCRIPT) == 1, "the script VM is on by default");
    check(module_gate(TOOLKIT_SANDBOX_CAMERA) == 0, "camera is off by default");
    check(module_gate(TOOLKIT_SANDBOX_HUD) == 1, "the HUD is on by default");
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        check(scene_gate(index) == 0, "the minimal scene is off by default");
    check(g_rt_config.sandbox_level == 3, "level reaches the sandbox");
    check(g_rt_config.sandbox_status == 1, "the status line is on by default");
    char state[200];
    check(toolkit_sandbox_state_text(state, sizeof(state)) == 1, "state text fits");
    check(strcmp(state, "L3 SCRIPT HUD | RENDER- MODELS- INPUT- TIME-") == 0,
          "state text names the running modules and the scene switches");

    /* Each module is dialled from the ini without a code change. */
    write_ini(path,
              "[toolkit]\nenabled = true\n"
              "[sandbox]\nenabled = true\nlevel = 7\n"
              "render = true\nmodels = true\ninput = true\ntime = true\nstatus = false\n"
              "[modules]\nhuman = 1\nweapons = 1\nammo = 1\nai = 1\nvehicles = 1\nworld = 1\n"
              "script = 1\ncamera = 1\nhud = 1\n");
    check(rt_config_load(directory, path) == 0, "full-on ini loads");
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        check(module_gate(index) == 1, "a module switched on in the ini runs");
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        check(scene_gate(index) == 1, "a scene switch turned on in the ini runs");
    check(g_rt_config.sandbox_status == 0, "status can be switched off");

    /* One subsystem at a time: only the script VM and the human. */
    write_ini(path,
              "[toolkit]\nenabled = true\n"
              "[sandbox]\nenabled = true\nlevel = 2\n"
              "[modules]\nhuman = 1\nai = 0\nscript = 1\nhud = 0\n");
    check(rt_config_load(directory, path) == 0, "single-module ini loads");
    check(module_gate(TOOLKIT_SANDBOX_HUMAN) == 1, "human is on");
    check(module_gate(TOOLKIT_SANDBOX_AI) == 0, "ai is off");
    check(module_gate(TOOLKIT_SANDBOX_SCRIPT) == 1, "script is on");
    check(module_gate(TOOLKIT_SANDBOX_HUD) == 0, "hud is off");

    /* player is the human module under its level-facing name. */
    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\nlevel = 1\nplayer = 1\n");
    check(rt_config_load(directory, path) == 0, "player ini loads");
    check(module_gate(TOOLKIT_SANDBOX_HUMAN) == 1, "player = 1 starts the human module");

    /* One file, a block per subsystem, [sandbox] active picks the block. */
    write_ini(path,
              "[toolkit]\nenabled = true\n"
              "[sandbox]\nenabled = true\nlevel = 4\nactive = human\n"
              "[human]\nhuman = 1\nrender = 1\n"
              "[weapon]\nweapons = 1\nammo = 1\n"
              "[ui]\nhud = 1\ncamera = 1\n");
    check(rt_config_load(directory, path) == 0, "profile ini loads");
    check(module_gate(TOOLKIT_SANDBOX_HUMAN) == 1, "the active human block runs the human module");
    check(module_gate(TOOLKIT_SANDBOX_WEAPONS) == 0, "the inactive weapon block leaves weapons off");
    check(module_gate(TOOLKIT_SANDBOX_AMMO) == 0, "the inactive weapon block leaves ammo off");
    check(module_gate(TOOLKIT_SANDBOX_SCRIPT) == 1, "script keeps its default under a block");
    check(scene_gate(TOOLKIT_SANDBOX_SCENE_RENDER) == 1, "the block's render = 1 applies");
    check(scene_gate(TOOLKIT_SANDBOX_SCENE_MODELS) == 0, "a scene switch the block omits keeps its default");

    write_ini(path,
              "[toolkit]\nenabled = true\n"
              "[sandbox]\nenabled = true\nlevel = 4\nactive = weapon\n"
              "[human]\nhuman = 1\nrender = 1\n"
              "[weapon]\nweapons = 1\nammo = 1\n");
    check(rt_config_load(directory, path) == 0, "the weapon block loads");
    check(module_gate(TOOLKIT_SANDBOX_WEAPONS) == 1 && module_gate(TOOLKIT_SANDBOX_AMMO) == 1,
          "the active weapon block runs weapons and ammo");
    check(module_gate(TOOLKIT_SANDBOX_HUMAN) == 0, "the human block is not applied when not selected");
    check(scene_gate(TOOLKIT_SANDBOX_SCENE_RENDER) == 0, "an unselected block does not touch the scene");

    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\nactive = nope\n");
    check(rt_config_load(directory, path) != 0, "an unknown active block is reported");
    check(strstr(g_rt_config.error, "names no [nope] block") != NULL,
          "the error names the missing block");

    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\n[human]\nteleport = 1\n");
    check(rt_config_load(directory, path) != 0, "an unknown key in a block is reported");
    check(strstr(g_rt_config.error, "unknown key") != NULL, "the error names the unknown key");

    /* The sandbox needs the toolkit master switch: without it nothing is gated. */
    write_ini(path, "[toolkit]\nenabled = false\n[sandbox]\nenabled = true\nlevel = 1\n");
    check(rt_config_load(directory, path) == 0, "toolkit-off ini loads");
    check(toolkit_sandbox_enabled() == 0, "the sandbox is inert without the toolkit flag");
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        check(module_gate(index) == 1, "no gate fires without the toolkit flag");

    /* A typo in [modules] is a configuration error, not a silent off. */
    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\n[modules]\nhumans = 1\n");
    check(rt_config_load(directory, path) != 0, "an unknown module name is reported");
    check(strstr(g_rt_config.error, "unknown sandbox module") != NULL,
          "the error names the unknown module");

    /* An out-of-range level is a configuration error too. */
    write_ini(path, "[toolkit]\nenabled = true\n[sandbox]\nenabled = true\nlevel = 0\n");
    check(rt_config_load(directory, path) != 0, "level 0 is reported");
    check(strstr(g_rt_config.error, "invalid sandbox level") != NULL, "the error names the level");

    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit sandbox checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_sandbox_ini_switches_drive_the_recovered_gates(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_sandbox_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_sandbox_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_sandbox.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary), str(tmp_path)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit sandbox checks passed" in proc.stdout


def _gate_for(module: str) -> str:
    return f"igi_sandbox_module(IGI_SANDBOX_MODULE_{module.upper()})"


def test_every_module_gate_sits_in_the_named_recovered_body() -> None:
    for module, paths in MODULE_NATIVES.items():
        if isinstance(paths, str):
            paths = [paths]
        for relative in paths:
            body = (ROOT / relative).read_text()
            assert _gate_for(module) in body, f"{relative} is missing the {module} gate"


def test_every_scene_gate_sits_in_the_named_recovered_body() -> None:
    for scene, relative in SCENE_NATIVES.items():
        body = (ROOT / relative).read_text()
        assert f"igi_sandbox_scene(IGI_SANDBOX_SCENE_{scene.upper()})" in body, relative


def test_the_gate_table_matches_the_gated_bodies() -> None:
    """The natives the sandbox reports are the ones that actually call the gate."""
    table = (ROOT / "runtime" / "src" / "toolkit_sandbox.c").read_text()
    for module, paths in MODULE_NATIVES.items():
        if isinstance(paths, str):
            paths = [paths]
        for relative in paths:
            native = Path(relative).stem
            assert native in table, f"{native} is gated but not named in the sandbox table"
