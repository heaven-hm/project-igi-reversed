"""Game Runtime viewer: a compiled weapon image resolves its own weapon id.

`igi1vm` (the engine's `igi1`) is driven with a `kind = hud` section that names
no weapon, only a compiled weapon `.qvm` (`script = LOCAL:WEAPONS/<name>/WEAPON.QVM`).
The HUD must show the weapon the image's own `DefineWeaponType` defines — the
AK47 (id 5), the M16A2 (id 4) and the Desert Eagle (id 3) — not an ini default.

The viewer opens the game's own window, so the test runs only where a display is
reachable and only in the exe-gated suite.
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

VIEWER_FRAMES = 2
VIEWER_WIDTH = 320
VIEWER_HEIGHT = 240
VIEWER_TIMEOUT_SECONDS = 180

# (folder, weapon id the image defines, the definition's magazine size)
WEAPONS = (
    ("AK47", 5, 30),
    ("M16A2", 4, 20),
    ("DESERTEAGLE", 3, 10),
)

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
)

_GAME_DATA_MARKERS = ("MISSIONS", "COMMON", "YMBE.AFP")


def _require_display() -> None:
    if sys.platform.startswith("linux") and not os.environ.get("DISPLAY"):
        pytest.skip("the viewer opens a real window; no DISPLAY on this machine")


def _find_game_dir() -> Path:
    candidates = (os.environ.get("IGI_DIR"), os.environ.get("IGI_PATH"),
                  str(Path.home() / "Downloads" / "IGI"))
    for candidate in candidates:
        if not candidate:
            continue
        folder = Path(candidate)
        has_data = any((folder / marker).exists() for marker in _GAME_DATA_MARKERS)
        if (folder / "IGI.EXE").is_file() and has_data:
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


def _run_hud_viewer(igi1: Path, game_dir: Path, scratch: Path, folder: str, name: str) -> dict:
    ini = scratch / f"{name}.ini"
    ini.write_text(
        "[runtime]\n"
        "active = hud\n\n"
        "[hud]\n"
        "kind = hud\n"
        f"script = LOCAL:WEAPONS/{folder}/WEAPON.QVM\n"
        "ammo = 10\n"
        "mag = 20\n"
        "health = 55\n"
        f"width = {VIEWER_WIDTH}\n"
        f"height = {VIEWER_HEIGHT}\n"
    )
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
    command = [
        str(igi1), str(game_dir), "--viewer", "hud", "--ini", str(ini),
        "--frames", str(VIEWER_FRAMES),
    ]
    completed = subprocess.run(
        command, cwd=scratch, env=env, capture_output=True, text=True,
        errors="replace", timeout=VIEWER_TIMEOUT_SECONDS,
    )
    return {
        "command": command,
        "returncode": completed.returncode,
        "output": (completed.stdout or "") + (completed.stderr or ""),
    }


@pytest.fixture(scope="session")
def weapon_runs(tmp_path_factory: pytest.TempPathFactory) -> dict:
    _require_display()
    try:
        igi1 = find_igi1_binary()
        game_source = _find_game_dir()
    except (FileNotFoundError, RuntimeError) as exc:
        pytest.skip(f"the HUD viewer needs the built igi1 and the retail game folder: {exc}")
    verify_retail_sha256(game_source / "IGI.EXE")
    scratch = tmp_path_factory.mktemp("viewer-hud-weapon")
    game_dir = scratch / "IGI"
    _copy_game_dir(game_source, game_dir)
    return {
        folder: _run_hud_viewer(igi1, game_dir, scratch, folder, folder.lower())
        for folder, _, _ in WEAPONS
    }


@pytest.mark.parametrize("folder,weapon_id,clip_size", WEAPONS)
def test_weapon_script_defines_its_own_weapon_id(weapon_runs: dict, folder: str,
                                                 weapon_id: int, clip_size: int) -> None:
    run = weapon_runs[folder]
    output = run["output"]
    assert run["returncode"] == 0, output[-4000:]
    assert f"viewer: done ({VIEWER_FRAMES} frames)" in output, output[-4000:]
    marker = f"weapon {weapon_id} '"
    assert marker in output and f"clip {clip_size}" in output, (
        f"WEAPONS/{folder}/WEAPON.QVM did not resolve its own weapon id {weapon_id} "
        f"(clip {clip_size})\noutput tail:\n{output[-4000:]}"
    )
