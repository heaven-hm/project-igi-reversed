"""Dedicated differential test for TransparencyList_Render (US retail VA 0x00532140).

Source under test: src/transparencylist/TransparencyList_Render.c
US retail IGI.EXE v1.0, SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01.

Retail bumps two 0x10-byte frame records out of the frame arena, stamps each with a
transparency pass handle and the list address, submits them to render-queue slots 0 and
(count - 1), caches the list's iteration words at +0x74 and +0x78 into the render globals
and the two list link addresses at +0x70 and +0x6c into the globals it then clears through.
The fixture seeds the queue table, both pass handles and the frame cursor so the whole
sequence is comparable against the retail oracle.
"""
from __future__ import annotations

import struct

LIST = 0x00B10000
QUEUE_TABLE = 0x00B20000
QUEUE_COUNT = 0x00BCABE0
QUEUE_BASE = 0x00BCABE4
FRAME_CURSOR = 0x006E5B98
FRAME_HIGH_WATER = 0x006E5BA0
FRAME_ARENA = 0x00684118
PASS_MAIN = 0x00C28F90
PASS_SECOND = 0x00C28F94
RENDER_GLOBALS = 0x00A84620
QUEUE_ENTRY = 0x0C
QUEUE_SLOTS = 2


def _u32(value: int) -> bytes:
    return struct.pack("<I", value)


def test_TransparencyList_Render(h) -> None:
    mem = {
        LIST: bytes(0x80),
        QUEUE_TABLE: bytes(QUEUE_SLOTS * QUEUE_ENTRY),
        QUEUE_COUNT: _u32(QUEUE_SLOTS),
        QUEUE_BASE: _u32(QUEUE_TABLE),
        FRAME_CURSOR: _u32(FRAME_ARENA),
        FRAME_HIGH_WATER: _u32(0),
        PASS_MAIN: _u32(0x1111),
        PASS_SECOND: _u32(0x2222),
        RENDER_GLOBALS: bytes(0x18),
    }
    watch = {
        LIST: 0x80,
        QUEUE_TABLE: QUEUE_SLOTS * QUEUE_ENTRY,
        RENDER_GLOBALS: 0x18,
        FRAME_ARENA: 0x20,
    }
    result = h.check("TransparencyList_Render", [LIST], mem=mem, watch=watch)
    assert result.status == "IDENTICAL", result.status
    slot_words = struct.unpack(f"<{QUEUE_SLOTS * QUEUE_ENTRY // 4}I",
                               h.emu.read(QUEUE_TABLE, QUEUE_SLOTS * QUEUE_ENTRY))
    queued = slot_words[0::3]
    assert queued == (FRAME_ARENA, FRAME_ARENA + 0x10), f"render queue holds {queued}"
    links = struct.unpack("<II", h.emu.read(RENDER_GLOBALS + 0x0C, 8))
    assert links == (LIST + 0x70, LIST + 0x6C), f"render globals hold the link addresses {links}"
