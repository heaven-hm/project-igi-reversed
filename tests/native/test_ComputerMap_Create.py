"""Tripwire for ComputerMap_Create (retail VA 0x00469740).

The recovered body is not compiled into the bridge: the source bridge rejects it at the
`stack-frame-pseudo-locals` stage, so there is no active native to compare and no retail
differential can exist today. This file pins the one mechanical fact this change relies on:
the two Viewport setter calls carry the arguments retail pushes, so the narrowed prototypes
(``int8_t``/``uint8_t`` enabled) added for Viewport_SetDrawWorld and Viewport_SetList compile
without changing the surrounding logic. It never asserts a comparison it did not make.
"""
from __future__ import annotations

import re
from pathlib import Path


def _code_only(text: str) -> str:
    out, in_block = [], False
    for line in text.splitlines():
        if in_block:
            if "*/" in line:
                in_block = False
                line = line.split("*/", 1)[1]
            else:
                out.append("")
                continue
        if "/*" in line:
            head, tail = line.split("/*", 1)
            if "*/" in tail:
                line = head + tail.split("*/", 1)[1]
            else:
                in_block = True
                line = head
        out.append(line.split("//", 1)[0])
    return "\n".join(out)


def test_ComputerMap_Create_pins_the_viewport_call_arguments() -> None:
    source = Path(__file__).resolve().parents[2] / "src/menu/ComputerMap_Create.c"
    assert source.is_file(), "src/menu/ComputerMap_Create.c is missing"
    body = _code_only(source.read_text(errors="ignore"))
    assert re.search(r"Viewport_SetDrawWorld\(\s*camera\s*,\s*1\s*\)", body), (
        "src/menu/ComputerMap_Create.c must pass the enabled=1 flag retail pushes at 0x004697FE"
    )
    assert re.search(r"Viewport_SetList\(\s*camera\s*,\s*0\s*,\s*1\s*\)", body), (
        "src/menu/ComputerMap_Create.c must pass the three recovered arguments to Viewport_SetList"
    )
