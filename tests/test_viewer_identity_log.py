"""Game Runtime viewer: the startup identity line.

The first line a run prints says what it will show and where that identity came
from: the section and kind, the asset / weapon id (and the model container or
script file it names), and the ini file or command line that supplied it.  A
kind that silently falls back to the model default is called out in the same
line, so a typo'd `kind` or a missing section block is visible immediately.

The portable checks compile the real identity formatter against the real ini
reader (no retail executable, no window): an ini section is loaded from a file
and the line must name what the file supplied.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
VIEWER_SOURCE = ROOT / "runtime/src/viewer.c"

_DRIVER = r"""
#include "runtime_vm.h"
#include "viewer_presentation.h"
#include "viewer_identity.h"
#include "viewer.h"
#include <stdio.h>
#include <string.h>

static int emit(const char *ini_path, const char *name, int from_ini)
{
    const RtVmSection *section = rt_vm_section();
    if (!section)
        return 1;
    ViewerConfig config;
    memset(&config, 0, sizeof config);
    config.presentation = viewer_presentation_for_kind(section->kind);
    config.kind = config.presentation->selection;
    config.section = section->name;
    config.ini_path = rt_vm_ini_path();
    config.kind_text = section->kind;
    config.kind_defaulted = !viewer_presentation_known(section->kind);
    config.section_from_ini = from_ini;
    config.model = section->asset;
    config.model_dir = section->model_dir;
    config.model_file = section->model_file;
    config.human = config.presentation->selection == VIEWER_KIND_HUMAN;
    config.human_view_third = strcmp(section->human_view, "first") != 0;
    config.human_anim = section->human_anim;
    config.hud_weapon = section->hud_weapon;
    config.hud_ammo = section->hud_ammo;
    config.hud_mag = section->hud_mag;
    config.hud_health = section->hud_health;
    config.sound = section->asset;
    config.message = section->asset;
    config.script = section->script;
    config.level = section->level;
    config.capture = section->capture;
    config.frames = 30;
    char line[1024];
    viewer_identity_line(&config, line, sizeof line);
    printf("%s\n", line);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 4)
        return 2;
    const char *ini_path = argv[1];
    const char *name = argv[2];
    if (strcmp(argv[3], "ini") == 0) {
        if (rt_vm_load_file(ini_path, name) != 0)
            return 1;
        return emit(ini_path, name, 1);
    }
    if (strcmp(argv[3], "cli") == 0) {
        if (rt_vm_load_file(ini_path, name) == 0)
            return 1;
        rt_vm_select(name, "model", name);
        return emit(ini_path, name, 0);
    }
    return 2;
}
"""


@pytest.fixture(scope="module")
def identity_binary(tmp_path_factory: pytest.TempPathFactory) -> Path:
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if compiler is None:
        pytest.skip("no host C compiler available")
    directory = tmp_path_factory.mktemp("viewer-identity")
    driver = directory / "identity_driver.c"
    driver.write_text(_DRIVER)
    binary = directory / "identity_driver"
    built = subprocess.run(
        [compiler, "-std=c11", "-I", str(ROOT / "runtime/include"), str(driver),
         str(ROOT / "runtime/src/runtime_vm.c"),
         str(ROOT / "runtime/src/viewer_presentation.c"),
         str(ROOT / "runtime/src/viewer_identity.c"), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert built.returncode == 0, built.stderr
    return binary


def _run(binary: Path, ini: Path, name: str, mode: str) -> str:
    result = subprocess.run([str(binary), str(ini), name, mode],
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr or result.stdout
    line = result.stdout.strip()
    assert "\n" not in line, f"the identity is not one line: {line!r}"
    return line


def test_the_line_names_the_file_supplied_section_kind_and_weapon(
    identity_binary: Path, tmp_path: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        "[hud]\n"
        "kind = hud\n"
        "weapon = 4\n"
        "ammo = 30\n"
        "mag = 120\n"
        "health = 55\n"
    )
    line = _run(identity_binary, ini, "hud", "ini")
    assert "viewer: section [hud]" in line
    assert "kind hud -> HUD view" in line
    assert "weapon '4' ammo 30 mag 120 health 55" in line
    assert f"identity from {ini} [hud]" in line


def test_the_line_names_the_file_supplied_model_source_files(
    identity_binary: Path, tmp_path: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        "[map]\n"
        "kind = model\n"
        "asset = mapcomputer\n"
        "model_dir = LOCAL:MISSIONS/location0/COMMON/\n"
        "model_file = location0\n"
    )
    line = _run(identity_binary, ini, "map", "ini")
    assert "kind model -> 3D view" in line
    assert "model 'mapcomputer' dir 'LOCAL:MISSIONS/location0/COMMON/' file 'location0'" in line
    assert f"identity from {ini} [map]" in line


def test_the_line_names_the_script_file_and_the_playable_level(
    identity_binary: Path, tmp_path: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        "[scripted]\n"
        "kind = script\n"
        "asset = mapcomputer\n"
        "script = edits/weapon.qvm\n"
        "\n"
        "[level3]\n"
        "kind = game\n"
        "level = 3\n"
    )
    scripted = _run(identity_binary, ini, "scripted", "ini")
    assert "script 'edits/weapon.qvm'" in scripted
    playable = _run(identity_binary, ini, "level3", "ini")
    assert "kind game -> playable mode" in playable
    assert "level 3" in playable
    assert f"identity from {ini} [level3]" in playable


def test_a_missing_or_unknown_kind_is_reported_as_the_default(
    identity_binary: Path, tmp_path: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        "[mystery]\n"
        "asset = ghost\n"
        "\n"
        "[typo]\n"
        "kind = hudx\n"
        "asset = ghost\n"
    )
    missing = _run(identity_binary, ini, "mystery", "ini")
    assert "kind model -> 3D view (default: the section names no kind)" in missing
    assert "model 'ghost'" in missing
    assert f"identity from {ini} [mystery]" in missing
    unknown = _run(identity_binary, ini, "typo", "ini")
    assert "kind model -> 3D view (default: section kind 'hudx' is unknown)" in unknown


def test_a_section_without_an_ini_block_names_the_command_line(
    identity_binary: Path, tmp_path: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[hud]\nkind = hud\nweapon = 4\n")
    line = _run(identity_binary, ini, "missing", "cli")
    assert "viewer: section [missing]" in line
    assert "identity from command line --viewer missing" in line
    assert f"(no [missing] block in {ini})" in line
    assert "model 'missing'" in line


def test_the_viewer_prints_the_identity_line_before_anything_else() -> None:
    viewer = VIEWER_SOURCE.read_text()
    assert "viewer_identity_line(config, identity_line, sizeof(identity_line));" in viewer
    start = viewer.index("int rt_viewer_game_start")
    body = viewer[start:]
    assert body.index("viewer_identity_line(") < body.index("if (presentation->playable) {")
    assert body.index("viewer_identity_line(") < body.index("Modules_Open")
    for field in ("g_viewer.kind_text", "g_viewer.kind_defaulted",
                  "g_viewer.section_from_ini"):
        assert field in viewer, f"viewer_config does not record {field}"
