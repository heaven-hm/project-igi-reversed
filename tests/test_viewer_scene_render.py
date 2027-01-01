"""Game viewer scene: the auto-framed camera, the clear colour and the light.

Drives the real `igi1` viewer against the US retail game folder and reads the
captured PNG back with `tests.viewer_image`, so the checks are about the frame
the scene produces rather than about log lines alone:

- the camera is auto-framed from the model's bound (the log names the eye, the
  target and the widened field of view) and the capture carries model pixels,
  not a flat clear colour;
- the `[viewer]` scene keys reach the renderer: `light = 0` darkens the frame,
  so the directional light added through `Light_Add` is what lights it.

Needs the retail executable and the game data (the viewer opens the game's own
window, so it also needs a display).
"""
from __future__ import annotations

import os
import subprocess
from pathlib import Path

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256
from tests.viewer_image import image_stats, read_image
import pytest

pytestmark = pytest.mark.retail

MODEL_DIR = "LOCAL:MISSIONS/location0/COMMON/"
MODEL_FILE = "location0"


def _run_scene_viewer(tmp_path: Path, name: str, asset: str, extra: str = "", frames: int = 3, timeout: int = 180):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(exe.parent)
    env["IGI_EXE"] = str(exe)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    ini = tmp_path / f"{name}.ini"
    ini.write_text(
        f"[{name}]\n"
        "kind = model\n"
        f"asset = {asset}\n"
        f"model_dir = {MODEL_DIR}\n"
        f"model_file = {MODEL_FILE}\n" + extra)
    capture = tmp_path / f"{name}.png"
    proc = subprocess.run(
        [str(igi1), str(exe.parent), "--viewer", name, "--ini", str(ini),
         "--frames", str(frames), "--capture", str(capture)],
        cwd=tmp_path, env=env, capture_output=True, text=True, timeout=timeout)
    return proc, capture


def test_scene_auto_frames_the_model_and_captures_png(tmp_path: Path) -> None:
    proc, capture = _run_scene_viewer(tmp_path, "mapcomputer", "mapcomputer")
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: camera eye" in output and "auto-framed" in output, output[-4000:]
    assert "viewer: scene world" in output and "light on" in output, output[-4000:]
    assert capture.is_file() and capture.suffix == ".png"
    assert capture.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n", "capture is not a PNG"
    stats = image_stats(read_image(capture))
    assert stats.width >= 320 and stats.height >= 240
    assert stats.non_black_fraction > 0.05, "the frame is empty"
    assert stats.distinct_colours > 50, "the frame is a flat colour, no model drawn"


def test_scene_light_lights_the_model(tmp_path: Path) -> None:
    lit_proc, lit_capture = _run_scene_viewer(tmp_path, "switch_lit", "switch")
    assert lit_proc.returncode == 0, (lit_proc.stdout + lit_proc.stderr)[-4000:]
    dark_proc, dark_capture = _run_scene_viewer(tmp_path, "switch_dark", "switch", extra="light = 0\n")
    assert dark_proc.returncode == 0, (dark_proc.stdout + dark_proc.stderr)[-4000:]
    lit = image_stats(read_image(lit_capture))
    dark = image_stats(read_image(dark_capture))
    assert lit.mean_luminance > dark.mean_luminance + 2.0, (
        f"light = 1 ({lit.mean_luminance:.1f}) is not brighter than light = 0 ({dark.mean_luminance:.1f})")
