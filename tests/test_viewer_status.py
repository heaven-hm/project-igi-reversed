"""Game viewer: a `kind = status` section shows the game's own status message.

The section's `asset` is the message id in the game's LANGUAGE:messages.res
resource. The viewer applies the game's config (which sets the LANGUAGE alias
the message resource load needs), loads the resource, and draws the message
through the game's own status screen and status-message natives. The text is
the retail resource's text for that id, not a string the viewer supplied.

The capture is checked for the text pixels in the message's top-left band and
the two sections use different ids so a fixed drawing cannot pass.
"""
from __future__ import annotations

import os
import subprocess
from pathlib import Path

from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256
from tests.viewer_image import image_stats, read_image
import pytest


MESSAGE_ID = "SECURITYBUILDING_TITLE"
MESSAGE_TEXT = "Security Building."
OTHER_MESSAGE_ID = "GARAGE_TITLE"
OTHER_MESSAGE_TEXT = "Small Garage."
FRAMES = 60
TEXT_BAND_WIDTH = 220
TEXT_BAND_HEIGHT = 60
MIN_TEXT_PIXELS = 200


def _run_status(tmp_path: Path, message_id: str) -> tuple[subprocess.CompletedProcess, Path]:
    tmp_path.mkdir(parents=True, exist_ok=True)
    ini = tmp_path / "viewer.ini"
    ini.write_text(f"[status]\nkind = status\nasset = {message_id}\n")
    capture = tmp_path / "status.png"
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
    command = [str(igi1), str(game_dir), "--viewer", "status", "--ini", str(ini),
               "--frames", str(FRAMES), "--capture", str(capture)]
    result = subprocess.run(
        command, env=env, cwd=str(tmp_path), capture_output=True, text=True, timeout=180,
    )
    return result, capture


def _text_pixels(capture: Path) -> int:
    image = read_image(capture)
    pixels = 0
    for y in range(TEXT_BAND_HEIGHT):
        for x in range(TEXT_BAND_WIDTH):
            red, green, blue = image.pixel(x, y)
            if green > red + 10 and green > blue + 10:
                pixels += 1
    return pixels


def _top_band(capture: Path) -> list[tuple[int, int, int]]:
    image = read_image(capture)
    return [image.pixel(x, y) for y in range(TEXT_BAND_HEIGHT) for x in range(TEXT_BAND_WIDTH)]


@pytest.mark.retail
def test_status_section_loads_the_message_resource_and_draws_it(tmp_path: Path) -> None:
    result, capture = _run_status(tmp_path, MESSAGE_ID)
    output = result.stdout + result.stderr
    # A missing LANGUAGE alias fails this resource load with
    # `Illegal device name in path: "LANGUAGE:messages.res"` and rc=1.
    assert result.returncode == 0, output[-2000:]
    assert "Illegal device name" not in output, output[-2000:]
    assert f'message id {MESSAGE_ID!r} shows "{MESSAGE_TEXT}"' in output, output[-2000:]
    assert "viewer: done (60 frames)" in output, output[-2000:]

    assert capture.exists() and capture.stat().st_size > 0
    stats = image_stats(read_image(capture))
    assert stats.distinct_colours >= 16, stats
    assert _text_pixels(capture) >= MIN_TEXT_PIXELS, (
        "the capture has no visible message text in the message band"
    )


@pytest.mark.retail
def test_status_section_message_text_comes_from_the_section_id(tmp_path: Path) -> None:
    first, first_capture = _run_status(tmp_path / "first", MESSAGE_ID)
    second, second_capture = _run_status(tmp_path / "second", OTHER_MESSAGE_ID)
    first_output = first.stdout + first.stderr
    second_output = second.stdout + second.stderr
    assert first.returncode == 0, first_output[-2000:]
    assert second.returncode == 0, second_output[-2000:]
    assert f'message id {MESSAGE_ID!r} shows "{MESSAGE_TEXT}"' in first_output, first_output[-2000:]
    assert (
        f'message id {OTHER_MESSAGE_ID!r} shows "{OTHER_MESSAGE_TEXT}"' in second_output
    ), second_output[-2000:]
    assert _text_pixels(first_capture) >= MIN_TEXT_PIXELS
    assert _text_pixels(second_capture) >= MIN_TEXT_PIXELS
    assert _top_band(first_capture) != _top_band(second_capture), (
        "two different message ids rendered the same pixels"
    )


def test_status_path_applies_the_config_before_loading_the_message_resource() -> None:
    source = (
        Path(__file__).resolve().parent.parent / "runtime/src/viewer_audio_status.c"
    ).read_text()
    config_apply = source.index('viewer_call("Config_Apply"')
    message_load = source.index('viewer_call("StatusMessages_Load"')
    assert config_apply < message_load, (
        "the status path loads LANGUAGE:messages.res before Config_Apply sets the alias"
    )
    assert 'viewer_call("StatusMessageScreen_AddMessage"' in source
    assert 'viewer_call("StatusMessageScreen_Draw"' in source
    assert "DebugText_" not in source
