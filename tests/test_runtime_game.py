"""Game Runtime playable mode (`kind = game`) and the presentation selector.

A `kind = game` section is the real game: its `level = <n>` goes onto the guest
command line as the retail `levelN` token, which Game_Init parses into the
mission id and turns the intro off, so Game_Start requests the level and the
game's own flow runs it — the game's own 30 fps loop, its own input and its own
HUD.  The run needs a shadow directory: the edited files the person wrote are
the ones the game loads and the game's own writes land there, never in the
install.

The other section kinds stay level-less and the runtime picks their view from
the kind (`model`, `hud`, `human`, `sound`, `status`, `script`).
"""
from __future__ import annotations

import os
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

# Needs the built igi1 (the live case also the US retail install), so the module
# belongs to the exe-gated suite rather than the portable one.
pytestmark = pytest.mark.retail

_GAME_DATA_MARKERS = ("MISSIONS", "WEAPONS", "config.qvm")


def _game_source() -> Path:
    candidates = (os.environ.get("IGI_DIR"), os.environ.get("IGI_PATH"),
                  str(Path.home() / "Downloads" / "IGI"))
    for candidate in candidates:
        if not candidate:
            continue
        folder = Path(candidate)
        if (folder / "IGI.EXE").is_file() and any((folder / marker).exists() for marker in _GAME_DATA_MARKERS):
            return folder.resolve()
    raise FileNotFoundError("no US retail game folder (IGI.EXE with its data files) was found")


def _copy_game_dir(source: Path, target: Path) -> None:
    if target.exists():
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    if sys.platform == "darwin":
        clone = subprocess.run(["cp", "-c", "-R", str(source), str(target)], capture_output=True)
    else:
        clone = subprocess.run(["cp", "-a", "--reflink=auto", str(source), str(target)], capture_output=True)
    if clone.returncode != 0 or not target.is_dir():
        shutil.copytree(source, target)


def _write_ini(path: Path, body: str) -> None:
    path.write_text(body)


def _env(game_dir: Path) -> dict:
    env = dict(os.environ)
    env["IGI_EXE"] = str(game_dir / "IGI.EXE")
    env["IGI_DIR"] = str(game_dir)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    for key in ("IGI_SCRIPT_SHADOW", "IGI_SHADOW", "IGI_HEADLESS", "IGI_BENCH", "IGI_INPUT"):
        env.pop(key, None)
    return env


def _run_play(tmp_path: Path, game_dir: Path, ini: Path, shadow: Path | None,
              frames: int = 60, timeout: int = 600):
    # Console mode: the same playable run with no UI window (shell, CI and a
    # person's desktop alike), so the test never opens a game window.
    args = [str(find_igi1_binary()), str(game_dir), "--viewer", "level3", "--ini", str(ini),
            "--mode", "console", "--frames", str(frames),
            "--capture", str(tmp_path / "play.png"), "--logs"]
    if shadow is not None:
        args += ["--shadow", str(shadow)]
    proc = subprocess.run(args, cwd=tmp_path, env=_env(game_dir), capture_output=True, text=True,
                          timeout=timeout)
    return proc, proc.stdout + proc.stderr


GAME_INI = """\
[level3]
kind = game
level = 3
frames = 0
seconds = 0
"""


def test_runtime_list_shows_the_game_sections_level(tmp_path: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, GAME_INI)
    proc = subprocess.run([str(find_igi1_binary()), "runtime", "list", "--ini", str(ini)],
                          cwd=tmp_path, capture_output=True, text=True, timeout=30)
    assert proc.returncode == 0, proc.stderr
    assert "kind=game" in proc.stdout
    assert "level=3" in proc.stdout


def test_a_game_section_without_a_level_is_refused(tmp_path: Path) -> None:
    game_dir = _game_source()
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, "[level3]\nkind = game\n")
    shadow = tmp_path / "edits"
    shadow.mkdir()
    proc, output = _run_play(tmp_path, game_dir, ini, shadow, frames=5)
    assert proc.returncode == 2, output[-4000:]
    assert "names no mission: add 'level = <n>'" in output


def test_a_game_section_needs_a_shadow_directory(tmp_path: Path) -> None:
    game_dir = _game_source()
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, GAME_INI)
    proc, output = _run_play(tmp_path, game_dir, ini, None, frames=5)
    assert proc.returncode == 2, output[-4000:]
    assert "needs a shadow directory" in output


