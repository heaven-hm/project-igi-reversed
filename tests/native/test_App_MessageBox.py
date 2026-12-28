"""Dedicated differential test for App_MessageBox (US retail VA 0x004988D0).

Retail shows the message through the Win32 MessageBoxA import with the caption
from AppContext_GetName and the window handle from AppContext_GethWnd.  The
runtime's message box hook is weak and absent from the differential harness, so
the body must take the retail MessageBoxA path and compare identical.  Two
guest texts and two caption/window seeds cover the argument plumbing; the
caption and handle globals are watched to confirm nothing is written.
"""
from __future__ import annotations

import struct

from tests.unicorn_oracle import IMPORT_STUBS

CAPTION_GLOBAL = 0x005C8BD4
WINDOW_GLOBAL = 0x005C8BC4
# The retail body calls USER32 MessageBoxA and ShowCursor; the oracle answers
# the two IAT slots with their stubs so the import call completes.
ORACLE_STUBS = {0x005331B0: IMPORT_STUBS[0x005331B0], 0x005331B8: IMPORT_STUBS[0x005331B8]}


def _seed(hh, message: bytes, caption: int, window: int):
    text = hh.alloc(message + b"\x00")
    hh.write(CAPTION_GLOBAL, struct.pack("<I", caption))
    hh.write(WINDOW_GLOBAL, struct.pack("<I", window))
    return (text,)


def test_App_MessageBox(h) -> None:
    cases = (
        (b"Fatal error:\n\ntest message", 0x0053B534, 0x00010001),
        (b"Warning:\n\nsecond message", 0, 0x00010002),
    )
    for message, caption, window in cases:
        h.check(
            "App_MessageBox",
            setup=lambda hh, m=message, c=caption, w=window: _seed(hh, m, c, w),
            watch={CAPTION_GLOBAL: 4, WINDOW_GLOBAL: 4},
            import_stubs=ORACLE_STUBS,
        )
