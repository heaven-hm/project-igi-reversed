"""Game Runtime script shadow directory: an edited file in the shadow folder wins.

Drives the real `igi1` viewer with `--shadow <dir>` against the US retail game
folder.  The shadow directory mirrors the game folder, so a file placed at the
same relative path is what the runtime reads instead of the install's own copy:

* a shadow copy of the `mapcomputer` model container is the one loaded (the log
  names the shadow path) and the model still draws;
* a corrupted shadow copy of the same container makes the load fail while the
  install's own copy is intact — the edit, not the install, is what the loader
  read.

Needs the retail executable and the game data (the viewer opens the game's own
window, so it also needs a display).
"""
from __future__ import annotations

import os
import shutil
import subprocess
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

# Requires the retail IGI.EXE and a built igi1, so it belongs to the exe-gated suite rather
# than the portable one CI can always run.
pytestmark = pytest.mark.retail

MODEL_NAME = "mapcomputer"
MODEL_DIR = "LOCAL:MISSIONS/location0/COMMON/"
MODEL_FILE = "location0"
MODEL_RELATIVE = Path("MISSIONS/location0/COMMON/location0.mtp")


def _bmp_distinct_colours(path: Path) -> int:
    """Count distinct 24-bit pixel values in a bottom-up 24-bit BMP."""
    data = path.read_bytes()
    offset = int.from_bytes(data[10:14], "little")
    width = int.from_bytes(data[18:22], "little", signed=True)
    height = int.from_bytes(data[22:26], "little", signed=True)
    stride = ((width * 3 + 3) // 4) * 4
    pixels = data[offset:]
    seen = set()
    for row in range(abs(height)):
        start = row * stride
        for column in range(width):
            pixel = start + column * 3
            seen.add(pixels[pixel:pixel + 3])
    return len(seen)


def _run_viewer(tmp_path: Path, shadow: Path, frames: int, timeout: int = 180):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(exe.parent)
    env["IGI_EXE"] = str(exe)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    capture = tmp_path / "viewer.bmp"
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(
        f"[{MODEL_NAME}]\n"
        "kind = model\n"
        f"asset = {MODEL_NAME}\n"
        f"model_dir = {MODEL_DIR}\n"
        f"model_file = {MODEL_FILE}\n"
    )
    proc = subprocess.run(
        [str(igi1), str(exe.parent), "--viewer", MODEL_NAME, "--ini", str(ini),
         "--frames", str(frames), "--capture", str(capture), "--shadow", str(shadow)],
        cwd=tmp_path, env=env, capture_output=True, text=True, timeout=timeout)
    return proc, capture


def test_shadow_copy_of_the_model_container_is_the_one_loaded(tmp_path: Path) -> None:
    exe = find_retail_exe()
    shadow = tmp_path / "shadow"
    shadow_file = shadow / MODEL_RELATIVE
    shadow_file.parent.mkdir(parents=True)
    shutil.copy2(exe.parent / MODEL_RELATIVE, shadow_file)

    proc, capture = _run_viewer(tmp_path, shadow, 2)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert "shadow directory" in output, output[-4000:]
    assert f"-> {shadow_file}" in output, output[-4000:]
    assert f"viewer: model '{MODEL_NAME}' loaded" in output, output[-4000:]
    assert capture.is_file(), output[-4000:]
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_a_broken_shadow_copy_wins_over_the_intact_install_copy(tmp_path: Path) -> None:
    shadow = tmp_path / "shadow"
    shadow_file = shadow / MODEL_RELATIVE
    shadow_file.parent.mkdir(parents=True)
    shadow_file.write_bytes(b"this is not a model container\n")

    proc, _ = _run_viewer(tmp_path, shadow, 2)
    output = proc.stdout + proc.stderr
    assert f"-> {shadow_file}" in output, output[-4000:]
    # The install's container is fine; only the shadow copy was read, and the
    # loader faults on it instead of loading the install's intact copy — so the
    # edited file is the one that won.
    assert proc.returncode != 0, output[-4000:]
    assert f"viewer: model '{MODEL_NAME}' loaded" not in output, output[-4000:]
