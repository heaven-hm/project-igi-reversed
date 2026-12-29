"""Reversed Mods - Code below here updated to add mods to original game screenshot capture tests.

The screenshot path is glReadPixels -> PNG.  The GL read itself needs the game
window, so the portable test covers what can be proven headless: the PNG
encoder writes a decodable PNG (verified here with Python's zlib), and the
capture request / key / path state machine behaves.  A retail-marked test
checks the config keys through a headless igi1 run.
"""
from __future__ import annotations

import os
import shutil
import struct
import subprocess
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit.h"
#include "toolkit_png.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

int Task_GetCount(void)
{
    return 0;
}

int Human_GetState(void *human)
{
    (void)human;
    return 0;
}

char Human_IsCrouching(void *human)
{
    (void)human;
    return 0;
}

void Human_GetEyePos(double *out, void *human)
{
    (void)human;
    out[0] = out[1] = out[2] = out[3] = 0.0;
}

uint8_t Human_IsDead(int32_t human)
{
    (void)human;
    return 0;
}

void *Game_Get(void)
{
    return NULL;
}

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat;
    (void)sev;
    (void)fmt;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

int main(int argc, char **argv)
{
    if (argc < 3)
        return 2;
    const char *png_path = argv[1];
    const char *capture_dir = argv[2];

    /* A 3x2 RGBA image: four distinct pixels per row. */
    static const uint8_t image[] = {
        255, 0, 0, 255,   0, 255, 0, 255,   0, 0, 255, 255,
        10, 20, 30, 40,   50, 60, 70, 80,   90, 100, 110, 120,
    };
    check(toolkit_png_write_rgba(png_path, image, 3, 2) == 0, "PNG writer succeeds");
    check(toolkit_png_write_rgba(NULL, image, 3, 2) == -1, "null path is rejected");
    check(toolkit_png_write_rgba(png_path, NULL, 3, 2) == -1, "null pixels are rejected");
    check(toolkit_png_write_rgba(png_path, image, 0, 2) == -1, "empty width is rejected");
    check(toolkit_png_write_rgba("/nonexistent-directory/x.png", image, 3, 2) == -1,
          "unwritable path is rejected");

    /* Capture state: off by default, key match, request/take, path building. */
    check(!toolkit_capture_enabled(), "capture off by default");
    toolkit_capture_request();
    check(toolkit_capture_take_request() == 1, "armed request is taken once");
    check(toolkit_capture_take_request() == 0, "request is cleared after taking");
    g_rt_config.toolkit_capture_key[0] = '\0';
    check(toolkit_capture_key_dik() == 0x58, "default capture key is F12");
    snprintf(g_rt_config.toolkit_capture_key, sizeof(g_rt_config.toolkit_capture_key), "F8");
    check(toolkit_capture_key_dik() == 0x42, "configured capture key replaces F12");

    snprintf(g_rt_config.toolkit_capture_dir, sizeof(g_rt_config.toolkit_capture_dir), "%s",
             capture_dir);
    char path[1200];
    check(toolkit_capture_path(path, sizeof(path), 42u) == 0, "capture path is built");
    check(strstr(path, "toolkit_000042.png") != NULL, "path carries the zero-padded frame");
    check(strstr(path, capture_dir) == path, "path starts with capture_dir");
    check(toolkit_capture_path(path, 4, 1u) == -1, "short buffer is rejected");

    g_rt_config.toolkit_capture_dir[0] = '\0';
    check(toolkit_capture_path(path, sizeof(path), 7u) == 0 && strcmp(path, "./toolkit_000007.png") == 0,
          "empty capture_dir means the current directory");
    check(!toolkit_capture_enabled(), "capture still needs [toolkit] capture");
    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_capture = 1;
    check(toolkit_capture_enabled(), "capture enabled with both switches");

    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit capture checks passed\n");
    return 0;
}
"""


def _decode_png(data: bytes) -> tuple[int, int, bytes]:
    """Validate every chunk CRC and return (width, height, unfiltered RGBA bytes)."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    offset = 8
    width = height = 0
    idat = b""
    seen_end = False
    while offset < len(data):
        length = struct.unpack(">I", data[offset:offset + 4])[0]
        chunk_type = data[offset + 4:offset + 8]
        payload = data[offset + 8:offset + 8 + length]
        crc = struct.unpack(">I", data[offset + 8 + length:offset + 12 + length])[0]
        assert zlib.crc32(chunk_type + payload) & 0xFFFFFFFF == crc
        if chunk_type == b"IHDR":
            width, height, depth, colour, compression, filter_method, interlace = struct.unpack(
                ">IIBBBBB", payload
            )
            assert (depth, colour, compression, filter_method, interlace) == (8, 6, 0, 0, 0)
        elif chunk_type == b"IDAT":
            idat += payload
        elif chunk_type == b"IEND":
            seen_end = True
        offset += 12 + length
    assert seen_end
    raw = zlib.decompress(idat)
    assert len(raw) == height * (1 + width * 4)
    pixels = bytearray()
    for row in range(height):
        start = row * (1 + width * 4)
        assert raw[start] == 0, "filter byte is None"
        pixels += raw[start + 1:start + 1 + width * 4]
    return width, height, bytes(pixels)


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_png_encoder_and_capture_state(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_capture_harness.c"
    source.write_text(HARNESS_SOURCE)
    png_path = tmp_path / "capture.png"
    capture_dir = tmp_path / "shots"
    binary = tmp_path / "toolkit_capture_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_png.c"),
            str(ROOT / "runtime" / "src" / "toolkit.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary), str(png_path), str(capture_dir)],
                          capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit capture checks passed" in proc.stdout
    assert capture_dir.is_dir(), "capture_dir was created when the path was built"

    width, height, pixels = _decode_png(png_path.read_bytes())
    assert (width, height) == (3, 2)
    assert pixels == bytes([
        255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255,
        10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120,
    ])


@pytest.mark.retail
def test_toolkit_capture_config_is_parsed(tmp_path: Path) -> None:
    from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    config = tmp_path / "toolkit.ini"
    config.write_text(
        "[execution]\nmode = hybrid\n"
        "[toolkit]\nenabled = true\ncapture = true\ncapture_dir = shots\ncapture_key = F8\n"
    )
    env = dict(os.environ)
    for key in list(env):
        if key.startswith(("IGI_TOOLKIT", "IGI_LOG_", "IGI_CONFIG")) or key in ("IGI_EXEC_MODE", "IGI_NATIVE"):
            env.pop(key, None)
    env.update({
        "IGI_EXE": str(exe),
        "IGI_DIR": str(tmp_path),
        "IGI_PATH": str(tmp_path),
        "IGI_HEADLESS": "1",
        "IGI_DIFFTEST": "list",
    })
    proc = subprocess.run([str(igi1), f"--config={config}"], cwd=tmp_path, env=env,
                          capture_output=True, text=True, timeout=20)
    assert proc.returncode == 0, proc.stderr
    assert "capture=1 capture_dir='shots' capture_key='F8'" in proc.stderr
