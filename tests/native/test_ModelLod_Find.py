"""Dedicated differential test for ModelLod_Find (retail VA 0x004CEE30).

Exactly one src function under test: ModelLod_Find (src/render/ModelLod_Find.c).
Retail reads the list root from 0x00A4EC60, iterates the outer chain at root+0 while
non-empty, and for each entry walks the chain held at root+0x28 comparing the lod name
at node+8. The last node of a chain (next word zero) is never compared.
"""
from __future__ import annotations

import struct

ROOT_PTR = 0x00A4EC60
ROOT = 0x00B00000
ENTRY = 0x00B01000
CHAIN = 0x00B02000
NODE2 = 0x00B03000
NODE3 = 0x00B04000
NAME1 = 0x00B05000
NAME2 = 0x00B05100
NAME3 = 0x00B05200
SEARCH = 0x00B06000


def _mem(search: bytes):
    cx = bytearray(0x30)
    struct.pack_into("<I", cx, 0, ENTRY)
    struct.pack_into("<I", cx, 0x28, CHAIN)
    mem = {
        ROOT_PTR: struct.pack("<I", ROOT),
        ROOT: bytes(cx),
        ENTRY: struct.pack("<I", 0),
        SEARCH: search + b"\x00",
    }
    for addr, nxt, name_addr, name in (
            (CHAIN, NODE2, NAME1, b"lod0"), (NODE2, NODE3, NAME2, b"lod1"),
            (NODE3, 0, NAME3, b"lod2")):
        mem[addr] = struct.pack("<III", nxt, 0, name_addr)
        mem[name_addr] = name + b"\x00"
    return mem


def test_ModelLod_Find_first_node(h) -> None:
    res = h.check("ModelLod_Find", [SEARCH], mem=_mem(b"lod0"))
    assert (res.eax & 0xFFFFFFFF) == CHAIN


def test_ModelLod_Find_second_node(h) -> None:
    res = h.check("ModelLod_Find", [SEARCH], mem=_mem(b"lod1"))
    assert (res.eax & 0xFFFFFFFF) == NODE2


def test_ModelLod_Find_miss(h) -> None:
    res = h.check("ModelLod_Find", [SEARCH], mem=_mem(b"absent"))
    assert res.eax == 0


ENTRY2 = 0x00B01100
CHAIN2 = 0x00B02100
NODE4 = 0x00B03100
NAME4 = 0x00B05300


def test_ModelLod_Find_second_entry_chain(h) -> None:
    # Retail advances the registry cursor to the entry it just scanned (0x004CEE85) and
    # reads that entry's +0x28 chain on the next pass, so the second entry is searched
    # through the first entry's chain pointer rather than the registry head's.
    root = bytearray(0x30)
    struct.pack_into("<I", root, 0, ENTRY)
    struct.pack_into("<I", root, 0x28, CHAIN)
    entry = bytearray(0x30)
    struct.pack_into("<I", entry, 0, ENTRY2)
    struct.pack_into("<I", entry, 0x28, CHAIN2)
    mem = {
        ROOT_PTR: struct.pack("<I", ROOT),
        ROOT: bytes(root),
        ENTRY: bytes(entry),
        ENTRY2: struct.pack("<I", 0),
        SEARCH: b"lod4\x00",
    }
    mem[CHAIN] = struct.pack("<III", NODE2, 0, NAME1)
    mem[NODE2] = struct.pack("<III", 0, 0, NAME2)
    mem[NAME1] = b"lod0\x00"
    mem[NAME2] = b"lod1\x00"
    mem[CHAIN2] = struct.pack("<III", NODE4, 0, NAME4)
    mem[NODE4] = struct.pack("<III", 0, 0, NAME3)
    mem[NAME4] = b"lod4\x00"
    mem[NAME3] = b"lod2\x00"
    res = h.check("ModelLod_Find", [SEARCH], mem=mem)
    assert (res.eax & 0xFFFFFFFF) == CHAIN2
