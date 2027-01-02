"""VM Runtime viewer: the HUD section draws the game's own HUD.

Drives the real `igi1` binary with `--viewer hud` against the US retail game
folder and the `kind = hud` section of an igi1vm.ini: the section's `weapon`,
`ammo`, `mag` and `health` values become the HUD's weapon name, ammo count and
health bar, drawn by the game's own HUD natives (StatusScreen sprites, the HUD
text grid, Draw_Sprite / QVertex_DrawQuadUV).

The HUD layout is the game's 640x480 one scaled by min(w/640, h/480), so the
same section is captured at 640x480, at the 1280x1024 display mode and at a
16:9 display mode: the HUD's drawn size and its anchors in design units must
be the same in every capture. Two 640x480 runs with different values must
produce a different picture, and both must draw inside the HUD's corners
(bottom left the power bar, bottom right the weapon icon and text).  The
viewer opens the game's own window, so the test runs only where a display is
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
VIEWER_TIMEOUT_SECONDS = 240

# The display mode the game's own config profile names (1280x1024) and a 16:9
# mode; each run sets `display = WxH` and captures at the same size.
DISPLAY_MODES = ((640, 480), (1280, 1024), (1280, 720))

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


def _write_hud_ini(path: Path, values: dict, display: tuple[int, int]) -> None:
    width, height = display
    path.write_text(
        "[runtime]\n"
        "active = hud\n\n"
        "[hud]\n"
        "kind = hud\n"
        f"weapon = {values['weapon']}\n"
        f"ammo = {values['ammo']}\n"
        f"mag = {values['mag']}\n"
        f"health = {values['health']}\n"
        f"display = {width}x{height}\n"
        f"width = {width}\n"
        f"height = {height}\n"
    )


def _run_hud_viewer(igi1: Path, game_dir: Path, scratch: Path, values: dict,
                    display: tuple[int, int], name: str) -> dict:
    ini = scratch / f"{name}.ini"
    _write_hud_ini(ini, values, display)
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
        "display": display,
        "values": values,
    }


@pytest.fixture(scope="session")
def hud_runs(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """Run the viewer at each display mode and twice at 640x480 for the values."""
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
    runs = {
        "a": _run_hud_viewer(igi1, game_dir, scratch, HUD_A, (VIEWER_WIDTH, VIEWER_HEIGHT), "hud-a"),
        "b": _run_hud_viewer(igi1, game_dir, scratch, HUD_B, (VIEWER_WIDTH, VIEWER_HEIGHT), "hud-b"),
    }
    for width, height in DISPLAY_MODES:
        if (width, height) == (VIEWER_WIDTH, VIEWER_HEIGHT):
            continue
        name = f"hud-a-{width}x{height}"
        runs[f"a-{width}x{height}"] = _run_hud_viewer(igi1, game_dir, scratch, HUD_A, (width, height), name)
    return runs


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


def _hud_scale(width: int, height: int) -> float:
    return min(width / VIEWER_WIDTH, height / VIEWER_HEIGHT)


def _background(frame: Image) -> tuple[int, int, int]:
    """The clear colour: the HUD draws only in the corners, so the centre is it."""
    return frame.pixel(frame.width // 2, frame.height // 2)


def _drawn_bounds(frame: Image, box: tuple[int, int, int, int],
                  background: tuple[int, int, int]) -> tuple[int, int, int, int] | None:
    """The bounding box of the pixels that differ from the clear colour."""
    left, top, right, bottom = box
    min_x = min_y = None
    max_x = max_y = -1
    for y in range(top, bottom):
        row = y * frame.width * 3
        for x in range(left, right):
            offset = row + x * 3
            red, green, blue = frame.pixels[offset], frame.pixels[offset + 1], frame.pixels[offset + 2]
            if (abs(red - background[0]) > 10 or abs(green - background[1]) > 10
                    or abs(blue - background[2]) > 10):
                if min_x is None or x < min_x:
                    min_x = x
                if min_y is None or y < min_y:
                    min_y = y
                if x > max_x:
                    max_x = x
                if y > max_y:
                    max_y = y
    if min_x is None:
        return None
    return (min_x, min_y, max_x + 1, max_y + 1)


def _run_keys(runs: dict) -> list[tuple[str, dict]]:
    return [("a", runs["a"])] + [
        (f"a-{width}x{height}", runs[f"a-{width}x{height}"])
        for width, height in DISPLAY_MODES
        if (width, height) != (VIEWER_WIDTH, VIEWER_HEIGHT)
    ]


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
        # magazine, id 5 the AK (AKM in this data) with 30.
        weapon_line = {
            "4": "weapon 4 'M16 A2' clip 20",
            "5": "weapon 5 'AKM' clip 30",
        }[values["weapon"]]
        assert weapon_line in output, (
            "the weapon definition did not resolve\noutput tail:\n" + output[-4000:]
        )
        assert (
            f"ammo {values['ammo']} mag {values['mag']} health {values['health']}%" in output
        ), "the section's values did not reach the HUD\noutput tail:\n" + output[-4000:]
        assert "StatusScreen_New returned no HUD screen" not in output


def test_each_display_mode_runs_at_the_section_display_and_scale(hud_runs: dict) -> None:
    for key, run in _run_keys(hud_runs):
        width, height = run["display"]
        output = run["output"]
        assert run["returncode"] == 0, output[-4000:]
        assert f"viewer: display mode set w {width} h {height}" in output, (
            f"the section's display = {width}x{height} did not set the display mode\n"
            + output[-4000:]
        )
        assert (
            f"viewer-hud: HUD layout: display {width}x{height} "
            f"scale {_hud_scale(width, height):.3f}"
        ) in output, f"the HUD did not compute its scale for {width}x{height}\n" + output[-4000:]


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


def test_hud_draws_in_every_display_mode(hud_runs: dict) -> None:
    for key, run in _run_keys(hud_runs):
        width, height = run["display"]
        frame = _frame(run)
        assert (frame.width, frame.height) == (width, height), (
            f"{key}: capture is {frame.width}x{frame.height}, expected {width}x{height}"
        )
        health_box = (0, int(height * 0.75), int(width * 0.25), height)
        weapon_box = (int(width * 0.70), int(height * 0.55), width, height)
        assert _drawn_bounds(frame, health_box, _background(frame)) is not None, (
            f"{key}: the health bar did not draw in the bottom-left corner of the {width}x{height} frame"
        )
        assert _drawn_bounds(frame, weapon_box, _background(frame)) is not None, (
            f"{key}: the weapon icon and text did not draw in the bottom-right corner of the "
            f"{width}x{height} frame"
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


def test_hud_layout_is_the_same_design_size_at_every_display_mode(hud_runs: dict) -> None:
    """The HUD's drawn size and position in design units do not depend on the display.

    The HUD layout is the game's 640x480 one multiplied by min(w/640, h/480).
    Measuring the drawn pixels in that design space (pixel / scale) must give
    the same health bar and weapon HUD extents at 640x480, 1280x1024 and the
    16:9 1280x720 mode -- the regression being fixed was the unscaled 640x480
    HUD sitting tiny in the corner of the larger display.
    """
    measurements = {}
    for key, run in _run_keys(hud_runs):
        width, height = run["display"]
        frame = _frame(run)
        scale = _hud_scale(width, height)
        background = _background(frame)
        health_box = (0, int(height * 0.70), int(width * 0.25), height)
        weapon_box = (int(width * 0.70), int(height * 0.55), width, height)
        health = _drawn_bounds(frame, health_box, background)
        weapon = _drawn_bounds(frame, weapon_box, background)
        assert health is not None and weapon is not None, f"{key}: a HUD corner did not draw"
        measurements[key] = {
            "health_size": ((health[2] - health[0]) / scale, (health[3] - health[1]) / scale),
            "weapon_size": ((weapon[2] - weapon[0]) / scale, (weapon[3] - weapon[1]) / scale),
            "weapon_right_gap": ((width - weapon[2]) / scale, (width - weapon[2]) / scale),
            "weapon_bottom_gap": ((height - weapon[3]) / scale, (height - weapon[3]) / scale),
            "health_bottom_gap": ((height - health[3]) / scale, (height - health[3]) / scale),
        }
    base = measurements["a"]
    for key, measured in measurements.items():
        for field, expected_value in base.items():
            measured_value = measured[field]
            for axis in (0, 1):
                tolerance = max(4.0, 0.08 * expected_value[axis])
                assert abs(measured_value[axis] - expected_value[axis]) <= tolerance, (
                    f"{key}: {field}[{axis}] is {measured_value[axis]:.1f} design px, "
                    f"{base[field][axis]:.1f} at 640x480 -- the HUD did not scale with the display"
                )
