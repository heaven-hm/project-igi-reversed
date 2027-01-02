"""Game Runtime viewer: the `kind = human` section shows the game's human model.

Drives the real `igi1` binary with `--viewer human` against the US retail game
folder: the section names a skeleton (bone) model in its container and the view
(`first` or `third`).  The viewer loads the model through the game's own loader,
builds the `BoneDynCubeObj` a human is built on, plays the standing animation the
game starts a human with and draws the model inside the viewer scene: the
third-person view is the human body (`000_01_1`) seen from behind on the body
skeleton, the first-person view is the game's view model (`005_01_1`, the
player's arms) at the eyes `Human_GetEyePos` computes.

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

HUMAN_MODEL = "000_01_1"
HUMAN_DIR = "LOCAL:MISSIONS/location0/LEVEL1/"
HUMAN_FILE = "LEVEL1"
FIRST_MODEL = "005_01_1"
FIRST_DIR = "LOCAL:MISSIONS/location0/COMMON/"
FIRST_FILE = "location0"
HUMAN_ANIM = 2
PROP_MODEL = "mapcomputer"
PROP_DIR = "LOCAL:MISSIONS/location0/COMMON/"
PROP_FILE = "location0"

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


def _write_human_ini(path: Path, model: str, model_dir: str, model_file: str, view: str, anim: int = HUMAN_ANIM) -> None:
    path.write_text(
        "[runtime]\n"
        "active = human\n\n"
        "[human]\n"
        "kind = human\n"
        f"asset = {model}\n"
        f"model_dir = {model_dir}\n"
        f"model_file = {model_file}\n"
        f"view = {view}\n"
        f"anim = {anim}\n"
        f"width = {VIEWER_WIDTH}\n"
        f"height = {VIEWER_HEIGHT}\n"
    )


def _run_human_viewer(igi1: Path, game_dir: Path, scratch: Path, name: str, model: str, model_dir: str, model_file: str, view: str) -> dict:
    ini = scratch / f"{name}.ini"
    _write_human_ini(ini, model, model_dir, model_file, view)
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
        "human",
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
def human_runs(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """Run the human viewer in both views, and a prop model through the same section."""
    _require_display()
    try:
        igi1 = find_igi1_binary()
        game_source = _find_game_dir()
    except (FileNotFoundError, RuntimeError) as exc:
        pytest.skip(f"the human viewer needs the built igi1 and the retail game folder: {exc}")
    verify_retail_sha256(game_source / "IGI.EXE")

    scratch = tmp_path_factory.mktemp("viewer-human")
    game_dir = scratch / "IGI"
    _copy_game_dir(game_source, game_dir)
    return {
        "third": _run_human_viewer(igi1, game_dir, scratch, "human-third", HUMAN_MODEL, HUMAN_DIR, HUMAN_FILE, "third"),
        "first": _run_human_viewer(igi1, game_dir, scratch, "human-first", FIRST_MODEL, FIRST_DIR, FIRST_FILE, "first"),
        "prop": _run_human_viewer(igi1, game_dir, scratch, "human-prop", PROP_MODEL, PROP_DIR, PROP_FILE, "third"),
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


def test_human_section_loads_the_skeleton_model_and_builds_the_bone_object(human_runs: dict) -> None:
    run = human_runs["third"]
    output = run["output"]
    assert run["returncode"] == 0, output[-4000:]
    assert f"viewer: human '{HUMAN_MODEL}' loaded (third person)" in output, output[-4000:]
    assert f"viewer-human: model '{HUMAN_MODEL}' from '{HUMAN_DIR}{HUMAN_FILE}'" in output, output[-4000:]
    assert f"viewer-human: model '{HUMAN_MODEL}' mesh format 1" in output, (
        "the section's model was not read as the skeleton (bone) mesh a human is\noutput tail:\n" + output[-4000:]
    )
    assert f"viewer-human: object " in output and f"animation item {HUMAN_ANIM}" in output, output[-4000:]
    assert f"viewer: done ({VIEWER_FRAMES} frames)" in output, output[-4000:]
    assert "viewer: model '" not in output, "the human section fell through to the rigid model path"


def test_human_third_person_capture_draws_the_model(human_runs: dict) -> None:
    frame = _frame(human_runs["third"])
    stats = image_stats(frame)
    assert (stats.width, stats.height) == (VIEWER_WIDTH, VIEWER_HEIGHT)
    assert stats.distinct_colours >= 16, f"the captured frame is flat: {stats.distinct_colours} colours"


def test_human_first_person_is_the_camera_at_the_eyes(human_runs: dict) -> None:
    run = human_runs["first"]
    output = run["output"]
    assert run["returncode"] == 0, output[-4000:]
    assert f"viewer: human '{FIRST_MODEL}' loaded (first person)" in output, output[-4000:]
    assert f"viewer-human: model '{FIRST_MODEL}' from '{FIRST_DIR}{FIRST_FILE}'" in output, output[-4000:]
    assert "viewer-human: view first-person:" in output, output[-4000:]
    assert f"viewer: done ({VIEWER_FRAMES} frames)" in output, output[-4000:]
    third = _frame(human_runs["third"])
    first = _frame(run)
    difference = mean_absolute_difference(third, first)
    differing = differing_pixel_fraction(third, first, 24)
    assert difference > 0.05 or differing > 0.001, (
        "the first-person view rendered the same frame as the third-person view "
        f"(mean difference {difference:.3f}, differing share {differing:.4f})"
    )


def test_human_section_refuses_a_rigid_model(human_runs: dict) -> None:
    run = human_runs["prop"]
    output = run["output"]
    assert run["returncode"] == 0, output[-4000:]
    assert "is not a skeleton (bone) mesh" in output, output[-4000:]
    assert f"viewer: human '{PROP_MODEL}' not loaded (third person)" in output, output[-4000:]
