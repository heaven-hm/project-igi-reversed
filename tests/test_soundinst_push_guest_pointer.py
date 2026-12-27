"""SoundInst_Push must convert its node pointer before storing it into guest memory.

The body writes the pushed node's address into the previous head's next pointer and
into the caller's list head, and writes the old head into the node's own link. All
three slots are 32-bit guest words, while the node is a host pointer inside the 4
GiB-aligned guest arena, so the two pointer stores go through `igi_guest_addr`
instead of relying on pointer truncation being the identity.

This guard runs without the retail executable; the differential evidence for the
body is the dedicated test and its golden vector recorded from the US retail oracle.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GUEST_ADDR = re.compile(r"\b(?:igi_guest_addr|igi_addr)\s*\(")
RAW_NODE_STORE = re.compile(r"^\s*(?:\*\(\(uint32_t \*\)igi_ptr\(\(uintptr_t\)\(\*list\)\)\)|\*list)\s*=\s*text\s*;", re.M)


def _text() -> str:
    return (ROOT / "src/sound/SoundInst_Push.c").read_text()


def test_SoundInst_Push_converts_node_pointer_at_both_stores() -> None:
    text = _text()
    assert GUEST_ADDR.search(text), "SoundInst_Push does not convert the node host pointer"
    assert not RAW_NODE_STORE.search(text), (
        "SoundInst_Push stores the host node pointer into a guest slot"
    )
    assert re.search(r"node_address\s*=\s*\(uint32_t\)\s*igi_guest_addr\s*\([^;]*text", text), (
        "the node address is not derived from the node structure with igi_guest_addr"
    )
    assert re.search(
        r"\*\(\(uint32_t \*\)igi_ptr\(\(uintptr_t\)\(\*list\)\)\)\s*=\s*node_address\s*;",
        text,
    ), "the old head backlink store is not written with the converted node address"
    assert re.search(r"\*list\s*=\s*node_address\s*;", text), (
        "the list head out-parameter is not written with the converted node address"
    )
