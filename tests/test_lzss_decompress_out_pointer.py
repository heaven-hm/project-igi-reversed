"""Lzss_Decompress must convert a host pointer before storing it out through its dst.

The `dst` out-parameter receives the advanced output cursor, which the body holds as a
host pointer inside the 4 GiB-aligned guest arena. The 32-bit guest slot must be written
through the explicit guest-address conversion, not by truncating the host pointer.
This guard runs without the retail executable; the differential evidence for the body is
the dedicated test and its golden vector recorded from the US retail oracle.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GUEST_ADDR = re.compile(r"\b(?:igi_guest_addr|igi_addr)\s*\(")


def test_Lzss_Decompress_converts_out_parameter_pointer() -> None:
    lines = [
        line.strip()
        for line in (ROOT / "src/lzss/Lzss_Decompress.c").read_text().splitlines()
    ]
    dest_store = [line for line in lines if line.startswith("*destination =")]
    assert dest_store, "Lzss_Decompress no longer writes the destination out-parameter"
    assert all(GUEST_ADDR.search(line) for line in dest_store), (
        f"Lzss_Decompress stores a host pointer through its out-parameter: {dest_store}"
    )
