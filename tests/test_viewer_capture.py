"""Viewer verification: the game runtime draws a named model and the frame is provable.

Launches the built runtime viewer on the `[mapcomputer]` section of
`tests/fixtures/viewer-capture.ini` (named model `mapcomputer`, render size
640x480), lets it present the requested number of frames and capture the last
one, then checks the result instead of trusting an exit status:

  * the process presents exactly `--frames` frames, reports `viewer: done (N
    frames)` and exits 0 inside the timeout, with no fatal runtime output;
  * the capture file exists and parses as a valid PNG of the pinned render size
    with real content -- lit pixels, many colours, not all black, not a flat
    fill (a cleared frame with no model is rejected here);
  * the capture matches the committed golden frame
    `tests/golden/viewer/human.png` within a measured tolerance: mean
    per-channel absolute error and the share of pixels differing beyond a
    per-channel threshold.

The viewer opens the game's own window, so this test runs only where a display
is reachable (it skips on a headless Linux leg) and only in the exe-gated suite
(needs the retail IGI.EXE and a built `igi1`). The game folder is copied to
scratch first, so a run never writes into the original game directory.

Regenerating the golden after an intentional renderer change: run

    build/igi1 <game dir> --viewer mapcomputer --frames 3 \\
        --ini tests/fixtures/viewer-capture.ini --capture /tmp/frame.png

then convert or copy the capture to the golden path with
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
    differing_pixel_fraction,
    image_stats,
    mean_absolute_difference,
    read_image,
)

# Requires the retail IGI.EXE and a built igi1, so it belongs to the exe-gated suite rather
# than the portable one CI can always run.
pytestmark = pytest.mark.retail

FIXTURE_INI = Path(__file__).resolve().parent / "fixtures" / "viewer-capture.ini"
VIEWER_SECTION = "mapcomputer"
VIEWER_MODEL = "mapcomputer"
VIEWER_FRAMES = 3
VIEWER_WIDTH = 640
VIEWER_HEIGHT = 480
VIEWER_TIMEOUT_SECONDS = 180

GOLDEN_DIR = Path(__file__).resolve().parent / "golden" / "viewer"
GOLDEN_FRAME = GOLDEN_DIR / f"{VIEWER_MODEL}.png"

MIN_NON_BLACK_FRACTION = 0.02
MIN_DISTINCT_COLOURS = 16
MIN_MEAN_LUMINANCE = 2.0
MAX_MEAN_ABSOLUTE_DIFFERENCE = 8.0
PIXEL_DIFFERENCE_THRESHOLD = 24
MAX_DIFFERING_PIXEL_FRACTION = 0.05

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


_GAME_DATA_MARKERS = ("MISSIONS", "COMMON", "YMBE.AFP")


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
def viewer_run(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """Run the viewer once and return what it produced."""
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

    capture = scratch / "viewer-frame.png"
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
        VIEWER_SECTION,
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
            cwd=scratch,
            env=env,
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


def test_viewer_capture_is_a_valid_image_with_content(captured_frame: Image) -> None:
    stats = image_stats(captured_frame)
    assert (stats.width, stats.height) == (VIEWER_WIDTH, VIEWER_HEIGHT), (
        f"captured frame is {stats.width}x{stats.height}, expected the pinned "
        f"{VIEWER_WIDTH}x{VIEWER_HEIGHT} render size from igi1vm.ini"
    )
    assert stats.non_black_fraction >= MIN_NON_BLACK_FRACTION, (
        f"captured frame is all black: only {stats.non_black_fraction:.4f} of pixels are lit "
        f"(needs >= {MIN_NON_BLACK_FRACTION})"
    )
    assert stats.distinct_colours >= MIN_DISTINCT_COLOURS, (
        f"captured frame is a flat fill: {stats.distinct_colours} distinct colour(s) "
        f"(needs >= {MIN_DISTINCT_COLOURS})"
    )
    assert stats.mean_luminance >= MIN_MEAN_LUMINANCE, (
        f"captured frame is too dark: mean luminance {stats.mean_luminance:.2f} "
        f"(needs >= {MIN_MEAN_LUMINANCE})"
    )


def test_viewer_capture_matches_committed_golden(captured_frame: Image) -> None:
    assert GOLDEN_FRAME.is_file(), (
        f"missing committed golden capture {GOLDEN_FRAME}; the golden rides with the viewer"
    )
    golden = read_image(GOLDEN_FRAME)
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
