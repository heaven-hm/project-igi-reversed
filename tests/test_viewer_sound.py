"""Game viewer: a `kind = sound` section plays the section's sound alone.

Drives the real `igi1` binary with `--viewer <section>` against the retail game
folder.  The owner's rule for a sound section is that it loads and plays the
changed sound with no HUD and no model, logs what it did, exits 0, and needs no
captured frame.  A name that is not in the game's sound data must fail cleanly:
reported as not found, with no play requested and a normal exit.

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
OTHER_SOUND_NAME = "colt_shot_1"
UNKNOWN_SOUND_NAME = "no_such_sound_xyz"


def _section(tmp_path: Path, name: str, body: str) -> Path:
    tmp_path.mkdir(parents=True, exist_ok=True)
    ini = tmp_path / "viewer.ini"
    ini.write_text(f"[{name}]\n{body}\n")
    return ini


def _run_section(tmp_path: Path, section: str, body: str, frames: int = 3,
                 capture: Path | None = None) -> subprocess.CompletedProcess:
    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    game_dir = exe.parent
    if not (game_dir / "COMMON").is_dir():
        game_dir = Path.home() / "Downloads" / "IGI"
    env = dict(os.environ)
    env["IGI_DIR"] = str(game_dir)
    env["IGI_EXE"] = str(game_dir / "IGI.EXE")
    env["IGI_CONFIG"] = str(Path(__file__).resolve().parent / "fixtures" / "empty.ini")
    env.pop("IGI_HEADLESS", None)
    ini = _section(tmp_path, section, body)
    command = [str(igi1), str(game_dir), "--viewer", section, "--ini", str(ini),
               "--frames", str(frames)]
    if capture is not None:
        command += ["--capture", str(capture)]
    return subprocess.run(
        command, env=env, cwd=str(tmp_path), capture_output=True, text=True, timeout=180,
    )


def _loaded_sound(stdout: str, sound_name: str) -> str:
    for line in stdout.splitlines():
        if f"sound '{sound_name}'" in line and "loaded sound" in line:
            return line.rsplit("loaded sound ", 1)[1].strip()
    raise AssertionError(f"no 'loaded sound' line for {sound_name}:\n{stdout[-2000:]}")


def test_sound_section_plays_the_named_sound_with_no_hud_and_no_model(tmp_path: Path) -> None:
    result = _run_section(tmp_path, "sound", f"kind = sound\nasset = {SOUND_NAME}")
    output = result.stdout + result.stderr
    assert result.returncode == 0, output[-2000:]
    # The section selects the sound presentation only: no model, no message, no
    # HUD, and the run needs no captured frame.
    assert "| kind sound -> sound |" in output, output[-2000:]
    assert f"model '' sound '{SOUND_NAME}' message ''" in output, output[-2000:]
    assert "viewer: model '" not in output, output[-2000:]
    assert "viewer-hud:" not in output, output[-2000:]
    assert "viewer: capture" not in output, output[-2000:]
    assert not (tmp_path / "frame.bmp").exists(), "a sound section wrote a capture frame"
    # The section's sound is resolved in the game's sound data and played.
    assert _loaded_sound(result.stdout, SOUND_NAME) != "00000000", output[-2000:]
    assert f"sound '{SOUND_NAME}' play request -> 1" in output, output[-2000:]
    assert "viewer: done (3 frames)" in output, output[-2000:]


def test_changing_the_sound_name_changes_the_loaded_sound(tmp_path: Path) -> None:
    first = _run_section(tmp_path / "first", "sound", f"kind = sound\nasset = {SOUND_NAME}")
    second = _run_section(tmp_path / "second", "sound", f"kind = sound\nasset = {OTHER_SOUND_NAME}")
    assert first.returncode == 0, (first.stdout + first.stderr)[-2000:]
    assert second.returncode == 0, (second.stdout + second.stderr)[-2000:]
    first_sound = _loaded_sound(first.stdout, SOUND_NAME)
    second_sound = _loaded_sound(second.stdout, OTHER_SOUND_NAME)
    assert first_sound != "00000000" and second_sound != "00000000", (first_sound, second_sound)
    assert first_sound != second_sound, (
        f"the section changed the name but both resolved to {first_sound}"
    )


def test_unknown_sound_name_fails_cleanly(tmp_path: Path) -> None:
    result = _run_section(tmp_path, "sound", f"kind = sound\nasset = {UNKNOWN_SOUND_NAME}")
    output = result.stdout + result.stderr
    assert result.returncode == 0, output[-2000:]
    assert _loaded_sound(result.stdout, UNKNOWN_SOUND_NAME) == "00000000", output[-2000:]
    assert (
        f"sound '{UNKNOWN_SOUND_NAME}' not found in the game sound data; no play requested" in output
    ), output[-2000:]
    assert "play request ->" not in output, output[-2000:]
    assert "viewer: done (3 frames)" in output, output[-2000:]


def test_status_message_reports_the_level_bound_limit(tmp_path: Path) -> None:
    result = _run_section(tmp_path, "status", "kind = status\nasset = Game Runtime ready")
    assert result.returncode == 0, result.stdout[-2000:] + result.stderr[-2000:]
    assert "blocked: no Game/LevelFlow" in result.stdout, result.stdout[-2000:]
