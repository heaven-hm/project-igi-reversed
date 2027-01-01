"""Game viewer: load a named model with the game's own loader and draw it.

Drives the real `igi1` binary with `--viewer <name> --ini <file> --frames <n>
--capture <file>` against the US retail game folder; the `[<name>]` block names the
model and the `.mtp` container it lives in (`model_dir`, `model_file`).  The model is the
`mapcomputer` mesh inside the mission container `LOCAL:MISSIONS/location0/COMMON/location0`:
a plain (non-lightmapped) model, so it draws through the shim's Direct3D path without
needing a lightmap upload.

Needs the retail executable and the game data (the viewer opens the game's own window, so
it also needs a display).
"""
from __future__ import annotations

import os
import subprocess
from pathlib import Path

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256
import pytest

# Requires the retail IGI.EXE and a built igi1, so it belongs to the exe-gated suite rather
# than the portable one CI can always run.
pytestmark = pytest.mark.retail

MODEL_NAME = "mapcomputer"
LIGHTMAPPED_MODEL = "switch"
SMALL_MODEL = "108_04_1"
LEVEL_MODEL = "210_01_1"
MODEL_DIR = "LOCAL:MISSIONS/location0/COMMON/"
MODEL_FILE = "location0"
LEVEL_DIR = "LOCAL:MISSIONS/location0/LEVEL1/"
LEVEL_FILE = "LEVEL1"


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


def _run_viewer(tmp_path: Path, model: str, frames: int, timeout: int = 180,
                model_dir: str = MODEL_DIR, model_file: str = MODEL_FILE):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(exe.parent)
    env["IGI_EXE"] = str(exe)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    capture = tmp_path / "viewer.bmp"
    ini = tmp_path / f"{model}.ini"
    ini.write_text(
        f"[{model}]\n"
        "kind = model\n"
        f"asset = {model}\n"
        f"model_dir = {model_dir}\n"
        f"model_file = {model_file}\n"
    )
    proc = subprocess.run(
        [str(igi1), str(exe.parent), "--viewer", model, "--ini", str(ini),
         "--frames", str(frames), "--capture", str(capture)],
        cwd=tmp_path, env=env, capture_output=True, text=True, timeout=timeout)
    return proc, capture


def test_viewer_loads_named_model_and_captures_frame(tmp_path: Path) -> None:
    proc, capture = _run_viewer(tmp_path, MODEL_NAME, 2)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{MODEL_NAME}' loaded" in output
    assert "viewer: Game_SetDisplayMode (Direct3D device)" in output
    assert "viewer: display mode set" in output
    assert f"viewer: ModelFile_Load('{MODEL_DIR}{MODEL_FILE}')" in output
    assert f"viewer: VirModel_Find('{MODEL_NAME}')" in output
    assert "Display can only be opened once" not in output, output[-4000:]
    assert capture.is_file(), output[-4000:]
    assert capture.stat().st_size > 54
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_draws_lightmapped_model(tmp_path: Path) -> None:
    """A type-3 (lightmapped) mesh draws too: the lightmap mesh upload the
    renderer needs is set up by the load, and a fault in
    Direct3DRender_UploadLightmapMesh on obj+0xdc == 0 leaves a black frame."""
    proc, capture = _run_viewer(tmp_path, LIGHTMAPPED_MODEL, 2)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{LIGHTMAPPED_MODEL}' loaded" in output
    assert capture.is_file(), output[-4000:]
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_draws_small_prop(tmp_path: Path) -> None:
    """A small prop draws: the object keeps its own model-view projection
    (object+0xec = 0), because the shared viewport view leaves 108_04_1 empty
    at every eye distance."""
    proc, capture = _run_viewer(tmp_path, SMALL_MODEL, 2)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{SMALL_MODEL}' loaded" in output
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_draws_level_mesh(tmp_path: Path) -> None:
    """A level mesh from the LEVEL1 container draws: the auto-frame clamps the
    eye distance to the renderer's own draw distance (210_01_1 draws at 6000
    and is gone at 8000)."""
    proc, capture = _run_viewer(tmp_path, LEVEL_MODEL, 2,
                                model_dir=LEVEL_DIR, model_file=LEVEL_FILE)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{LEVEL_MODEL}' loaded" in output
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"
