"""Dedicated differential test for AlarmLight_Destroy (US retail VA 0x0043A5F0).

Source under test: src/world/AlarmLight_Destroy.c

Retail branches on the destroyed byte at object+0x1A1:

  * non-zero -- no call and no write (``already_destroyed``);
  * zero     -- Explosion_Spawn (0x00480FE0) with 16 arguments, the flag byte set
    to 1, VirModel_Find (0x004CEC10) over the name at object+0x150, and
    RigidDynCubeObj_SetModel (0x004C48D0) called with the object and the model
    (``live_destroy``).

``Explosion_Spawn`` is a non-active guest callee, so the live case crosses the C
trampoline in src_dispatch.c and the guest Explosion_Spawn -> Explosion_New
(0x004810A0) path. The fixture seeds the state that path reads:

  * Game_GetRandom (0x00416D20) returns ``[0x0057BABC] + 0x2C`` and Random_Float
    updates three dwords at that Random;
  * Explosion_New walks the human list at [0x005BDC24] (empty: no broadcast) and
    the model list at [0x00A4EC60] (empty: no model);
  * the CRT allocations are answered by the shared HEAP_IMPORT_STUBS table.

The fixture places its buffers at fixed guest addresses instead of taking heap
allocations: the live branch allocates a Task, and a heap page holding a
registered buffer would then compare those fresh allocations against the
oracle's zero page as an out-of-region effect.
"""
from __future__ import annotations

import struct

from tests.unicorn_oracle import HEAP_IMPORT_STUBS

OBJECT = 0x00B00000
OBJECT_SIZE = 0x1C0
FLAG_OFFSET = 0x1A1
RANDOM_STATE = 0x00B10000
HUMAN_LIST = 0x00B20000
MODEL_LOD = 0x00B30000
RANDOM_GLOBAL = 0x0057BABC
HUMAN_LIST_GLOBAL = 0x005BDC24
MODEL_LOD_GLOBAL = 0x00A4EC60
RANDOM_OFFSET_IN_STATE = 0x2C


def _live_memory(object_bytes: bytes) -> dict[int, bytes]:
    random_state = bytearray(0x100)
    struct.pack_into("<III", random_state, RANDOM_OFFSET_IN_STATE,
                     0x12345678, 0x9ABCDEF0, 0x0FEDCBA9)
    return {
        OBJECT: object_bytes,
        RANDOM_STATE: bytes(random_state),
        HUMAN_LIST: bytes(0x100),
        MODEL_LOD: bytes(0x100),
        RANDOM_GLOBAL: struct.pack("<I", RANDOM_STATE),
        HUMAN_LIST_GLOBAL: struct.pack("<I", HUMAN_LIST),
        MODEL_LOD_GLOBAL: struct.pack("<I", MODEL_LOD),
    }


def test_AlarmLight_Destroy_already_destroyed(h) -> None:
    obj = bytearray(OBJECT_SIZE)
    obj[FLAG_OFFSET] = 1
    res = h.check("AlarmLight_Destroy", args=[OBJECT], mem={OBJECT: bytes(obj)},
                  watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_live_destroy(h) -> None:
    obj = bytearray(OBJECT_SIZE)
    res = h.check("AlarmLight_Destroy", args=[OBJECT], mem=_live_memory(bytes(obj)),
                  watch={OBJECT: OBJECT_SIZE}, import_stubs=HEAP_IMPORT_STUBS)
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_flag_high_byte(h) -> None:
    obj = bytearray(OBJECT_SIZE)
    obj[FLAG_OFFSET] = 0xFF
    res = h.check("AlarmLight_Destroy", args=[OBJECT], mem={OBJECT: bytes(obj)},
                  watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_unaligned_destroyed(h) -> None:
    unaligned = OBJECT + 1
    obj = bytearray(OBJECT_SIZE)
    obj[FLAG_OFFSET] = 1
    res = h.check("AlarmLight_Destroy", args=[unaligned], mem={unaligned: bytes(obj)},
                  watch={unaligned: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Destroy_null_object_fault_parity(h) -> None:
    ref, _ = h.oracle.run(0x0043A5F0, [0], {}, 0, {}, None, None)
    assert ref.status == "FAULT", f"retail did not fault on a null object: {ref}"
    h.emu.reset()
    res = h.emu.diff("AlarmLight_Destroy", 0)
    assert res.status == "FAULT", f"C11 body must fault where retail does: {res}"
