"""Dedicated test for Explosion_Spawn (US retail VA 0x00480FE0).

Retail is a single basic block with no conditional branch: it draws three random
floats (Game_GetRandom 0x00416D20 -> Random_Float 0x004B4770, minus 0.5, 0.5 and
0.3) into three stack slots and calls Explosion_New (0x004810A0) with the 16
caller arguments plus the direction vector and the three constants 0x3FC90FDB,
0x43880000, 0x44AA0000. It returns 0.

The source bridge refuses the recovered body at `abi/uses-x87` (the `fsub` at
0x00480FEE), so Explosion_Spawn is not in the active dispatch table and the
golden corpus refuses a vector for an inactive symbol. There is therefore no
C11 comparison to run; the case below drives the retail machine code through the
Unicorn oracle with the state its callees read and pins the call it makes into
Explosion_New.

Calling AlarmLight_Destroy's live branch reaches this function through the C
trampoline in src_dispatch.c, and that call is what exposed the argument-width
defect: the permissive `uint32_t Explosion_Spawn();` declaration let a pointer
argument stay 64-bit and shifted the stack arguments past it. The caller-side
marshalling that fixes it is covered by tests/test_source_bridge.py.
"""
from __future__ import annotations

import json
import struct
from pathlib import Path

from tests.unicorn_oracle import HEAP_IMPORT_STUBS

REPO_ROOT = Path(__file__).resolve().parents[2]
REJECTIONS = REPO_ROOT / "build" / "gen" / "src_native_rejections.json"
GOLDEN = REPO_ROOT / "tests" / "golden" / "fx" / "Explosion_Spawn.json"

ADDRESS = 0x00480FE0
ENTRY_BLOCK = 0x00480FE0
CALLEE_BLOCK = 0x004810A0

OBJECT = 0x00B00000
OBJECT_SIZE = 0x1C0
RANDOM_STATE = 0x00B10000
HUMAN_LIST = 0x00B20000
MODEL_LOD = 0x00B30000
RANDOM_GLOBAL = 0x0057BABC
HUMAN_LIST_GLOBAL = 0x005BDC24
MODEL_LOD_GLOBAL = 0x00A4EC60
RANDOM_OFFSET_IN_STATE = 0x2C
SPRITE_NAME = 0x0053BC88

# The call AlarmLight_Destroy makes on its live branch: position, count, delay,
# unk50, radius, unk58, burnSize, unk68, unk6C, burn, sprite, sound, noiseType,
# noiseUnk8, noiseRadius, unk84.
CALLER_ARGS = [
    OBJECT + 0x20, 1, 0, 0x3D4CCCCD, 0x45800000, 0, 0x45000000, 5,
    2, 0, SPRITE_NAME, OBJECT + 0x180, 0x15, 2, 0x46A00000, 0,
]


def _regions() -> dict[int, bytes]:
    random_state = bytearray(0x100)
    struct.pack_into("<III", random_state, RANDOM_OFFSET_IN_STATE,
                     0x12345678, 0x9ABCDEF0, 0x0FEDCBA9)
    return {
        OBJECT: bytes(OBJECT_SIZE),
        RANDOM_STATE: bytes(random_state),
        HUMAN_LIST: bytes(0x100),
        MODEL_LOD: bytes(0x100),
        RANDOM_GLOBAL: struct.pack("<I", RANDOM_STATE),
        HUMAN_LIST_GLOBAL: struct.pack("<I", HUMAN_LIST),
        MODEL_LOD_GLOBAL: struct.pack("<I", MODEL_LOD),
    }


def test_Explosion_Spawn_retail_blocks_and_guest_call(h) -> None:
    blocks: set[int] = set()
    ref, _ = h.oracle.run(ADDRESS, CALLER_ARGS, _regions(), 0, {}, None,
                          HEAP_IMPORT_STUBS, blocks)
    assert ref.status == "OK", f"retail faulted: {ref.status} {ref.detail}"
    assert ref.eax == 0, f"retail return changed: eax={ref.eax:#x}"
    assert ENTRY_BLOCK in blocks, "the function's only basic block did not execute"
    assert CALLEE_BLOCK in blocks, "the body did not reach the Explosion_New call"


def test_Explosion_Spawn_is_bridge_rejected_tripwire() -> None:
    assert REJECTIONS.is_file(), f"{REJECTIONS} is missing; build the tree first"
    records = json.loads(REJECTIONS.read_text())["records"]
    record = next((r for r in records if r.get("function") == "Explosion_Spawn"), None)
    assert record is not None, (
        "Explosion_Spawn is no longer rejected: turn this file into a differential h.check test"
    )
    assert record["primary_reason"] == "uses-x87", (
        f"rejection reason changed to {record['primary_reason']!r}")
    assert not GOLDEN.is_file(), (
        f"{GOLDEN} exists for an inactive symbol; the golden corpus refuses a vector "
        "that cannot be replayed")
