"""Game Runtime viewer free camera: the bindings come from the game's config.

The free camera (`runtime/src/viewer_camera.c`) must not carry a key table of
its own: the bindings are what the game's configuration script (`config.qvm`
run through the script VM by `Config_Read`) puts into the player profile, and
the key state is what the game's own `Keyboard_Update`/`Mouse_Update`/
`Controller_Update` path reads.  These portable checks pin the addresses the
module drives to the symbol table and pin the shape of that chain; the live
frame is exercised by `tests/test_viewer_scene_render.py`.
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

# The recovered US retail functions the free camera drives and the names the
# addresses must still resolve to in the symbol table.
CAMERA_FUNCTIONS = {
    "Config_Read": "0x00405850",
    "Config_GetAction": "0x00406280",
    "Config_GetActionCount": "0x004062B0",
    "Config_GetKey": "0x00406240",
    "Config_GetKeyCount": "0x00406270",
    "Profile_GetKeys": "0x004061C0",
    "Profile_GetKeyCount": "0x004061E0",
    "InputPort_Setup": "0x004ED5E0",
    "Keyboard_Update": "0x00490230",
    "Mouse_Update": "0x0048FC20",
    "Controller_Update": "0x00507EC0",
    "HumanCamera_MovementControlInput": "0x00483390",
}

# The game's own action names the viewer camera moves with. They are looked up
# in the game's configuration action table, never bound to a key here.
CAMERA_ACTIONS = (
    "MoveUp",
    "MoveDown",
    "MoveLeft",
    "MoveRight",
    "Jump",
    "Crouch",
    "ToggleWalkRun",
    "ZoomIn",
    "ZoomOut",
)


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


def test_camera_loads_bindings_through_the_game_config_script() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    assert '"LOCAL:config.qsc"' in source, "the camera does not run the game's own config script"
    assert re.search(r"viewer_camera_call\(ADDR_CONFIG_READ,", source), "Config_Read is never called"
    for macro in ("ADDR_CONFIG_GET_ACTION", "ADDR_CONFIG_GET_ACTION_COUNT",
                  "ADDR_PROFILE_GET_KEYS", "ADDR_PROFILE_GET_KEY_COUNT"):
        assert re.search(rf"viewer_camera_call\w*\({macro}", source), f"the camera never calls {macro}"
    assert re.search(r"viewer_camera_call\(ADDR_INPUT_PORT_SETUP,", source), (
        "the camera never installs the profile's bindings in an input port")


def test_camera_actions_are_the_games_own_action_names() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    for action in CAMERA_ACTIONS:
        assert f'"{action}"' in source, f"camera action {action} is not named"


def test_camera_carries_no_key_table_of_its_own() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    # No key-name string literals (KEY_W, MOUSE_BUTTON_1, ...) and no
    # DirectInput scancode table: the keys come from the profile table the
    # config script filled. (Comments may name a key as prose.)
    assert not re.search(r'"KEY_[A-Z_0-9]+"', source), "the camera names a key instead of reading the config"
    assert not re.search(r'"MOUSE_(BUTTON|WHEEL)_', source), "the camera names a mouse button of its own"


def test_camera_reads_key_state_through_the_games_input_path() -> None:
    source = CAMERA_SOURCE.read_text(encoding="utf-8")
    for macro in ("ADDR_KEYBOARD_UPDATE", "ADDR_MOUSE_UPDATE", "ADDR_CONTROLLER_UPDATE"):
        assert re.search(rf"viewer_camera_call\w*\({macro}", source), f"the camera never calls {macro}"
    # The look angles come from the game's own camera control, not from an
    # angle integration written here.
    assert re.search(r"viewer_camera_call\w*\(ADDR_CAMERA_CONTROL_INPUT", source), (
        "the camera does not use the game's own camera look function")


def test_camera_module_is_wired_into_the_model_viewer() -> None:
    model = MODEL_SOURCE.read_text(encoding="utf-8")
    scene = SCENE_SOURCE.read_text(encoding="utf-8")
    header = CAMERA_HEADER.read_text(encoding="utf-8")
    assert "viewer_camera_init(&scene_config" in model, "the viewer never initialises the free camera"
    assert re.search(r"viewer_camera_frame\(\)", scene), "the scene frame never reads the camera input"
    scene_header = (ROOT / "runtime" / "include" / "viewer_scene.h").read_text(encoding="utf-8")
    assert "viewer_scene_camera_move" in scene_header, "the scene exposes no way to move its camera"
    assert "viewer_scene_camera_state" in scene_header, "the scene exposes no way to read its camera"
    assert "viewer_camera_init" in header and "viewer_camera_frame" in header
