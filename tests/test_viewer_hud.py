"""Game Runtime viewer: the HUD section draws the game's own HUD.

Drives the real `igi1` binary with `--viewer hud` against the US retail game
folder and the `kind = hud` section of an igi1vm.ini: the section's `weapon`,
`ammo`, `mag` and `health` values become the HUD's weapon name, ammo count and
health bar, drawn by the game's own HUD natives (StatusScreen sprites, the HUD
text grid, Draw_Sprite / QVertex_DrawQuadUV).

Two runs are compared: the same section with different values must produce a
different picture, and both must draw inside the HUD's corners (bottom left the
power bar, bottom right the weapon icon and text).  The viewer opens the game's
own window, so the test runs only where a display is reachable and only in the
exe-gated suite.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, verify_retail_sha256
from tests.viewer_image import (
    Image,
    ImageError,
    differing_pixel_fraction,
    image_stats,
    mean_absolute_difference,
    read_image,
)

pytestmark = pytest.mark.retail

ROOT = Path(__file__).resolve().parent.parent
VIEWER_FRAMES = 3
VIEWER_WIDTH = 640
VIEWER_HEIGHT = 480
VIEWER_TIMEOUT_SECONDS = 180

# The HUD's own corners: the power bar sits at x = width/16, y = height*0.8958
# (centre) and the weapon icon and text at the right edge.
HEALTH_BOX = (0, int(VIEWER_HEIGHT * 0.78), int(VIEWER_WIDTH * 0.16), VIEWER_HEIGHT)
WEAPON_BOX = (int(VIEWER_WIDTH * 0.80), int(VIEWER_HEIGHT * 0.68), VIEWER_WIDTH, VIEWER_HEIGHT)

# The section names the weapon by its game id; the name, icon and magazine size
# come from the game's own weapon definition (4 = M16A2 "M16 A2", 5 = AK47).
HUD_A = {
    "weapon": "4",
    "ammo": 30,
    "mag": 120,
    "health": 55,
}
HUD_B = {
    "weapon": "5",
    "ammo": 7,
    "mag": 0,
    "health": 25,
}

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
    candidates = (os.environ.get("IGI_DIR"), os.environ.get("IGI_PATH"), str(Path.home() / "Downloads" / "IGI"))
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
        clone = subprocess.run(["cp", "-a", "--reflink=auto", str(source), str(target)], capture_output=True)
    if clone.returncode != 0 or not target.is_dir():
        shutil.copytree(source, target)


def _write_hud_ini(path: Path, values: dict) -> None:
    path.write_text(
        "[runtime]\n"
        "active = hud\n\n"
        "[hud]\n"
        "kind = hud\n"
        f"weapon = {values['weapon']}\n"
        f"ammo = {values['ammo']}\n"
        f"mag = {values['mag']}\n"
        f"health = {values['health']}\n"
        f"width = {VIEWER_WIDTH}\n"
        f"height = {VIEWER_HEIGHT}\n"
    )


def _run_hud_viewer(igi1: Path, game_dir: Path, scratch: Path, values: dict, name: str) -> dict:
    ini = scratch / f"{name}.ini"
    _write_hud_ini(ini, values)
    capture = scratch / f"{name}.png"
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
        str(igi1),
        str(game_dir),
        "--viewer",
        "hud",
        "--ini",
        str(ini),
        "--frames",
        str(VIEWER_FRAMES),
        "--capture",
        str(capture),
    ]
    completed = subprocess.run(
        command,
        cwd=scratch,
        env=env,
        capture_output=True,
        text=True,
        errors="replace",
        timeout=VIEWER_TIMEOUT_SECONDS,
    )
    return {
        "command": command,
        "returncode": completed.returncode,
        "output": (completed.stdout or "") + (completed.stderr or ""),
        "capture": capture,
    }


@pytest.fixture(scope="session")
def hud_runs(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """Run the viewer twice: the same HUD section with two value sets."""
    _require_display()
    try:
        igi1 = find_igi1_binary()
        game_source = _find_game_dir()
    except (FileNotFoundError, RuntimeError) as exc:
        pytest.skip(f"the HUD viewer needs the built igi1 and the retail game folder: {exc}")
    verify_retail_sha256(game_source / "IGI.EXE")

    scratch = tmp_path_factory.mktemp("viewer-hud")
    game_dir = scratch / "IGI"
    _copy_game_dir(game_source, game_dir)
    return {
        "a": _run_hud_viewer(igi1, game_dir, scratch, HUD_A, "hud-a"),
        "b": _run_hud_viewer(igi1, game_dir, scratch, HUD_B, "hud-b"),
    }


def _frame(run: dict) -> Image:
    capture: Path = run["capture"]
    assert capture.is_file(), (
        f"the viewer produced no capture file at {capture}\n"
        f"command: {' '.join(run['command'])}\noutput tail:\n{run['output'][-4000:]}"
    )
    try:
        return read_image(capture)
    except ImageError as exc:
        pytest.fail(f"capture is not a valid image: {exc}")


def _region_colours(frame: Image, box: tuple[int, int, int, int]) -> int:
    left, top, right, bottom = box
    seen = set()
    for y in range(top, bottom):
        for x in range(left, right):
            seen.add(frame.pixel(x, y))
    return len(seen)


def test_hud_section_opens_the_game_hud_and_reports_the_values(hud_runs: dict) -> None:
    for key, values in (("a", HUD_A), ("b", HUD_B)):
        run = hud_runs[key]
        output = run["output"]
        assert run["returncode"] == 0, output[-4000:]
        assert f"viewer: done ({VIEWER_FRAMES} frames)" in output, output[-4000:]
        assert "viewer-hud: HUD screen" in output, (
            "the hud section never created the game's HUD screen\noutput tail:\n" + output[-4000:]
        )
        # The weapon's name and magazine size are the game's own weapon
        # definition, not the section's: id 4 is the M16 A2 with a 20-round
        # magazine, id 5 the AK47 with 30.
        weapon_line = {
            "4": "weapon 4 'M16 A2' clip 20",
            "5": "weapon 5 'AK47' clip 30",
        }[values["weapon"]]
        assert weapon_line in output, (
            "the weapon definition did not resolve\noutput tail:\n" + output[-4000:]
        )
        assert (
            f"ammo {values['ammo']} mag {values['mag']} health {values['health']}%" in output
        ), "the section's values did not reach the HUD\noutput tail:\n" + output[-4000:]
        assert "StatusScreen_New returned no HUD screen" not in output


def test_hud_draws_in_both_corners_of_the_frame(hud_runs: dict) -> None:
    frame = _frame(hud_runs["a"])
    stats = image_stats(frame)
    assert (stats.width, stats.height) == (VIEWER_WIDTH, VIEWER_HEIGHT)
    assert stats.distinct_colours >= 16, f"the captured frame is flat: {stats.distinct_colours} colours"
    health_colours = _region_colours(frame, HEALTH_BOX)
    weapon_colours = _region_colours(frame, WEAPON_BOX)
    assert health_colours >= 3, (
        f"the health bar area holds {health_colours} colour(s); the HUD did not draw there"
    )
    assert weapon_colours >= 3, (
        f"the weapon area holds {weapon_colours} colour(s); the weapon icon and text did not draw"
    )


def test_hud_values_change_the_picture(hud_runs: dict) -> None:
    first = _frame(hud_runs["a"])
    second = _frame(hud_runs["b"])
    difference = mean_absolute_difference(first, second)
    differing = differing_pixel_fraction(first, second, 24)
    assert difference > 0.05 or differing > 0.001, (
        "changing weapon, ammo, mag and health left the HUD picture identical "
        f"(mean difference {difference:.3f}, differing share {differing:.4f})"
    )
    # Both corners are where the values land: each must move when its value moves.
    for box in (HEALTH_BOX, WEAPON_BOX):
        left, top, right, bottom = box
        changed = 0
        for y in range(top, bottom):
            for x in range(left, right):
                if first.pixel(x, y) != second.pixel(x, y):
                    changed += 1
        assert changed > 0, f"the HUD region {box} did not change with the section's values"
