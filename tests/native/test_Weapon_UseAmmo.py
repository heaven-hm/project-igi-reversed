"""Differential test for Weapon_UseAmmo (US retail VA 0x004F2350).

Retail reads the use-ammo event index at 0x00A76C01, masks it to 8 bits, indexes the
0x00A96AE0 handler table by ``event * 0x180 + word[task + 0x1c]`` and calls the slot
with (task, &flag). AppContext_SethWnd records the task at 0x005C8BC4, and
Task_ClearPair writes through both argument pointers so the fixture observes the
task and that the flag pointer is a valid guest address. Three cases vary the event
byte and the task type.
"""
from __future__ import annotations

import struct

WEAPON = 0x00B35400
WEAPON_SIZE = 0x40
USE_AMMO_EVENT_GLOBAL = 0x00A76C01
HANDLER_TABLE = 0x00A96AE0
EVENT_STRIDE = 0x180
HANDLER_RECORDER = 0x0048F0E0
HANDLER_RECORDED = 0x005C8BC4
POINTER_WRITER = 0x00401F40


def _memory(event: int, task_type: int, handler: int) -> dict:
    slot = HANDLER_TABLE + ((event & 0xFF) * EVENT_STRIDE + task_type) * 4
    weapon = bytearray(WEAPON_SIZE)
    struct.pack_into("<H", weapon, 0x1C, task_type)
    return {
        WEAPON: bytes(weapon),
        USE_AMMO_EVENT_GLOBAL: struct.pack("<I", event),
        slot: struct.pack("<I", handler),
        HANDLER_RECORDED: struct.pack("<I", 0x0BADF00D),
    }


def test_Weapon_UseAmmo_dispatches_the_use_ammo_handler(h) -> None:
    assert h.emu.has_func("Weapon_UseAmmo"), "Weapon_UseAmmo left the active table"
    h.check("Weapon_UseAmmo", [WEAPON, 1], mem=_memory(5, 0x42, HANDLER_RECORDER),
            watch={HANDLER_RECORDED: 4})
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == WEAPON, f"handler must receive the weapon; got {recorded:#x}"


def test_Weapon_UseAmmo_passes_the_flag_pointer_to_the_handler(h) -> None:
    h.check("Weapon_UseAmmo", [WEAPON, 1], mem=_memory(0x2A, 0x1234, POINTER_WRITER),
            watch={WEAPON: 8})
    cleared = h.emu.read(WEAPON, 8)
    assert cleared == bytes(8), f"handler must write through the task pointer; got {cleared.hex()}"


def test_Weapon_UseAmmo_uses_the_event_byte_and_the_task_type(h) -> None:
    h.check("Weapon_UseAmmo", [WEAPON, 0], mem=_memory(0x33, 0x1001, HANDLER_RECORDER),
            watch={HANDLER_RECORDED: 4})
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == WEAPON, f"handler must receive the weapon; got {recorded:#x}"
