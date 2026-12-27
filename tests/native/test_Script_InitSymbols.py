"""Dedicated differential test for Script_InitSymbols (US retail VA 0x004BACD0).

Source under test: src/script/Script_InitSymbols.c
US retail IGI.EXE v1.0, SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01.

Retail creates the 4,999-entry symbol table, clears the reference counters and links three
empty intrusive lists: the reference blocks at 0x00A43EA0, the free references at
0x00A43EB0 and the live references at 0x00A43E90, each head pointing at the sentinel in the
next dword and each sentinel's backlink pointing at its head. The link words are compared
against retail directly; the symbol table address is a heap block, so the stored word is
checked to be a guest address inside the C11 heap that carries the requested capacity.
"""
from __future__ import annotations

import struct

from tests.harness import SRC_HEAP_BASE, SRC_HEAP_SIZE
from tests.unicorn_oracle import HEAP_IMPORT_STUBS

SYMBOL_TABLE = 0x00A43E88
LIST_LINKS = 0x00A43E8C
LIST_LINKS_SPAN = 0x30
SYMBOL_CAPACITY = 4999


def test_Script_InitSymbols_links_the_symbol_lists(h) -> None:
    result = h.check(
        "Script_InitSymbols",
        [],
        watch={LIST_LINKS: LIST_LINKS_SPAN},
        import_stubs=HEAP_IMPORT_STUBS,
    )
    assert result.status == "IDENTICAL", result.status
    table = h.emu.u32(SYMBOL_TABLE)
    assert SRC_HEAP_BASE <= table < SRC_HEAP_BASE + SRC_HEAP_SIZE, (
        f"Script_InitSymbols stored {table:#010x}, which is not a guest address in the C11 heap"
    )
    capacity = struct.unpack("<I", h.emu.read(table + 4, 4))[0]
    assert capacity == SYMBOL_CAPACITY, f"symbol table capacity is {capacity}, not {SYMBOL_CAPACITY}"
