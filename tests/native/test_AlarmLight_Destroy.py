"""Dedicated differential test for AlarmLight_Destroy (US retail VA 0x0043A5F0).

One src function under test: ``AlarmLight_Destroy`` (src/world/AlarmLight_Destroy.c).
Retail branches on the destroyed byte at object+0x1A1:

  * non-zero -- the object is already destroyed: no call and no write
    (``already_destroyed``, ``flag_high_byte``, ``unaligned_destroyed``);
  * zero     -- Explosion_Spawn (0x00480FE0) with 16 arguments, the flag byte set
    to 1, VirModel_Find (0x004CEC10) over the name at object+0x150, and
    RigidDynCubeObj_SetModel (0x004C48D0) called with the object and the found
    model (``live_destroy``).

Every callee runs for real on both sides; none is faked. The live branch needs
the state the callees read, so the fixture seeds it:

  * Game_GetRandom (0x00416D20) returns ``[0x0057BABC] + 0x2C`` and Random_Float
    updates three dwords at that Random. With the pointer left at zero the guest
    Explosion_Spawn dereferences guest address 0x2C and faults, so the fixture
    points 0x0057BABC at a seeded 0x100-byte Random block.
  * Explosion_New (0x004810A0) calls HumanAI_Broadcast (0x00450CE0), which
    walks the human list behind [0x005BDC24]; an empty list (count 0) makes the
    broadcast return without calling any AI method.
  * VirModel_Find (0x004CEC10) -> ModelLod_Find (0x004CEE30) walks the model
    list rooted at [0x00A4EC60]; an empty list returns 0.
  * The retail path allocates through the CRT, so the retail oracle answers
    HeapAlloc from the shared HEAP_IMPORT_STUBS table (h.check import_stubs).

The null object is the argument-boundary fault cell: retail faults reading
object+0x1A1 and the C11 body must fault on the same input rather than return.
"""
from __future__ import annotations

import struct

from tests.unicorn_oracle import HEAP_IMPORT_STUBS

OBJECT_SIZE = 0x1C0
FLAG_OFFSET = 0x1A1
OBJECT = 0x00B00000
RANDOM_GLOBAL = 0x0057BABC
HUMAN_LIST_GLOBAL = 0x005BDC24
MODEL_LOD_GLOBAL = 0x00A4EC60
RANDOM_OFFSET_IN_STATE = 0x2C


def _random_state(e) -> None:
    block = e.alloc(0x100)
    e.write(block + RANDOM_OFFSET_IN_STATE,
            struct.pack("<III", 0x12345678, 0x9ABCDEF0, 0x0FEDCBA9))
    e.write(RANDOM_GLOBAL, struct.pack("<I", block))
    e.write(HUMAN_LIST_GLOBAL, struct.pack("<I", e.alloc(bytes(0x100))))
    e.write(MODEL_LOD_GLOBAL, struct.pack("<I", e.alloc(bytes(0x100))))


def _object(flag: int) -> bytes:
    blob = bytearray(OBJECT_SIZE)
    blob[FLAG_OFFSET] = flag
    return bytes(blob)


def test_AlarmLight_Destroy_already_destroyed(h) -> None:
    mem = {OBJECT: _object(1)}
    res = h.check("AlarmLight_Destroy", args=[OBJECT], mem=mem, watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_flag_high_byte(h) -> None:
    mem = {OBJECT: _object(0xFF)}
    res = h.check("AlarmLight_Destroy", args=[OBJECT], mem=mem, watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_unaligned_destroyed(h) -> None:
    unaligned = OBJECT + 1
    mem = {unaligned: _object(1)}
    res = h.check("AlarmLight_Destroy", args=[unaligned], mem=mem, watch={unaligned: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_live_destroy(h) -> None:
    def setup(e):
        _random_state(e)
        return [OBJECT]

    res = h.check(
        "AlarmLight_Destroy",
        setup=setup,
        mem={OBJECT: _object(0)},
        watch={OBJECT: OBJECT_SIZE},
        import_stubs=HEAP_IMPORT_STUBS,
    )
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_null_object_fault_parity(h) -> None:
    ref, _ = h.oracle.run(0x0043A5F0, [0], {}, 0, {}, None, None)
    assert ref.status == "FAULT", f"retail did not fault on a null object: {ref}"
    h.emu.reset()
    res = h.emu.diff("AlarmLight_Destroy", 0)
    assert res.status == "FAULT", f"C11 body must fault where retail does: {res}"
