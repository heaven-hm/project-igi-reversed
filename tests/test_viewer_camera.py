"""Game Runtime viewer camera look: the game's own config, input and look code.

The camera look (`runtime/src/viewer_camera.c`) must not carry a key table, an
input layer or a look formula of its own: the profile comes from the game's
configuration script (`config.qvm` run through the script VM by `Config_Read`),
the input state from the game's `Keyboard_Update`/`Mouse_Update`/
`Controller_Update` path, and the yaw/pitch from the game's own
`HumanCamera_MovementControlInput`. These portable checks pin the addresses the
module drives to the symbol table and pin that chain; the live frame is
exercised by `tests/test_viewer_scene_render.py`.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CAMERA_SOURCE = ROOT / "runtime" / "src" / "viewer_camera.c"
CAMERA_HEADER = ROOT / "runtime" / "include" / "viewer_camera.h"
SCENE_SOURCE = ROOT / "runtime" / "src" / "viewer_scene.c"
MODEL_SOURCE = ROOT / "runtime" / "src" / "viewer_model.c"
SYMBOLS = ROOT / "symbols" / "symbols.tsv"

# The recovered US retail functions the camera look drives and the names the
# addresses must still resolve to in the symbol table.
CAMERA_FUNCTIONS = {
    "Config_Read": "0x00405850",
    "Profile_GetKeys": "0x004061C0",
    "Profile_GetKeyCount": "0x004061E0",
    "InputPort_Setup": "0x004ED5E0",
    "Keyboard_Update": "0x00490230",
    "Mouse_Update": "0x0048FC20",
    "Controller_Update": "0x00507EC0",
    "HumanCamera_MovementControlInput": "0x00483390",
}

# The game's movement path needs a level, so the viewer camera does not move:
# no move action is named or applied here.
MOVEMENT_ACTIONS = ("MoveUp", "MoveDown", "MoveLeft", "MoveRight", "Jump", "Crouch", "ZoomIn", "ZoomOut")


def _symbol_addresses() -> dict[str, str]:
    table: dict[str, str] = {}
    for line in SYMBOLS.read_text(encoding="utf-8").splitlines()[1:]:
        fields = line.split("\t")
        if len(fields) >= 2:
            table.setdefault(fields[1], "0x" + fields[0])
    return table


def test_camera_addresses_match_symbol_table() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    table = _symbol_addresses()
    for name, address in CAMERA_FUNCTIONS.items():
        assert address in source, f"{name} ({address}) is not referenced by the camera module"
        assert table.get(name) == address, (
            f"{name} is {table.get(name)} in symbols.tsv, the camera uses {address}")


def test_camera_reads_the_profile_through_the_game_config_script() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    assert '"LOCAL:config.qsc"' in source, "the camera does not run the game's own config script"
    for macro in ("ADDR_CONFIG_READ", "ADDR_PROFILE_GET_KEYS", "ADDR_PROFILE_GET_KEY_COUNT",
                  "ADDR_INPUT_PORT_SETUP"):
        assert re.search(rf"viewer_camera_call\w*\({macro}", source), f"the camera never calls {macro}"


def test_camera_reads_key_state_through_the_games_input_path() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    for macro in ("ADDR_KEYBOARD_UPDATE", "ADDR_MOUSE_UPDATE", "ADDR_CONTROLLER_UPDATE"):
        assert re.search(rf"viewer_camera_call\w*\({macro}", source), f"the camera never calls {macro}"


def test_camera_look_is_the_games_own_camera_control() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    assert re.search(r"viewer_camera_call\w*\(ADDR_CAMERA_CONTROL_INPUT", source), (
        "the camera does not use the game's own camera look function")
    # The look angles are read back from the game's record, not integrated here.
    assert "CAMERA_LOOK_YAW" in source and "CAMERA_LOOK_PITCH" in source


def test_camera_carries_no_key_table_or_input_layer_of_its_own() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    assert not re.search(r'"KEY_[A-Z_0-9]+"', source), "the camera names a key instead of reading the config"
    assert not re.search(r'"MOUSE_(BUTTON|WHEEL)_', source), "the camera names a mouse button of its own"
    assert "SDL_" not in source, "the camera reads the window layer directly instead of the game's input path"


def test_camera_does_not_move_the_camera_by_itself() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    for action in MOVEMENT_ACTIONS:
        assert f'"{action}"' not in source, (
            f"the camera applies the {action} action itself; the game's movement needs a level")
    # The movement gap is documented where the module describes itself.
    assert "gap" in CAMERA_HEADER.read_text(encoding="utf-8").lower(), (
        "viewer_camera.h does not report the movement gap")


def test_camera_module_is_wired_into_the_model_viewer() -> None:
    model = MODEL_SOURCE.read_text(encoding="utf-8")
    scene = SCENE_SOURCE.read_text(encoding="utf-8")
    scene_header = (ROOT / "runtime" / "include" / "viewer_scene.h").read_text(encoding="utf-8")
    assert "viewer_camera_init(&scene_config" in model, "the viewer never initialises the camera look"
    assert re.search(r"viewer_camera_frame\(\)", scene), "the scene frame never reads the camera input"
    assert "viewer_scene_camera_move" in scene_header, "the scene exposes no way to move its camera"
    assert "viewer_scene_camera_state" in scene_header, "the scene exposes no way to read its camera"
