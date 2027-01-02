"""VM Runtime modes: `game` (a window) and `console` (headless, logs only).

A console run is the same runtime with no UI window: `--mode console` (or the
section's `mode = console`) sets IGI_HEADLESS before SDL starts, so a HUD,
model or playable run logs the same lines and exits on its `--frames` budget.
These live runs are headless, so they never open a window; the windowed
`game` mode is the existing viewer tests.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, verify_retail_sha256

pytestmark = pytest.mark.retail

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

HUD_INI = """\
[hud]
kind = hud
weapon = 4
ammo = 30
mag = 120
health = 55
frames = 3
seconds = 0
"""

HUD_CONSOLE_INI = """\
[hud]
kind = hud
mode = console
weapon = 4
ammo = 30
mag = 120
health = 55
frames = 3
seconds = 0
"""

HUD_GAME_INI = """\
[hud]
kind = hud
mode = game
weapon = 4
ammo = 30
mag = 120
health = 55
frames = 3
seconds = 0
"""

GAME_INI = """\
[level3]
kind = game
mode = console
level = 3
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
    raise FileNotFoundError("no US retail game folder (IGI.EXE with its data files) was found")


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


def _env(game_dir: Path) -> dict[str, str]:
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


def _run(tmp_path: Path, game_dir: Path, args: list[str], timeout: int = 300):
    proc = subprocess.run(
        [str(find_igi1_binary()), str(game_dir)] + args,
        cwd=tmp_path, env=_env(game_dir), capture_output=True, text=True,
        errors="replace", timeout=timeout,
    )
    return proc, proc.stdout + proc.stderr


def _run_command(tmp_path: Path, game_dir: Path, args: list[str], timeout: int = 60):
    """A management command (`runtime list`, ...): the binary's first argument
    is the command, not the game folder."""
    proc = subprocess.run(
        [str(find_igi1_binary())] + args,
        cwd=tmp_path, env=_env(game_dir), capture_output=True, text=True,
        errors="replace", timeout=timeout,
    )
    return proc, proc.stdout + proc.stderr


@pytest.fixture(scope="module")
def game_copy(tmp_path_factory: pytest.TempPathFactory) -> Path:
    source = _game_source()
    verify_retail_sha256(source / "IGI.EXE")
    target = tmp_path_factory.mktemp("runtime-console") / "IGI"
    _copy_game_dir(source, target)
    return target


def test_console_mode_runs_a_section_headless_with_the_same_log_lines(
    tmp_path: Path, game_copy: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(HUD_INI)
    proc, output = _run(tmp_path, game_copy,
                        ["--viewer", "hud", "--ini", str(ini), "--mode", "console",
                         "--frames", "3", "--logs"])
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: mode console (headless: no window, logs only)" in output, output[-4000:]
    assert "runtime: [hud] kind=hud mode=console" in output, output[-4000:]
    # The same viewer lines a windowed run prints.
    assert "viewer: section [hud]" in output, output[-4000:]
    assert "viewer: frame 1/3 presented" in output, output[-4000:]
    assert "viewer: done (3 frames)" in output, output[-4000:]
    assert "runtime-game:" not in output, "a viewer section started the playable mode"


def test_the_section_mode_key_selects_console_without_the_flag(
    tmp_path: Path, game_copy: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(HUD_CONSOLE_INI)
    listed, list_output = _run_command(tmp_path, game_copy,
                                       ["runtime", "list", "--ini", str(ini)])
    assert listed.returncode == 0, list_output
    assert "mode=console" in list_output, list_output
    proc, output = _run(tmp_path, game_copy,
                        ["--viewer", "hud", "--ini", str(ini), "--frames", "3", "--logs"])
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: mode console (headless: no window, logs only)" in output, output[-4000:]
    assert "viewer: done (3 frames)" in output, output[-4000:]


def test_the_mode_flag_overrides_the_section_mode(tmp_path: Path, game_copy: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(HUD_GAME_INI)
    proc, output = _run(tmp_path, game_copy,
                        ["--viewer", "hud", "--ini", str(ini), "--mode", "console",
                         "--frames", "3", "--logs"])
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: mode console (headless: no window, logs only)" in output, output[-4000:]
    assert "mode=console" in output, output[-4000:]


def test_console_mode_skips_a_capture_and_logs_it(tmp_path: Path, game_copy: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(HUD_INI)
    capture = tmp_path / "shot.png"
    proc, output = _run(tmp_path, game_copy,
                        ["--viewer", "hud", "--ini", str(ini), "--mode", "console",
                         "--frames", "2", "--capture", str(capture), "--logs"])
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: capture {capture} skipped (console mode has no rendered frame)" in output, (
        output[-4000:]
    )
    assert not capture.exists(), "a console run wrote a frame it never rendered"
    assert "viewer: done (2 frames)" in output, output[-4000:]


def test_a_console_playable_run_is_bounded_by_the_frames_flag(
    tmp_path: Path, game_copy: Path
) -> None:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(GAME_INI)
    shadow = tmp_path / "edits"
    shadow.mkdir()
    proc, output = _run(tmp_path, game_copy,
                        ["--viewer", "level3", "--ini", str(ini), "--shadow", str(shadow),
                         "--frames", "30", "--logs"],
                        timeout=600)
    assert proc.returncode == 0, output[-6000:]
    assert "viewer: mode console (headless: no window, logs only)" in output, output[-6000:]
    assert "runtime-game: level 3" in output, output[-6000:]
    assert "frame budget from --frames" in output, output[-6000:]
    assert "runtime-game: done - 30 frames presented" in output, output[-6000:]
