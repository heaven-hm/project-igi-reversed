"""VM Runtime modes: `game` (a window) and `console` (headless, logs only).

The mode is selected by `--mode game|console` or by the section's `mode` key
(`--mode` wins, the default is `game`).  Console mode runs the same runtime
with no UI window: it sets IGI_HEADLESS before SDL initialises video, so no
window is created and the run logs the same lines as a windowed one.  These
portable checks pin the CLI, ini, boot and viewer wiring; the live runs are in
`tests/test_runtime_console.py`.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VM_HEADER = ROOT / "runtime/include/runtime_vm.h"
VM_SOURCE = ROOT / "runtime/src/runtime_vm.c"
CLI_HEADER = ROOT / "runtime/include/runtime_cli.h"
CLI_SOURCE = ROOT / "runtime/src/runtime_cli.c"
MAIN_SOURCE = ROOT / "runtime/src/main.c"
VIEWER_SOURCE = ROOT / "runtime/src/viewer.c"


def _ini_section(text: str, name: str) -> dict[str, str]:
    values: dict[str, str] = {}
    inside = False
    for raw_line in text.splitlines():
        line = raw_line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("["):
            inside = line.strip("[]").strip() == name
            continue
        if inside and "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    return values


def test_the_section_carries_a_mode_key_that_the_ini_parser_reads() -> None:
    header = VM_HEADER.read_text(encoding="utf-8")
    assert "RT_VM_MODE_MAX" in header, "runtime_vm.h has no mode buffer size"
    assert "char mode[RT_VM_MODE_MAX]" in header, "RtVmSection carries no mode key"
    assert "rt_vm_set_mode" in header, "the CLI cannot override the section's mode"
    parser = VM_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(key, "mode")' in parser, "the ini parser does not read the mode key"
    assert "void rt_vm_set_mode(const char *mode)" in parser


def test_the_cli_exposes_mode_game_and_console() -> None:
    header = CLI_HEADER.read_text(encoding="utf-8")
    assert "runtime_cli_mode" in header, "the resolved mode is not readable"
    assert "--mode game|console" in header, "the CLI surface does not name --mode game|console"
    source = CLI_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(value, "game") == 0 || strcmp(value, "console") == 0' in source, (
        "the CLI does not accept --mode game|console"
    )
    assert "rt_vm_set_mode(g_cli_mode)" in source, (
        "the CLI --mode override does not reach the section"
    )
    assert "--mode game|console" in source, "the usage text does not document --mode game|console"


def test_console_mode_runs_headless_before_sdl_starts() -> None:
    source = MAIN_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(runtime_display_mode(), "console") == 0' in source, (
        "the boot never checks for console mode"
    )
    console_block = source[source.index('strcmp(runtime_display_mode(), "console") == 0'):]
    block = console_block[: console_block.index("}")]
    assert "IGI_HEADLESS=1" in block, (
        "console mode does not set IGI_HEADLESS before the SDL platform starts"
    )
    assert source.index("IGI_HEADLESS=1") < source.index("win32_init(argc, argv)"), (
        "console mode sets IGI_HEADLESS after the window could already be created"
    )


def test_the_viewer_logs_its_mode_and_skips_a_headless_capture() -> None:
    source = VIEWER_SOURCE.read_text(encoding="utf-8")
    assert '"viewer: mode %s%s"' in source, "the viewer does not log the run's mode"
    assert "console mode has no rendered frame" in source, (
        "a console-mode capture is not reported as skipped"
    )
    assert re.search(r"!igi_is_headless\(\)\s*\)\s*\n\s*render_request_capture\(", source), (
        "the viewer still asks for a capture in headless mode"
    )


def test_the_shipped_ini_names_both_modes() -> None:
    text = (ROOT / "igi1vm.ini").read_text(encoding="utf-8")
    assert "mode = game" in text and "console" in text, "igi1vm.ini does not document the modes"
    human = _ini_section(text, "human")
    assert human.get("mode") == "game", f"the [human] section names no mode: {human}"
