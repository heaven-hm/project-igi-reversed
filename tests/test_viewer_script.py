"""Game Runtime viewer: a section's script runs in the game's script VM.

A viewer section names a compiled script (`script = LOCAL:scripts/demo.qvm`);
the viewer runs it after `Modules_Open` and the display mode, before its frame
loop, then draws the section's model.  The image is read through the game's
file layer, so the script shadow directory's copy is the one that runs.  A
script that names a command that would boot a level (or start the menu flow) is
refused before the VM runs it: the Game Runtime shows assets, it never starts
the game.
"""
from __future__ import annotations

import os
import struct
import subprocess
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

# Needs the retail install and a built igi1 (the viewer opens a window), so it
# belongs to the exe-gated suite rather than the portable one.
pytestmark = pytest.mark.retail

MODEL_NAME = "mapcomputer"
MODEL_DIR = "LOCAL:MISSIONS/location0/COMMON/"
MODEL_FILE = "location0"


def _qvm_image(identifier: str | None, call: bool) -> bytes:
    """A minimal LOOP 8.5 QVM image: an optional `CALL` to one identifier.

    The code is `PUSHIIB <id>; CALL (); POP; BRK` (9 bytes) when a command is
    called, or `PUSH1; POP; BRK` (3 bytes) with no command at all.  Identifiers
    written without a call still land in the identifier table, so a refused
    command can be named by a script that would have called it.
    """
    identifiers = [identifier] if identifier else []
    offset_table = b"".join(struct.pack("<I", offset) for offset in [0] * len(identifiers))
    identifier_text = b"".join(name.encode("ascii") + b"\0" for name in identifiers)
    if call:
        assert identifiers, "a call needs an identifier"
        code = bytes([0x0D, 0x00, 0x18, 0, 0, 0, 0, 0x12, 0x00])
    else:
        code = bytes([0x10, 0x12, 0x00])
    of_itable = 60
    of_ivalue = of_itable + len(offset_table)
    of_stable = of_ivalue + len(identifier_text)
    of_ctable = of_stable
    header = bytearray(60)
    header[0:4] = b"LOOP"
    struct.pack_into("<II", header, 4, 8, 5)                       # version 8.5
    struct.pack_into("<I", header, 0x0C, of_itable)
    struct.pack_into("<I", header, 0x10, of_ivalue)
    struct.pack_into("<I", header, 0x14, len(offset_table))
    struct.pack_into("<I", header, 0x18, len(identifier_text))
    struct.pack_into("<I", header, 0x1C, of_stable)
    struct.pack_into("<I", header, 0x20, of_stable)
    struct.pack_into("<I", header, 0x24, 0)
    struct.pack_into("<I", header, 0x28, 0)
    struct.pack_into("<I", header, 0x2C, of_ctable)
    struct.pack_into("<I", header, 0x30, len(code))
    return bytes(header) + offset_table + identifier_text + code


def _write_section(ini: Path, script: str | None) -> None:
    lines = [
        "[demo]",
        "kind = model",
        f"asset = {MODEL_NAME}",
        f"model_dir = {MODEL_DIR}",
        f"model_file = {MODEL_FILE}",
        "frames = 2",
    ]
    if script is not None:
        lines.append(f"script = {script}")
    ini.write_text("\n".join(lines) + "\n")


def _game_dir(exe: Path) -> Path:
    """The game data folder: next to the US retail executable, else the local install."""
    for candidate in (exe.parent, Path.home() / "Downloads" / "IGI"):
        if (candidate / "MISSIONS").is_dir():
            return candidate
    raise AssertionError(f"game data folder not found next to {exe} or in ~/Downloads/IGI")


def _run_viewer(tmp_path: Path, ini: Path, shadow: Path | None, timeout: int = 180):
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    game_dir = _game_dir(exe)
    env = dict(os.environ)
    env["IGI_DIR"] = str(game_dir)
    env["IGI_EXE"] = str(exe)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    for key in ("IGI_SCRIPT_SHADOW", "IGI_SHADOW"):
        env.pop(key, None)
    args = [str(igi1), str(game_dir), "--viewer", "demo", "--ini", str(ini),
            "--frames", "2", "--logs"]
    if shadow is not None:
        args += ["--shadow", str(shadow)]
    proc = subprocess.run(args, cwd=tmp_path, env=env, capture_output=True, text=True,
                          timeout=timeout)
    return proc, proc.stdout + proc.stderr


def _shadow_script(tmp_path: Path, relative: str, image: bytes) -> Path:
    shadow = tmp_path / "edits"
    target = shadow / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(image)
    return shadow


def test_the_sections_script_runs_before_the_frame_loop(tmp_path: Path) -> None:
    shadow = _shadow_script(tmp_path, "scripts/demo.qvm", _qvm_image("Script_SetWarningLevel", call=False))
    ini = tmp_path / "igi1vm.ini"
    _write_section(ini, "LOCAL:scripts/demo.qvm")
    proc, output = _run_viewer(tmp_path, ini, shadow)
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: script 'LOCAL:scripts/demo.qvm' ran" in output
    assert f"viewer: model '{MODEL_NAME}' loaded" in output
    assert "viewer: frame 2/2 presented" in output


def test_a_script_that_boots_a_level_is_refused(tmp_path: Path) -> None:
    shadow = _shadow_script(tmp_path, "scripts/level.qvm", _qvm_image("Flow_RequestEvent", call=True))
    ini = tmp_path / "igi1vm.ini"
    _write_section(ini, "LOCAL:scripts/level.qvm")
    proc, output = _run_viewer(tmp_path, ini, shadow)
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: script 'LOCAL:scripts/level.qvm' refused - it calls Flow_RequestEvent" in output
    assert "the Game Runtime never boots a level or the menu flow" in output
    # The viewer still shows its asset: the refusal is not a failed run.
    assert f"viewer: model '{MODEL_NAME}' loaded" in output
    assert "viewer: frame 2/2 presented" in output


def test_the_shadow_directory_copy_of_the_script_wins(tmp_path: Path) -> None:
    # Without the shadow directory the named script does not exist in the game
    # folder: the runtime reports it cannot resolve the file.
    ini = tmp_path / "igi1vm.ini"
    _write_section(ini, "LOCAL:scripts/demo.qvm")
    proc, output = _run_viewer(tmp_path, ini, None)
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: script 'LOCAL:scripts/demo.qvm' refused" in output
    assert "cannot resolve the file" in output
    # With the shadow directory the edited image is the one that runs.
    shadow = _shadow_script(tmp_path, "scripts/demo.qvm", _qvm_image(None, call=False))
    proc, output = _run_viewer(tmp_path, ini, shadow)
    assert proc.returncode == 0, output[-4000:]
    assert "viewer: script 'LOCAL:scripts/demo.qvm' ran" in output


def test_runtime_list_shows_the_script_section(tmp_path: Path) -> None:
    ini = tmp_path / "igi1vm.ini"
    _write_section(ini, "LOCAL:scripts/demo.qvm")
    proc = subprocess.run([str(find_igi1_binary()), "runtime", "list", "--ini", str(ini)],
                          cwd=tmp_path, capture_output=True, text=True, timeout=30)
    assert proc.returncode == 0, proc.stderr
    assert "script=LOCAL:scripts/demo.qvm" in proc.stdout
