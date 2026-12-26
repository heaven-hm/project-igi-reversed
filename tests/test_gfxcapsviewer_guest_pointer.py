"""GFXCapsViewer_GetCaps must convert a host pointer before storing it into guest memory.

The caps structure address (0x00A81028) is passed as the handler's argument and written
through the caller's out-parameter; both slots are 32-bit guest words. The body computes
that address as a host pointer inside the guest arena, so both stores go through
`igi_guest_addr` instead of relying on pointer truncation being the identity.
This guard runs without the retail executable; the differential evidence for the body is
the dedicated test and its golden vector recorded from the US retail oracle.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GUEST_ADDR = re.compile(r"\b(?:igi_guest_addr|igi_addr)\s*\(")
RAW_POINTER_STORE = re.compile(r"(?:arguments\[1\]\s*=\s*\{\s*|^\s*\*out\s*=\s*)&globalData_00a81028", re.M)


def _text() -> str:
    return (ROOT / "src/misc/GFXCapsViewer_GetCaps.c").read_text()


def test_GFXCapsViewer_GetCaps_converts_caps_pointer_at_both_stores() -> None:
    text = _text()
    assert GUEST_ADDR.search(text), "GFXCapsViewer_GetCaps does not convert the caps host pointer"
    assert not RAW_POINTER_STORE.search(text), (
        "GFXCapsViewer_GetCaps stores a raw host pointer for the caps structure"
    )
    assert re.search(r"uint32_t\s+arguments\[1\]\s*=\s*\{\s*caps_address\s*\}", text), (
        "the handler argument is not the converted caps address"
    )
    assert re.search(r"\*out\s*=\s*caps_address\s*;", text), (
        "the out-parameter is not written with the converted caps address"
    )
