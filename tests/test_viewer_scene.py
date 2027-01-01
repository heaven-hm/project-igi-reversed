"""Game Runtime viewer scene: world, auto-framed camera, viewport, clear colour and light.

The scene module (`runtime/src/viewer_scene.c`) drives recovered US retail
functions by address.  These portable checks pin those addresses to the symbol
table and pin the `[viewer]` keys the module reads to the ones its header
documents, so neither can drift without the test speaking.  The live frame is
exercised by the viewer tests and the verification harness.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCENE_SOURCE = ROOT / "runtime" / "src" / "viewer_scene.c"
SCENE_HEADER = ROOT / "runtime" / "include" / "viewer_scene.h"
SYMBOLS = ROOT / "symbols" / "symbols.tsv"

# The recovered US retail functions the scene chain drives, and the names the
# addresses must still resolve to in the symbol table.
SCENE_FUNCTIONS = {
    "World_New": "0x004C5B20",
    "Camera_Init": "0x004D9950",
    "Camera_Set": "0x004D9870",
    "Viewport_New": "0x004E8110",
    "TerraDrawTask_New": "0x004E8370",
    "ViewportQTask_DrawHandler": "0x004E7E30",
    "Display_NextFrame": "0x00491D00",
    "Display_EndFrame": "0x00491D20",
    "Display_SetClearColor": "0x00491E70",
    "Screen_GetFrame": "0x004E75A0",
    "Light_Add": "0x004DAA60",
}

# `[viewer]` keys the scene module reads and the header documents.
SCENE_INI_KEYS = (
    "camera_pos",
    "camera_target",
    "camera_fov",
    "auto_frame",
    "clear_color",
    "light_dir",
    "light_color",
    "light",
    "input",
    "move_speed",
    "turn_speed",
    "fast_scale",
    "zoom_step",
)


def _symbol_addresses() -> dict[str, str]:
    table: dict[str, str] = {}
    for line in SYMBOLS.read_text(encoding="utf-8").splitlines()[1:]:
        fields = line.split("\t")
        if len(fields) >= 2:
            table.setdefault(fields[1], "0x" + fields[0])
    return table


def test_scene_addresses_match_symbol_table() -> None:
    source = SCENE_SOURCE.read_text(encoding="utf-8")
    table = _symbol_addresses()
    for name, address in SCENE_FUNCTIONS.items():
        assert address in source, f"{name} ({address}) is not referenced by the scene module"
        assert table.get(name) == address, f"{name} is {table.get(name)} in symbols.tsv, scene uses {address}"


def test_scene_chains_the_four_scene_builders() -> None:
    source = SCENE_SOURCE.read_text(encoding="utf-8")
    for macro in ("ADDR_WORLD_NEW", "ADDR_CAMERA_INIT", "ADDR_VIEWPORT_NEW", "ADDR_TERRA_DRAW_TASK_NEW"):
        assert re.search(rf"#define {macro}\s+0x[0-9A-Fa-f]{{8}}u", source), macro
    # Each builder is called through the guest-call helper somewhere in the module.
    for macro in ("ADDR_WORLD_NEW", "ADDR_CAMERA_INIT", "ADDR_VIEWPORT_NEW", "ADDR_TERRA_DRAW_TASK_NEW"):
        assert re.search(rf"viewer_scene_call\w*\({macro}", source), f"the scene module never calls {macro}"


def test_scene_ini_keys_are_all_read_and_documented() -> None:
    source = SCENE_SOURCE.read_text(encoding="utf-8")
    header = SCENE_HEADER.read_text(encoding="utf-8")
    for key in SCENE_INI_KEYS:
        assert f'"{key}"' in source, f"[viewer] key {key} is not read by viewer_scene_load_config"
        assert key in header, f"[viewer] key {key} is not documented in viewer_scene.h"


def test_scene_defaults_keep_the_model_lit_and_framed() -> None:
    source = SCENE_SOURCE.read_text(encoding="utf-8")
    defaults = source.split("void viewer_scene_defaults(")[1].split("static char *viewer_scene_trim")[0]
    # auto-framing on, a non-zero field of view, a non-black clear colour and the light on
    assert "->auto_frame = 1;" in defaults
    assert "->camera_fov = 45.0f;" in defaults
    assert "->light = 1;" in defaults
    clear = re.search(r"->clear_color\[0\] = (\d+);", defaults)
    assert clear and int(clear.group(1)) > 0, "default clear colour is black"
