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
import re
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
BONE_MESH_MODEL = "005_01_1"
EMPTY_MODEL = "605_08_1"
MODEL_DIR = "LOCAL:MISSIONS/location0/COMMON/"
MODEL_FILE = "location0"
LEVEL_DIR = "LOCAL:MISSIONS/location0/LEVEL1/"
LEVEL_FILE = "LEVEL1"


def _bmp_distinct_colours(path: Path) -> int:
    """Count distinct RGB colours in a bottom-up 24- or 32-bit BMP (alpha ignored)."""
    data = path.read_bytes()
    offset = int.from_bytes(data[10:14], "little")
    width = int.from_bytes(data[18:22], "little", signed=True)
    height = int.from_bytes(data[22:26], "little", signed=True)
    bit_depth = int.from_bytes(data[28:30], "little")
    pixel_bytes = bit_depth // 8
    assert pixel_bytes in (3, 4), f"unexpected BMP bit depth {bit_depth}"
    stride = ((width * pixel_bytes + 3) // 4) * 4
    pixels = data[offset:]
    seen = set()
    for row in range(abs(height)):
        start = row * stride
        for column in range(width):
            pixel = start + column * pixel_bytes
            seen.add((pixels[pixel + 2], pixels[pixel + 1], pixels[pixel]))
    return len(seen)


def _find_game_dir(exe: Path) -> Path:
    """The game folder that holds the data next to the retail executable.

    The executable a build was configured with may live in a scratch folder
    that carries no game data (the brief's `-DIGI_EXE=~/.capy/work/jam-exe/IGI.EXE`);
    the viewer still needs the real data folder, so fall back to the usual
    install locations.
    """
    candidates = [exe.parent]
    for var in ("IGI_DIR", "IGI_PATH"):
        value = os.environ.get(var)
        if value:
            candidates.append(Path(value))
    candidates.append(Path.home() / "Downloads" / "IGI")
    for folder in candidates:
        if (folder / "MISSIONS").is_dir() and (folder / "IGI.EXE").is_file():
            return folder
    return exe.parent


def _run_viewer(tmp_path: Path, frames: int, timeout: int = 180, width: int = 0, height: int = 0,
                model: str = MODEL_NAME, model_dir: str = MODEL_DIR, model_file: str = MODEL_FILE):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    game_dir = _find_game_dir(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(game_dir)
    env["IGI_EXE"] = str(game_dir / "IGI.EXE")
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    capture = tmp_path / "viewer.bmp"
    ini = tmp_path / "igi1vm.ini"
    section = (
        f"[{model}]\n"
        "kind = model\n"
        f"asset = {model}\n"
        f"model_dir = {model_dir}\n"
        f"model_file = {model_file}\n"
    )
    if width > 0 and height > 0:
        section += f"width = {width}\nheight = {height}\n"
    ini.write_text(section)
    proc = subprocess.run(
        [str(igi1), str(game_dir), "--viewer", model, "--ini", str(ini),
         "--frames", str(frames), "--capture", str(capture)],
        cwd=tmp_path, env=env, capture_output=True, text=True, timeout=timeout)
    return proc, capture


def _bmp_size(path: Path) -> tuple[int, int]:
    data = path.read_bytes()
    width = int.from_bytes(data[18:22], "little", signed=True)
    height = int.from_bytes(data[22:26], "little", signed=True)
    return width, abs(height)


def test_viewer_loads_named_model_and_captures_frame(tmp_path: Path) -> None:
    proc, capture = _run_viewer(tmp_path, 2)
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


def test_viewer_capture_size_does_not_resize_the_display(tmp_path: Path) -> None:
    """The section's width/height size the capture, not the renderer.

    A 1280x960 section must keep the display mode the game's own config sets
    (not the section size; resizing the window doubled it to 5120x3840 on a
    Retina drawable and made the first frame cost tens of seconds) and still
    produce a 1280x960 capture.
    """
    proc, capture = _run_viewer(tmp_path, 3, timeout=90, width=1280, height=960)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    match = re.search(r"viewer: display mode set w (\d+) h (\d+)", output)
    assert match, output[-4000:]
    display_width, display_height = int(match.group(1)), int(match.group(2))
    assert (display_width, display_height) != (1280, 960), output[-4000:]
    assert (f"viewer: capture size 1280x960 (section; display mode stays "
            f"{display_width}x{display_height})") in output
    assert "viewer: display mode 1280x960 (section)" not in output
    assert capture.is_file(), output[-4000:]
    assert _bmp_size(capture) == (1280, 960)
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_draws_lightmapped_model(tmp_path: Path) -> None:
    """A type-3 (lightmapped) mesh draws a visible surface in the capture.

    `switch` has a type-3 mesh and no lightmap set (`obj+0xdc == 0`), so the
    game draws it through its no-lightmap path (`Direct3DRender_UploadLightmapMesh`
    returns because the mesh batch is already flushed). Its bounding radius is
    large (about 1212), so the viewer's auto-framed camera is what makes the
    mesh visible: the run must not fault and the frame must carry a shaded
    surface, not only the flat clear colour.
    """
    proc, capture = _run_viewer(tmp_path, 3, model=LIGHTMAPPED_MODEL)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{LIGHTMAPPED_MODEL}' loaded" in output
    assert "viewer: done (3 frames)" in output
    assert "CRASH sig=" not in output
    assert "fault_signal" not in output
    assert capture.is_file(), output[-4000:]
    assert capture.stat().st_size > 54
    assert _bmp_distinct_colours(capture) > 16, "the type-3 model drew no visible surface"


def test_viewer_draws_small_prop(tmp_path: Path) -> None:
    """A small prop draws: the object keeps its own model-view projection
    (object+0xec = 0), because the shared viewport view leaves 108_04_1 empty
    at every eye distance."""
    proc, capture = _run_viewer(tmp_path, 2, model=SMALL_MODEL)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{SMALL_MODEL}' loaded" in output
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_draws_level_mesh(tmp_path: Path) -> None:
    """A level mesh from the LEVEL1 container draws: the auto-frame clamps the
    eye distance to the renderer's own draw distance (210_01_1 draws at 6000
    and is gone at 8000)."""
    proc, capture = _run_viewer(tmp_path, 2, model=LEVEL_MODEL,
                                model_dir=LEVEL_DIR, model_file=LEVEL_FILE)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{LEVEL_MODEL}' loaded" in output
    assert _bmp_distinct_colours(capture) > 1, "the captured frame is a single flat colour"


def test_viewer_reports_a_bone_mesh_as_not_drawable(tmp_path: Path) -> None:
    """`005_01_1` is a bone-skeleton mesh (header format 1): the rigid draw
    path handles formats 0 and 3 only, so the viewer says so instead of
    presenting a cleared frame as if it had drawn."""
    proc, _capture = _run_viewer(tmp_path, 1, model=BONE_MESH_MODEL)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{BONE_MESH_MODEL}' mesh format 1," in output
    assert "is a bone-skeleton mesh (format 1)" in output


def test_viewer_reports_a_model_with_no_face_groups(tmp_path: Path) -> None:
    """`605_08_1` carries no face groups in the location0 container (count 0,
    zero complexity): there is nothing for the renderer to draw."""
    proc, _capture = _run_viewer(tmp_path, 1, model=EMPTY_MODEL)
    output = proc.stdout + proc.stderr
    assert proc.returncode == 0, output[-4000:]
    assert f"viewer: model '{EMPTY_MODEL}' mesh format 0, 0 face group(s)" in output
    assert "has no face groups in this container; nothing to draw" in output
