"""Game viewer: the `[viewer]` section's sound and status message.

Drives the real `igi1` binary with `--runtime <section>` against the retail game
folder.  `kind = sound` must resolve the named sound in the game's own sound
data and request it; a name that is not in the game data must resolve to
nothing, which proves the section value is what drives the lookup.

`kind = status` is asserted for its measured limit, not for a drawing: the HUD
status message needs the Game object and the LevelFlow a level creates, so a
level-less viewer reports the line and draws nothing (see
runtime/src/viewer_audio_status.c).
"""
from __future__ import annotations

import os
import subprocess
from pathlib import Path

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256
import pytest

pytestmark = pytest.mark.retail

SOUND_NAME = "ak47_loop"


def _section(tmp_path: Path, name: str, body: str) -> Path:
    ini = tmp_path / "viewer.ini"
    ini.write_text(f"[{name}]\n{body}\n")
    return ini


def _run_section(tmp_path: Path, section: str, body: str, frames: int = 3) -> subprocess.CompletedProcess:
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    game_dir = exe.parent
    if not (game_dir / "COMMON").is_dir():
        game_dir = Path.home() / "Downloads" / "IGI"
    env = dict(os.environ)
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    ini = _section(tmp_path, section, body)
    return subprocess.run(
        [str(igi1), str(game_dir), "--viewer", section, "--ini", str(ini),
         "--frames", str(frames), "--capture", str(tmp_path / "frame.bmp")],
        env=env, cwd=str(tmp_path), capture_output=True, text=True, timeout=180,
    )


def test_viewer_resolves_the_section_sound(tmp_path: Path):
    result = _run_section(tmp_path, "sound", f"kind = sound\nasset = {SOUND_NAME}")
    assert result.returncode == 0, result.stdout[-2000:] + result.stderr[-2000:]
    line = [l for l in result.stdout.splitlines() if f"sound '{SOUND_NAME}'" in l and "loaded sound" in l]
    assert line, result.stdout[-2000:]
    assert "loaded sound 00000000" not in line[0], line[0]
    assert "play request -> 1" in result.stdout, result.stdout[-2000:]


def test_unknown_sound_name_resolves_to_nothing(tmp_path: Path):
    result = _run_section(tmp_path, "sound", "kind = sound\nasset = no_such_sound_xyz")
    assert result.returncode == 0, result.stdout[-2000:] + result.stderr[-2000:]
    line = [l for l in result.stdout.splitlines() if "no_such_sound_xyz" in l and "loaded sound" in l]
    assert line and "loaded sound 00000000" in line[0], result.stdout[-2000:]


def test_status_message_reports_the_level_bound_limit(tmp_path: Path):
    result = _run_section(tmp_path, "status", "kind = status\nasset = Game Runtime ready")
    assert result.returncode == 0, result.stdout[-2000:] + result.stderr[-2000:]
    assert "blocked: no Game/LevelFlow" in result.stdout, result.stdout[-2000:]
