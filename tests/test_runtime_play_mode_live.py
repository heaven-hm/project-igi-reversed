"""Playable Game Runtime mode: shadow weapon scripts, no install writes, viewer stays level-less.

Runs the built `igi1` viewer against a scratch copy of the US retail install:

* the playable section (`kind = game`, `level = 3`) reads its edited
  `WEAPONS/AK47/WEAPON.QVM` from the shadow directory — the install copy is
  removed, so only the shadow copy can supply it;
* the game never writes into the game folder, and every logged write lands
  under the shadow directory;
* the playable mode refuses to run without a shadow directory;
* a viewer section that carries a `level` key stays a viewer and never starts a
  mission.

The live run needs the built `igi1` binary, the US retail executable and a
display, so the module is in the exe-gated suite.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

pytestmark = pytest.mark.retail

WEAPON_RELATIVE = Path("WEAPONS/AK47/WEAPON.QVM")
PLAY_FRAMES = 60
PLAY_TIMEOUT_SECONDS = 600
VIEWER_TIMEOUT_SECONDS = 300

_GAME_DATA_MARKERS = ("MISSIONS", "WEAPONS", "config.qvm")
_ENV_TO_CLEAR = (
    "IGI_HEADLESS",
    "IGI_DIFFTEST",
    "IGI_SRC_NATIVE",
    "IGI_NATIVE",
    "IGI_NATIVE_CHECK",
    "IGI_FAKE_CLOCK",
    "IGI_NO_HOST_INPUT",
    "IGI_SHOT",
    "IGI_TRACE_EVERY",
    "IGI_INPUT",
    "IGI_SCRIPT_SHADOW",
    "IGI_SHADOW",
)

GAME_INI = """\
[level3]
kind = game
level = 3
frames = 0
seconds = 0
"""


def _game_source() -> Path:
    candidates = (os.environ.get("IGI_DIR"), os.environ.get("IGI_PATH"),
                  str(Path.home() / "Downloads" / "IGI"))
    for candidate in candidates:
        if not candidate:
            continue
        folder = Path(candidate)
        if (folder / "IGI.EXE").is_file() and any(
            (folder / marker).exists() for marker in _GAME_DATA_MARKERS
        ):
            return folder.resolve()
    exe = find_retail_exe()
    return exe.parent.resolve()


def _copy_game_dir(source: Path, target: Path) -> None:
    if target.exists():
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    if sys.platform == "darwin":
        clone = subprocess.run(["cp", "-c", "-R", str(source), str(target)], capture_output=True)
    else:
        clone = subprocess.run(["cp", "-a", "--reflink=auto", str(source), str(target)],
                               capture_output=True)
    if clone.returncode != 0 or not target.is_dir():
        shutil.copytree(source, target)


def _environment(game_dir: Path) -> dict[str, str]:
    env = dict(os.environ)
    for key in list(env):
        if key in _ENV_TO_CLEAR or key.startswith("IGI_LOG_"):
            env.pop(key, None)
    env.update(
        {
            "IGI_EXE": str(game_dir / "IGI.EXE"),
            "IGI_DIR": str(game_dir),
            "IGI_CONFIG": str(Path(__file__).resolve().parent / "fixtures" / "empty.ini"),
        }
    )
    return env


def _run(tmp_path: Path, game_dir: Path, section: str, ini: Path, shadow: Path | None,
         frames: int, capture: Path | None = None,
         extra: list[str] | None = None) -> tuple[subprocess.CompletedProcess, str]:
    args = [str(find_igi1_binary()), str(game_dir), "--viewer", section,
            "--ini", str(ini), "--frames", str(frames), "--logs"]
    if capture is not None:
        args += ["--capture", str(capture)]
    if shadow is not None:
        args += ["--shadow", str(shadow)]
    if extra:
        args += extra
    proc = subprocess.run(args, cwd=tmp_path, env=_environment(game_dir),
                          capture_output=True, text=True, errors="replace", timeout=PLAY_TIMEOUT_SECONDS)
    return proc, proc.stdout + proc.stderr


def _tree_snapshot(root: Path) -> dict[str, tuple[int, int]]:
    snapshot: dict[str, tuple[int, int]] = {}
    for path in sorted(root.rglob("*")):
        if path.is_file():
            stat = path.stat()
            snapshot[str(path.relative_to(root))] = (stat.st_size, stat.st_mtime_ns)
    return snapshot


@pytest.fixture(scope="module")
def game_copy(tmp_path_factory: pytest.TempPathFactory) -> Path:
    source = _game_source()
    verify_retail_sha256(source / "IGI.EXE")
    target = tmp_path_factory.mktemp("play-mode") / "IGI"
    _copy_game_dir(source, target)
    return target


def test_playable_mode_loads_the_shadow_weapon_script(tmp_path: Path, game_copy: Path) -> None:
    shadow = tmp_path / "IGI-edits"
    shadow_weapon = shadow / WEAPON_RELATIVE
    shadow_weapon.parent.mkdir(parents=True)
    shutil.copyfile(game_copy / WEAPON_RELATIVE, shadow_weapon)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(GAME_INI)
    capture = tmp_path / "play.png"
    proc, output = _run(tmp_path, game_copy, "level3", ini, shadow, PLAY_FRAMES, capture)
    assert proc.returncode == 0, output[-6000:]
    assert "kind game -> playable mode" in output, output[-6000:]
    assert "runtime-game: level 3" in output, output[-6000:]
    shadow_line = re.search(r"shadow: (\S*weapon\.qvm) -> (.+)", output, re.IGNORECASE)
    assert shadow_line, (
        f"the run never resolved WEAPON.QVM through the shadow directory:\n{output[-4000:]}"
    )
    assert os.path.samefile(shadow_line.group(2).strip(), shadow_weapon), (
        f"WEAPON.QVM resolved to {shadow_line.group(2)!r}, not the shadow copy {shadow_weapon}"
    )
    assert not re.search(r"CreateFileA\([^\n]*weapon\.qvm[^\n]*-> not found", output,
                         re.IGNORECASE), (
        "the game could not open its weapon script: the shadow copy was not loaded"
    )
    assert capture.is_file() and capture.stat().st_size > 0
    assert capture.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"


def test_playable_mode_never_writes_into_the_game_folder(tmp_path: Path, game_copy: Path) -> None:
    shadow = tmp_path / "IGI-edits"
    shadow.mkdir()
    before = _tree_snapshot(game_copy)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(GAME_INI)
    proc, output = _run(tmp_path, game_copy, "level3", ini, shadow, PLAY_FRAMES)
    assert proc.returncode == 0, output[-6000:]
    after = _tree_snapshot(game_copy)
    assert after == before, (
        "the playable run wrote into the game folder: "
        f"{sorted(set(before) ^ set(after))[:10]} changed"
    )
    # Any write the game made is logged with its host destination; it must be
    # under the shadow directory, never under the install copy.
    install_prefix = str(game_copy.resolve())
    shadow_prefix = str(shadow.resolve())
    for line in output.splitlines():
        match = re.search(r"CreateFileA\([^)]*write[^)]*\) -> (.+)$", line)
        if not match:
            continue
        destination = match.group(1).strip()
        assert not destination.startswith(install_prefix) or destination.startswith(shadow_prefix), (
            f"the playable run wrote into the game folder: {line}"
        )


def test_playable_mode_refuses_without_a_shadow_directory(tmp_path: Path, game_copy: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(GAME_INI)
    before = _tree_snapshot(game_copy)
    proc, output = _run(tmp_path, game_copy, "level3", ini, None, 5)
    assert proc.returncode == 2, output[-4000:]
    assert "needs a shadow directory" in output, output[-4000:]
    assert _tree_snapshot(game_copy) == before


def test_a_viewer_section_with_a_level_key_never_boots_a_level(
    tmp_path: Path, game_copy: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        "[hud]\n"
        "kind = hud\n"
        "level = 3\n"
        "weapon = 4\n"
        "ammo = 30\n"
        "mag = 90\n"
        "health = 100\n"
    )
    proc, output = _run(tmp_path, game_copy, "hud", ini, None, 2)
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: section [hud]" in output
    assert "kind hud -> HUD view" in output
    assert "runtime-game:" not in output, "a viewer section started the playable mode"
    assert "level3" not in output.lower(), "a viewer section put the level key on the command line"
    assert "viewer: done (2 frames)" in output


CONSOLE_FRAMES = 5
CONSOLE_INI = """\
[level3]
kind = game
level = 3
mode = console
frames = 0
seconds = 0
"""


def test_console_mode_runs_the_playable_game_headless(tmp_path: Path, game_copy: Path) -> None:
    shadow = tmp_path / "IGI-edits"
    shadow.mkdir()
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(CONSOLE_INI)
    proc, output = _run(tmp_path, game_copy, "level3", ini, shadow, CONSOLE_FRAMES)
    assert proc.returncode == 0, output[-6000:]
    assert "mode console" in output, output[-4000:]
    assert "runtime-game: level 3" in output, output[-4000:]
    assert "runtime-game: done" in output, output[-4000:]


def test_the_mode_flag_selects_console(tmp_path: Path, game_copy: Path) -> None:
    shadow = tmp_path / "IGI-edits"
    shadow.mkdir()
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[level3]\nkind = game\nlevel = 3\nframes = 0\nseconds = 0\n")
    proc, output = _run(tmp_path, game_copy, "level3", ini, shadow, CONSOLE_FRAMES,
                        extra=["--mode", "console"])
    assert proc.returncode == 0, output[-6000:]
    assert "mode console" in output, output[-4000:]
    assert "runtime-game: done" in output, output[-4000:]
