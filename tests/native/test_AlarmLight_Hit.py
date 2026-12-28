"""Dedicated differential test for AlarmLight_Hit (US retail VA 0x0043A5E0).

Source under test: src/world/AlarmLight_Hit.c

Retail is a two-instruction forwarding thunk: push the alarm light and call
AlarmLight_Destroy (0x0043A5F0). The live branch of the callee runs the
AlarmLight_Hit -> AlarmLight_Destroy -> Explosion_Spawn (0x00480FE0) ->
Explosion_New (0x004810A0) chain that crashed on level 8 when a gunshot hit an
alarm light.

The crash was a committed-source argument-width defect: AlarmLight_Destroy
passed the host string macro ``string_1009_01_1_0053bc88`` (the C11 spelling of
retail's ``push 0x53bc88``) to the unprototyped ``Explosion_Spawn`` declaration.
On arm64 that 64-bit pointer took two guest stack slots, so the sprite and every
later argument shifted: Explosion_New read the sound pointer as the high half of
g_mem (0x70) and its ``repne scasb`` over the sound string faulted. The fix
passes the retail guest address ``0x0053bc88u`` as a 32-bit value.

The live case replays that call with the crash's own argument set (the position
block at object+0x20, the sound name at object+0x180, and the 16 constants
AlarmLight_Destroy pushes into Explosion_Spawn). The fixture seeds the state the
chain reads:

  * Game_GetRandom (0x00416D20) returns ``[0x0057BABC] + 0x2C`` and Random_Float
    updates three dwords at that Random;
  * Explosion_New walks the human list at [0x005BDC24] (empty: no broadcast) and
    the model list at [0x00A4EC60] (empty: no model);
  * the CRT allocations are answered by the shared HEAP_IMPORT_STUBS table.

The buffers sit at fixed guest addresses so the Task allocation Explosion_New
makes is not compared as an out-of-region effect.
"""
from __future__ import annotations

import struct
from pathlib import Path

from tests.unicorn_oracle import HEAP_IMPORT_STUBS

REPO_ROOT = Path(__file__).resolve().parents[2]
DESTROY_SOURCE = REPO_ROOT / "src" / "world" / "AlarmLight_Destroy.c"

OBJECT = 0x00B00000
OBJECT_SIZE = 0x1C0
FLAG_OFFSET = 0x1A1
POSITION_OFFSET = 0x20
SOUND_OFFSET = 0x180
SOUND_NAME = b"alarm_explode\x00"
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


def _alarm_light(destroyed: int = 0) -> bytearray:
    obj = bytearray(OBJECT_SIZE)
    struct.pack_into("<6f", obj, POSITION_OFFSET,
                     18.5, -4.25, 32.0, 0.0, 12.0, 0.5)
    obj[SOUND_OFFSET:SOUND_OFFSET + len(SOUND_NAME)] = SOUND_NAME
    obj[FLAG_OFFSET] = destroyed
    return obj


def test_AlarmLight_Hit_already_destroyed(h) -> None:
    obj = _alarm_light(destroyed=1)
    res = h.check("AlarmLight_Hit", args=[OBJECT], mem={OBJECT: bytes(obj)},
                  watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Hit_live_destroy(h) -> None:
    obj = _alarm_light(destroyed=0)
    res = h.check("AlarmLight_Hit", args=[OBJECT], mem=_live_memory(bytes(obj)),
                  watch={OBJECT: OBJECT_SIZE}, import_stubs=HEAP_IMPORT_STUBS)
    assert res.status == "IDENTICAL"


def test_AlarmLight_Hit_flag_high_byte(h) -> None:
    obj = _alarm_light(destroyed=0xFF)
    res = h.check("AlarmLight_Hit", args=[OBJECT], mem={OBJECT: bytes(obj)},
                  watch={OBJECT: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Hit_unaligned_destroyed(h) -> None:
    unaligned = OBJECT + 1
    obj = _alarm_light(destroyed=1)
    res = h.check("AlarmLight_Hit", args=[unaligned], mem={unaligned: bytes(obj)},
                  watch={unaligned: OBJECT_SIZE})
    assert res.status == "IDENTICAL"


def test_AlarmLight_Hit_null_object_fault_parity(h) -> None:
    ref, _ = h.oracle.run(0x0043A5E0, [0], {}, 0, {}, None, None)
    assert ref.status == "FAULT", f"retail did not fault on a null object: {ref}"
    h.emu.reset()
    res = h.emu.diff("AlarmLight_Hit", 0)
    assert res.status == "FAULT", f"C11 body must fault where retail does: {res}"


def test_AlarmLight_Destroy_passes_guest_sprite_address() -> None:
    """The committed body must pass retail's 32-bit immediate, not the host macro.

    A clean configure rewrites the call with `(uint32_t)` casts, which hides the
    defect on a stale build; the source itself has to hold the guest address so
    an un-reconfigured compile cannot widen the argument to a 64-bit host pointer
    and shift every following Explosion_Spawn argument.
    """
    source = DESTROY_SOURCE.read_text()
    start = source.index("Explosion_Spawn(")
    call = source[start:source.index(");", start) + 2]
    assert "0x0053bc88" in call, (
        "AlarmLight_Destroy must pass the sprite guest address 0x0053bc88 as a "
        "32-bit value; a host pointer macro widens the slot and shifts the "
        "Explosion_Spawn arguments"
    )
    assert "string_1009_01_1_0053bc88" not in call