def test_the_viewer_sections_stay_level_less_and_log_their_presentation(tmp_path: Path) -> None:
    game_dir = _game_source()
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, "[hud]\nkind = hud\nweapon = ak47\nammo = 30\nmag = 90\nhealth = 100\n")
    proc = subprocess.run(
        [str(find_igi1_binary()), str(game_dir), "--viewer", "hud", "--ini", str(ini),
         "--frames", "2", "--logs"],
        cwd=tmp_path, env=_env(game_dir), capture_output=True, text=True, timeout=300)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert "kind hud -> HUD view" in output
    assert "runtime-game:" not in output


@pytest.fixture(scope="module")
def game_copy(tmp_path_factory: pytest.TempPathFactory) -> Path:
    source = _game_source()
    verify_retail_sha256(source / "IGI.EXE")
    target = tmp_path_factory.mktemp("play-mode") / "IGI"
    _copy_game_dir(source, target)
    return target


def test_the_playable_mode_boots_the_level_in_the_games_own_loop(tmp_path: Path, game_copy: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, GAME_INI)
    shadow = tmp_path / "edits"
    weapon = shadow / "WEAPONS" / "AK47" / "WEAPON.QVM"
    weapon.parent.mkdir(parents=True)
    shutil.copyfile(game_copy / "WEAPONS" / "AK47" / "WEAPON.QVM", weapon)
    install_config = game_copy / "config.qvm"
    install_before = install_config.stat().st_mtime_ns
    proc, output = _run_play(tmp_path, game_copy, ini, shadow, frames=60)
    assert proc.returncode == 0, output[-6000:]
    assert "viewer: section [level3]" in output
    assert "kind game -> playable mode" in output
    assert "runtime-game: level 3" in output
    # The edited file in the shadow directory is the one the game loaded.
    assert "shadow: " in output and "weapon.qvm" in output.lower()
    assert "runtime-game: done - " in output
    capture = tmp_path / "play.png"
    assert capture.is_file() and capture.stat().st_size > 0
    header = capture.read_bytes()[:24]
    assert header[:8] == b"\x89PNG\r\n\x1a\n"
    width, height = struct.unpack(">II", header[16:24])
    assert width > 0 and height > 0
    # The game's own writes stayed out of the install: the shadow took them.
    assert install_config.stat().st_mtime_ns == install_before


def test_a_playable_run_ignores_the_sections_frame_budget(tmp_path: Path, game_copy: Path) -> None:
    """A section's frames/seconds bound the viewer's sections, not the game.

    With frames = 5 and seconds = 1 the playable run keeps going past both: it
    has no budget until the window is closed (only an explicit --frames bounds
    it), and it says so in its log.
    """
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, "[level3]\nkind = game\nlevel = 3\nframes = 5\nseconds = 1\n")
    shadow = tmp_path / "edits"
    shadow.mkdir()
    args = [str(find_igi1_binary()), str(game_copy), "--viewer", "level3", "--ini", str(ini),
            "--mode", "console", "--shadow", str(shadow), "--logs"]
    proc = subprocess.Popen(args, cwd=tmp_path, env=_env(game_copy), stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(12)
        assert proc.poll() is None, "the playable run ended on the section's frame budget"
    finally:
        proc.terminate()
        try:
            output, _ = proc.communicate(timeout=30)
        except subprocess.TimeoutExpired:
            proc.kill()
            output, _ = proc.communicate()
    assert "no frame or time budget: runs until the window is closed" in output
    assert "runtime-game: done" not in output


def test_a_section_can_name_the_console_mode(tmp_path: Path, game_copy: Path) -> None:
    """The section's own `mode = console` runs the same headless console run
    with no --mode on the command line, and prints the same log lines."""
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, "[level3]\nkind = game\nlevel = 3\nmode = console\n")
    shadow = tmp_path / "edits"
    shadow.mkdir()
    args = [str(find_igi1_binary()), str(game_copy), "--viewer", "level3", "--ini", str(ini),
            "--frames", "60", "--shadow", str(shadow), "--logs"]
    proc = subprocess.run(args, cwd=tmp_path, env=_env(game_copy), capture_output=True, text=True,
                          timeout=600)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert "kind=game mode=console" in output
    assert "runtime-game: level 3" in output
    assert "runtime-game: done - " in output


def test_runtime_list_shows_the_sections_mode(tmp_path: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    _write_ini(ini, "[level3]\nkind = game\nlevel = 3\nmode = console\n")
    proc = subprocess.run([str(find_igi1_binary()), "runtime", "list", "--ini", str(ini)],
                          cwd=tmp_path, capture_output=True, text=True, timeout=30)
    assert proc.returncode == 0, proc.stderr
    assert "level=3" in proc.stdout and "mode=console" in proc.stdout
