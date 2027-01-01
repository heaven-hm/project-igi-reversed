"""Viewer verification: the game runtime draws what it is asked to show and the frame is provable.

Launches the built runtime viewer once per section of
`tests/fixtures/viewer-capture.ini` (named model assets and the HUD), lets it
present the requested number of frames and capture the last one, then checks
the result instead of trusting an exit status:

  * the process presents exactly `--frames` frames, reports `viewer: done (N
    frames)` and exits 0 inside the timeout, with no fatal runtime output;
  * the capture file exists and parses as a valid PNG of the pinned render size
    with real content -- lit pixels, many colours, luminance, not all black and
    not a flat fill (a frame holding only the clear colour fails here);
  * the capture matches the committed golden frame
    `tests/golden/viewer/<section>.png` within a measured tolerance: mean
    per-channel absolute error and the share of pixels differing beyond a
    per-channel threshold.

The viewer opens the game's own window, so this test runs only where a display
is reachable (it skips on a headless Linux leg) and only in the exe-gated suite
(needs the retail IGI.EXE and a built `igi1`). The game folder is copied to
scratch first, so a run never writes into the original game directory.

Regenerating a golden after an intentional renderer change: run

    build/igi1 <game dir> --viewer <section> --frames 3 \\
        --ini tests/fixtures/viewer-capture.ini --capture /tmp/frame.png

then convert or copy the capture to `tests/golden/viewer/<section>.png` with
`tests.viewer_image.write_png`, and commit it with the change that justifies it.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, verify_retail_sha256
from tests.helpers.boot_sentinels import decode_output, find_fatal_lines
from tests.viewer_image import (
    Image,
    ImageError,
    crop,
    differing_pixel_fraction,
    image_stats,
    mean_absolute_difference,
    read_image,
)

# Requires the retail IGI.EXE and a built igi1, so it belongs to the exe-gated suite rather
# than the portable one CI can always run.
pytestmark = pytest.mark.retail

FIXTURE_INI = Path(__file__).resolve().parent / "fixtures" / "viewer-capture.ini"
VIEWER_SECTIONS = ("mapcomputer", "switch", "hud")
VIEWER_FRAMES = 3
VIEWER_WIDTH = 640
VIEWER_HEIGHT = 480
VIEWER_TIMEOUT_SECONDS = 180

GOLDEN_DIR = Path(__file__).resolve().parent / "golden" / "viewer"

MIN_NON_BLACK_FRACTION = 0.02
MIN_DISTINCT_COLOURS = 16
MIN_MEAN_LUMINANCE = 2.0
MAX_MEAN_ABSOLUTE_DIFFERENCE = 8.0
PIXEL_DIFFERENCE_THRESHOLD = 24
MAX_DIFFERING_PIXEL_FRACTION = 0.05

# Regions a section must actually paint, so a HUD that draws only in the corners
# cannot pass on the clear-colour middle: (label, box (x0, y0, x1, y1), minimum
# distinct colours).
REQUIRED_CONTENT_REGIONS = {
    "hud": (
        ("health bar (bottom-left)", (0, 380, 110, 480), 8),
        ("weapon and ammo (bottom-right)", (500, 320, 640, 480), 8),
    ),
}

_GAME_DATA_MARKERS = ("MISSIONS", "COMMON", "YMBE.AFP")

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


def _require_display() -> None:
    if sys.platform.startswith("linux") and not os.environ.get("DISPLAY"):
        pytest.skip("the viewer opens a real window; no DISPLAY on this machine")


def _find_game_dir() -> Path:
    """Locate the US retail game folder: the executable beside its data files."""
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
    """Copy the retail game folder so a viewer run never writes into the original."""
    if target.exists():
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    if sys.platform == "darwin":
        clone = subprocess.run(["cp", "-c", "-R", str(source), str(target)], capture_output=True)
    else:
        clone = subprocess.run(
            ["cp", "-a", "--reflink=auto", str(source), str(target)], capture_output=True
        )
    if clone.returncode != 0 or not target.is_dir():
        shutil.copytree(source, target)


@pytest.fixture(scope="session")
def viewer_environment(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """The built runtime, a scratch copy of the retail game folder and the run env."""
    _require_display()
    try:
        igi1 = find_igi1_binary()
        game_source = _find_game_dir()
    except (FileNotFoundError, RuntimeError) as exc:
        pytest.skip(f"viewer needs the built igi1 and the retail game folder: {exc}")
    verify_retail_sha256(game_source / "IGI.EXE")

    scratch = tmp_path_factory.mktemp("viewer")
    game_dir = scratch / "IGI"
    _copy_game_dir(game_source, game_dir)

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
    return {"igi1": igi1, "game_dir": game_dir, "scratch": scratch, "env": env}


@pytest.fixture(scope="session", params=VIEWER_SECTIONS)
def viewer_run(request: pytest.FixtureRequest, viewer_environment: dict) -> dict:
    """Run the viewer once for one section and return what it produced."""
    section = request.param
    capture = viewer_environment["scratch"] / f"viewer-frame-{section}.png"
    command = [
        str(viewer_environment["igi1"]),
        str(viewer_environment["game_dir"]),
        "--viewer",
        section,
        "--frames",
        str(VIEWER_FRAMES),
        "--capture",
        str(capture),
        "--ini",
        str(FIXTURE_INI),
    ]
    timed_out = False
    completed: subprocess.CompletedProcess[str] | None = None
    try:
        completed = subprocess.run(
            command,
            cwd=viewer_environment["scratch"],
            env=viewer_environment["env"],
            capture_output=True,
            text=True,
            errors="replace",
            timeout=VIEWER_TIMEOUT_SECONDS,
        )
        output = decode_output(completed.stdout) + decode_output(completed.stderr)
    except subprocess.TimeoutExpired as exc:
        timed_out = True
        output = decode_output(exc.stdout) + decode_output(exc.stderr)
    return {
        "section": section,
        "command": command,
        "returncode": completed.returncode if completed is not None else None,
        "timed_out": timed_out,
        "output": output,
        "capture": capture,
    }


@pytest.fixture(scope="session")
def captured_frame(viewer_run: dict) -> Image:
    capture: Path = viewer_run["capture"]
    assert capture.is_file(), (
        f"the viewer produced no capture file at {capture}\n"
        f"command: {' '.join(viewer_run['command'])}\n"
        f"output tail:\n{viewer_run['output'][-4000:]}"
    )
    try:
        return read_image(capture)
    except ImageError as exc:
        pytest.fail(f"capture is not a valid image: {exc}")


def test_viewer_presents_requested_frames_and_exits_cleanly(viewer_run: dict) -> None:
    output = viewer_run["output"]
    assert not viewer_run["timed_out"], (
        f"viewer did not exit within {VIEWER_TIMEOUT_SECONDS}s after --frames {VIEWER_FRAMES}\n"
        f"output tail:\n{output[-4000:]}"
    )
    assert viewer_run["returncode"] == 0, (
        f"viewer exited with status {viewer_run['returncode']}\noutput tail:\n{output[-4000:]}"
    )
    fatal_lines = [
        line for line in find_fatal_lines(output)
        # The runtime announces the render thread's shutdown on every clean exit,
        # so that line is expected here; a thread that dies mid-run instead fails
        # this test through the missing finish line or the non-zero exit status.
        if "render thread: stopped" not in line
    ]
    assert not fatal_lines, "viewer produced fatal runtime output:\n" + "\n".join(fatal_lines[:20])
    assert f"viewer: frame {VIEWER_FRAMES}/{VIEWER_FRAMES} presented" in output, (
        f"viewer did not reach frame {VIEWER_FRAMES} of {VIEWER_FRAMES}\n"
        f"output tail:\n{output[-4000:]}"
    )
    assert f"viewer: done ({VIEWER_FRAMES} frames)" in output, (
        f"viewer did not stop at --frames {VIEWER_FRAMES}, or did not finish the run\n"
        f"output tail:\n{output[-4000:]}"
    )
    assert f"viewer: capture {viewer_run['capture']}" in output, (
        f"viewer did not report the capture path\noutput tail:\n{output[-4000:]}"
    )


def test_viewer_capture_is_a_valid_image_with_content(viewer_run: dict, captured_frame: Image) -> None:
    stats = image_stats(captured_frame)
    assert (stats.width, stats.height) == (VIEWER_WIDTH, VIEWER_HEIGHT), (
        f"captured frame is {stats.width}x{stats.height}, expected the pinned "
        f"{VIEWER_WIDTH}x{VIEWER_HEIGHT} render size from {FIXTURE_INI.name}"
    )
    assert stats.non_black_fraction >= MIN_NON_BLACK_FRACTION, (
        f"captured frame is all black: only {stats.non_black_fraction:.4f} of pixels are lit "
        f"(needs >= {MIN_NON_BLACK_FRACTION})"
    )
    assert stats.distinct_colours >= MIN_DISTINCT_COLOURS, (
        f"captured frame is a blank/clear fill: {stats.distinct_colours} distinct colour(s) "
        f"(needs >= {MIN_DISTINCT_COLOURS}); the section '{viewer_run['section']}' drew nothing"
    )
    assert stats.mean_luminance >= MIN_MEAN_LUMINANCE, (
        f"captured frame is too dark: mean luminance {stats.mean_luminance:.2f} "
        f"(needs >= {MIN_MEAN_LUMINANCE})"
    )
    for label, box, minimum in REQUIRED_CONTENT_REGIONS.get(viewer_run["section"], ()):
        region = image_stats(crop(captured_frame, box))
        assert region.distinct_colours >= minimum, (
            f"section '{viewer_run['section']}' did not paint {label} box {box}: "
            f"{region.distinct_colours} distinct colour(s) (needs >= {minimum})"
        )


def test_viewer_capture_matches_committed_golden(viewer_run: dict, captured_frame: Image) -> None:
    golden_frame = GOLDEN_DIR / f"{viewer_run['section']}.png"
    assert golden_frame.is_file(), (
        f"missing committed golden capture {golden_frame}; the golden rides with the viewer"
    )
    golden = read_image(golden_frame)
    assert (captured_frame.width, captured_frame.height) == (golden.width, golden.height), (
        f"captured frame is {captured_frame.width}x{captured_frame.height} but the golden is "
        f"{golden.width}x{golden.height}"
    )
    difference = mean_absolute_difference(captured_frame, golden)
    differing = differing_pixel_fraction(captured_frame, golden, PIXEL_DIFFERENCE_THRESHOLD)
    assert difference <= MAX_MEAN_ABSOLUTE_DIFFERENCE, (
        f"captured frame differs from the golden by {difference:.2f} mean channel units "
        f"(tolerance {MAX_MEAN_ABSOLUTE_DIFFERENCE})"
    )
    assert differing <= MAX_DIFFERING_PIXEL_FRACTION, (
        f"{differing:.4f} of pixels differ from the golden beyond {PIXEL_DIFFERENCE_THRESHOLD} "
        f"per channel (tolerance {MAX_DIFFERING_PIXEL_FRACTION}); the rendered content changed"
    )
