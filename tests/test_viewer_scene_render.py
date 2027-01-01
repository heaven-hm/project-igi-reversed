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


def _run_scene_viewer(tmp_path: Path, name: str, asset: str, extra: str = "", frames: int = 3,
                      input_script: str | None = None, timeout: int = 180):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(exe.parent)
    env["IGI_EXE"] = str(exe)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    # The shim's scripted platform input: the same DirectInput key and mouse
    # state a person at the keyboard produces.
    if input_script is None:
        env.pop("IGI_INPUT", None)
    else:
        env["IGI_INPUT"] = input_script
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


# ---- camera look ---------------------------------------------------------
#
# The camera look reads the player's profile through the game's own config
# script and turns the mouse into yaw/pitch with the game's own camera control.
# The scripted input uses the shim's platform driver (the same DirectInput key
# and mouse state a person produces).


def _pixel_difference_fraction(first, second) -> float:
    assert (first.width, first.height) == (second.width, second.height)
    differing = sum(1 for offset in range(0, len(first.pixels), 3)
                    if first.pixels[offset:offset + 3] != second.pixels[offset:offset + 3])
    return differing / (first.width * first.height)


def test_camera_look_reads_the_players_config(tmp_path: Path) -> None:
    proc, _ = _run_scene_viewer(tmp_path, "switch_camera", "switch", frames=3)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert "camera look live (27 profile keys from config.qvm;" in output, output[-4000:]
    assert "HumanCamera_MovementControlInput" in output, output[-4000:]


def test_camera_look_without_input_keeps_the_scene_frame(tmp_path: Path) -> None:
    plain_proc, plain_capture = _run_scene_viewer(tmp_path, "switch_plain", "switch", frames=6)
    assert plain_proc.returncode == 0, (plain_proc.stdout + plain_proc.stderr)[-4000:]
    assert "camera look eye" not in plain_proc.stdout, "the camera turned without any mouse input"
    assert "camera look live" in plain_proc.stdout, plain_proc.stdout[-4000:]
    off_proc, off_capture = _run_scene_viewer(tmp_path, "switch_input_off", "switch",
                                             extra="input = 0\n", frames=6)
    assert off_proc.returncode == 0, (off_proc.stdout + off_proc.stderr)[-4000:]
    assert "camera look off (input = 0)" in off_proc.stdout, off_proc.stdout[-4000:]
    assert plain_capture.read_bytes() == off_capture.read_bytes(), (
        "with no input the camera look changed the frame the scene renders")


def test_camera_look_turns_with_the_mouse(tmp_path: Path) -> None:
    base_proc, base_capture = _run_scene_viewer(tmp_path, "switch_look_still", "switch", frames=6)
    assert base_proc.returncode == 0, (base_proc.stdout + base_proc.stderr)[-4000:]
    look_proc, look_capture = _run_scene_viewer(tmp_path, "switch_look", "switch", frames=6,
                                                input_script="0:mx+250")
    look_output = look_proc.stdout + look_proc.stderr
    assert look_proc.returncode == 0, look_output[-4000:]
    poses = [line for line in look_output.splitlines() if "viewer: camera look eye" in line]
    assert poses, "the mouse delta did not reach the camera: " + look_output[-4000:]
    yaw = float(poses[-1].split("yaw")[1].split()[0])
    # HumanCamera_MovementControlInput turns 0.698 rad per unit of the
    # normalised mouse axis, so a 250-unit move turns about 39 degrees.
    assert abs(yaw) > 25.0, f"a 250-unit mouse move turned the camera only {yaw:.1f} degrees"
    look = image_stats(read_image(look_capture))
    assert look.non_black_fraction > 0.05, "the turned frame is empty"
    assert look.distinct_colours > 50, "the turned frame is a flat colour"
    difference = _pixel_difference_fraction(read_image(base_capture), read_image(look_capture))
    assert difference > 0.10, f"the turned capture differs on only {difference:.1%} of pixels"
