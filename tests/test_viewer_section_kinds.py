"""Game Runtime: the section kind selects the presentation, in one place.

`igi1vm.ini` names every runtime's job with `kind`, and the kind alone decides
what the run shows: a model view (free camera, no HUD), the human player view,
the HUD, a sound, a script's asset, the status message, or the game's playable
mode.  These portable checks pin the selection table (`viewer_presentation.c`)
for every kind and prove the viewer consults only that table -- no section can
draw a HUD it did not select.  When a host C compiler is present the selection
function itself is compiled and each kind's flags are compared to the table.
"""
from __future__ import annotations

import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
TABLE_SOURCE = ROOT / "runtime/src/viewer_presentation.c"
TABLE_HEADER = ROOT / "runtime/include/viewer_presentation.h"
VIEWER_SOURCE = ROOT / "runtime/src/viewer.c"
VIEWER_MODEL_SOURCE = ROOT / "runtime/src/viewer_model.c"

FLAGS = (
    "shows_scene",
    "free_camera",
    "player_view",
    "shows_hud",
    "shows_sound",
    "shows_message",
    "runs_script",
    "playable",
)

# What each kind in the ini selects. `None` means the flag must be 0.
EXPECTED = {
    "model": {
        "selection": "VIEWER_KIND_MODEL",
        "shows_scene": 1, "free_camera": 1, "player_view": 0, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "human": {
        "selection": "VIEWER_KIND_HUMAN",
        "shows_scene": 1, "free_camera": 0, "player_view": 1, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "player": {
        "selection": "VIEWER_KIND_HUMAN",
        "shows_scene": 1, "free_camera": 0, "player_view": 1, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "hud": {
        "selection": "VIEWER_KIND_HUD",
        "shows_scene": 0, "free_camera": 0, "player_view": 0, "shows_hud": 1,
        "shows_sound": 0, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "sound": {
        "selection": "VIEWER_KIND_SOUND",
        "shows_scene": 0, "free_camera": 0, "player_view": 0, "shows_hud": 0,
        "shows_sound": 1, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "script": {
        "selection": "VIEWER_KIND_SCRIPT",
        "shows_scene": 1, "free_camera": 1, "player_view": 0, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 0, "runs_script": 1, "playable": 0,
    },
    "status": {
        "selection": "VIEWER_KIND_STATUS",
        "shows_scene": 0, "free_camera": 0, "player_view": 0, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 1, "runs_script": 1, "playable": 0,
    },
    "message": {
        "selection": "VIEWER_KIND_STATUS",
        "shows_scene": 0, "free_camera": 0, "player_view": 0, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 1, "runs_script": 1, "playable": 0,
    },
    "game": {
        "selection": "VIEWER_KIND_GAME",
        "shows_scene": 0, "free_camera": 0, "player_view": 0, "shows_hud": 0,
        "shows_sound": 0, "shows_message": 0, "runs_script": 0, "playable": 1,
    },
}


def _parse_presentation_table() -> dict[str, dict[str, object]]:
    source = TABLE_SOURCE.read_text()
    assert "g_viewer_presentations[] = {" in source, (
        "viewer_presentation.c has no g_viewer_presentations table"
    )
    body = source.split("g_viewer_presentations[] = {", 1)[1].split("};", 1)[0]
    rows: dict[str, dict[str, object]] = {}
    for entry in re.finditer(r"\{([^{}]*)\}", body):
        fields: dict[str, object] = {}
        for name, quoted, bare in re.findall(r'\.(\w+)\s*=\s*(?:"([^"]*)"|([A-Za-z0-9_]+))', entry.group(1)):
            fields[name] = quoted if quoted else bare
        for flag in FLAGS:
            fields[flag] = int(fields.get(flag, 0))
        assert "kind" in fields, f"table row without a kind: {fields}"
        rows[str(fields["kind"])] = fields
    assert rows, "the presentation table is empty"
    return rows


def _if_block(source: str, condition: str) -> str:
    start = source.index(condition)
    depth = 0
    opened = False
    for index in range(start, len(source)):
        if source[index] == "{":
            depth += 1
            opened = True
        elif source[index] == "}":
            depth -= 1
            if opened and depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unterminated block: {condition}")


@pytest.mark.parametrize("kind", sorted(EXPECTED))
def test_each_section_kind_selects_its_presentation(kind: str) -> None:
    rows = _parse_presentation_table()
    assert kind in rows, f"the presentation table has no row for kind = {kind}"
    row = rows[kind]
    for field, expected in EXPECTED[kind].items():
        assert row[field] == expected, (
            f"kind = {kind}: {field} is {row[field]!r}, expected {expected!r}"
        )


def test_the_table_has_a_row_for_every_expected_kind_and_no_hud_outside_hud() -> None:
    rows = _parse_presentation_table()
    for kind in EXPECTED:
        assert kind in rows, f"missing presentation row: {kind}"
    hud_kinds = [kind for kind, row in rows.items() if row["shows_hud"]]
    assert hud_kinds == ["hud"], f"only the hud kind may select the HUD, got {hud_kinds}"


def test_an_empty_or_unknown_kind_falls_back_to_the_model_presentation() -> None:
    rows = _parse_presentation_table()
    source = TABLE_SOURCE.read_text()
    first_kind = next(iter(rows))
    assert first_kind == "model", "the model presentation must stay the fallback (index 0)"
    function = source.split("viewer_presentation_for_kind", 1)[1]
    assert "return &g_viewer_presentations[0];" in function, (
        "an unknown kind must select the model presentation, not a NULL or unset one"
    )


def test_the_viewer_resolves_the_kind_once_through_the_table() -> None:
    viewer = VIEWER_SOURCE.read_text()
    assert 'viewer_presentation_for_kind(section ? section->kind : "")' in viewer, (
        "viewer_config must resolve the section kind through viewer_presentation_for_kind"
    )
    assert "strcmp(section->kind" not in viewer, (
        "viewer.c still branches on the kind itself; the mapping belongs in the table"
    )
    assert "g_viewer.presentation->shows_hud" in viewer
    assert "g_viewer.presentation->shows_scene" in viewer
    assert "g_viewer.presentation->shows_sound" in viewer
    assert "g_viewer.presentation->shows_message" in viewer
    assert "g_viewer.presentation->runs_script" in viewer


def test_a_model_section_never_receives_the_hud_fields() -> None:
    viewer = VIEWER_SOURCE.read_text()
    hud_block = _if_block(viewer, "if (g_viewer.presentation->shows_hud) {")
    for field in ("section->hud_weapon", "section->hud_ammo", "section->hud_mag", "section->hud_health"):
        assert field in hud_block, f"{field} is not filled by the HUD presentation"
        assert viewer.count(field) == 1, f"{field} is filled outside the HUD presentation"
    scene_block = _if_block(viewer, "if (g_viewer.presentation->shows_scene) {")
    for field in ("section->asset", "section->model_dir", "section->model_file"):
        assert field in scene_block


def test_the_run_gates_every_feature_on_the_presentation() -> None:
    viewer = VIEWER_SOURCE.read_text()
    for pattern in (
        r"if \(presentation->shows_hud\)\s+viewer_hud_start\(\);",
        r"if \(presentation->shows_hud\)\s+viewer_hud_frame\(\);",
        r"if \(presentation->shows_scene\)\s+viewer_model_frame\(\);",
        r"if \(presentation->runs_script && config->script && config->script\[0\]\)",
    ):
        assert re.search(pattern, viewer), f"viewer.c does not gate on the presentation: {pattern}"
    assert viewer.count("viewer_hud_start();") == 1
    assert viewer.count("viewer_hud_frame();") == 1


def test_the_game_kind_hands_the_run_back_to_the_game() -> None:
    viewer = VIEWER_SOURCE.read_text()
    block = _if_block(viewer, "if (presentation->playable) {")
    assert "return 0;" in block, "kind = game must let the game's own Game_Start run"
    assert viewer.index("if (presentation->playable) {") < viewer.index("for (int frame = 0;")


def test_the_camera_follows_the_presentation_not_the_kind() -> None:
    model = VIEWER_MODEL_SOURCE.read_text()
    assert "config->presentation->free_camera" in model
    assert "viewer_camera_init(&scene_config);" in model
    assert model.index("if (config->presentation->free_camera)") < model.index(
        "viewer_camera_init(&scene_config);"
    )


_DRIVER = r"""
#include "viewer_presentation.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    for (int index = 1; index < argc; index++) {
        const ViewerPresentation *presentation = viewer_presentation_for_kind(argv[index]);
        printf("%s %s %d %d %d %d %d %d %d %d\n", argv[index], presentation->kind,
               presentation->shows_scene, presentation->free_camera,
               presentation->player_view, presentation->shows_hud, presentation->shows_sound,
               presentation->shows_message, presentation->runs_script, presentation->playable);
    }
    return 0;
}
"""


def test_the_selection_function_executes_each_kind(tmp_path: Path) -> None:
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if compiler is None:
        pytest.skip("no host C compiler available")
    driver = tmp_path / "select_driver.c"
    driver.write_text(_DRIVER)
    binary = tmp_path / "select_driver"
    built = subprocess.run(
        [compiler, "-std=c11", "-I", str(ROOT / "runtime/include"), str(driver),
         str(TABLE_SOURCE), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert built.returncode == 0, built.stderr
    kinds = sorted(EXPECTED) + ["no-such-kind"]
    result = subprocess.run([str(binary)] + kinds, capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    lines = result.stdout.strip().splitlines()
    assert len(lines) == len(kinds)
    for kind, line in zip(kinds, lines):
        fields = line.split()
        assert fields[0] == kind
        selected = fields[1] if kind in EXPECTED else "model"
        assert fields[1] == selected, f"kind {kind} selected {fields[1]}, expected {selected}"
        if kind in EXPECTED:
            flags = [int(value) for value in fields[2:]]
            expected = [EXPECTED[kind][flag] for flag in FLAGS]
            assert flags == expected, f"kind {kind}: compiled flags {flags}, expected {expected}"
        else:
            assert fields[2:] == ["1", "1", "0", "0", "0", "0", "1", "0"]
