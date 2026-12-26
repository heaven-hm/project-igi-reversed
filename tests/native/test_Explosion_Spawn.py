"""Dedicated test for Explosion_Spawn (US retail VA 0x00480FE0).

Retail is a single basic block with no conditional branch: it draws three random
floats (Game_GetRandom 0x00416D20 -> Random_Float 0x004B4770, then each result
minus 0.5, 0.5 and 0.3) into three stack locals and calls Explosion_New
(0x004810A0) with 16 caller arguments plus the four constants 0x3FC90FDB,
0x43880000, 0x44AA0000 and the address of the first local. It returns 0.

Why this is a retail-oracle scenario and not a C11 differential case
--------------------------------------------------------------------
The bridge refuses the recovered body at ``abi/uses-x87`` (the body's ``fsub``
at 0x00480FEE), so the C11 implementation is not in the dispatch table:
``h.check("Explosion_Spawn", ...)`` raises NativeNotActive and no golden vector
may be recorded for it (the corpus validator refuses a vector whose symbol is not
active). The cases below therefore drive the retail machine code in the Unicorn
oracle and pin what retail actually does -- the return value, the basic block it
executes, and the guest call into Explosion_New -- with the state its callees
read:

  * Game_GetRandom returns ``[0x0057BABC] + 0x2C`` and Random_Float mutates the
    three dwords at that Random (0x0057BABC -> seeded Random block);
  * Explosion_New walks the human list at [0x005BDC24] (empty: nothing to
    broadcast) and the model list at [0x00A4EC60] (empty: no model);
  * the CRT allocations are answered by the shared HEAP_IMPORT_STUBS table.

The tripwire case pins the bridge rejection, so the day the x87 lane activates
the body this file fails loudly and the retail scenario is turned into a
differential ``h.check`` case with a recorded vector.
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

# The call AlarmLight_Destroy makes, which is how the live crash reached this
# function: position, count, delay, unk50, radius, unk58, burnSize, unk68,
# unk6C, burn, sprite, sound, noiseType, noiseUnk8, noiseRadius, unk84.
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
    assert record is not None, "Explosion_Spawn is no longer rejected: turn this file into a differential h.check test"
    assert record["primary_reason"] == "uses-x87", (
        f"rejection reason changed to {record['primary_reason']!r}")
    assert not GOLDEN.is_file(), (
        f"{GOLDEN} exists for an inactive symbol; the golden corpus refuses a vector that cannot be replayed")
