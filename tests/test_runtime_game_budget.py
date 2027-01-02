"""The playable Game Runtime mode never ends on its own.

A `kind = game` run is the real game: it ends when its window is closed (or a
console run is stopped).  The section's `frames` and `seconds` keys are the
viewer sections' budgets and do not bound a playable run; only an explicit
`--frames` on the command line does (a capture run saves its picture and ends).
These portable checks pin the budget code in runtime/src/runtime_game.c; the
live proof is `test_a_playable_run_outlives_its_section_budget` in the
exe-gated suite.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME_SOURCE = ROOT / "runtime" / "src" / "runtime_game.c"


def _strip_c_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    return re.sub(r"//[^\n]*", "", source)


def _function_body(source: str, marker: str) -> str:
    start = source.index(marker)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace : index + 1]
    raise AssertionError(f"no balanced body for {marker}")


def test_a_playable_run_takes_its_frame_budget_only_from_the_cli_frames_flag() -> None:
    source = _strip_c_comments(GAME_SOURCE.read_text(encoding="utf-8"))
    configure = _function_body(source, "int rt_game_configure(void)")
    assert "g_game_frames = runtime_cli_frames();" in configure, (
        "the playable frame budget is not the explicit --frames flag"
    )
    assert "g_game_frames = section->frames" not in configure, (
        "the section's frames key still bounds a playable run"
    )
    assert "g_game_seconds" not in source, (
        "the playable run still carries a wall-clock (seconds) budget"
    )


def test_the_frame_tick_never_ends_an_unbounded_run() -> None:
    source = _strip_c_comments(GAME_SOURCE.read_text(encoding="utf-8"))
    tick = _function_body(source, "int rt_game_frame_tick(void)")
    assert re.search(r"if \(g_game_frames <= 0 && !g_game_capture\[0\]\)\s+return 0;", tick), (
        "the frame tick does not return early when the playable run has no budget"
    )
    assert "seconds_done" not in tick, "the playable frame tick still ends on elapsed seconds"
    # The only way the run ends is the loop flag the window's close also clears.
    assert "gRunning = 0;" in tick


def test_the_configured_section_budget_is_reported_as_ignored() -> None:
    source = _strip_c_comments(GAME_SOURCE.read_text(encoding="utf-8"))
    configure = _function_body(source, "int rt_game_configure(void)")
    assert "do not bound a playable" in configure, (
        "a section that carries frames/seconds is not logged as ignored"
    )
    assert "no budget (ends when its window is closed)" in configure, (
        "the unbounded playable run is not logged"
    )
