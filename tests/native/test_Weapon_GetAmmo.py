"""Differential test for Weapon_GetAmmo (US retail VA 0x004F23D0).

Retail reads the get-ammo event index at 0x00A76C10, masks it to 8 bits, indexes the
0x00A96AE0 handler table by ``event * 0x180 + word[task + 0x1c]`` and calls the slot
with (task, out). The slot is seeded with the recording handler of the
Human_SendPosition fixture, whose recorded first argument proves the task reached it.
"""
from __future__ import annotations

import struct

TASK = 0x00B35400
OUTPUT = 0x00B35500
GET_AMMO_EVENT_GLOBAL = 0x00A76C10
HANDLER_TABLE = 0x00A96AE0
EVENT_STRIDE = 0x180
HANDLER_RECORDER = 0x0048F0E0
HANDLER_RECORDED = 0x005C8BC4
HANDLER_SENTINEL = 0x0BADF00D


def _memory(event: int, task_type: int) -> dict:
    slot = HANDLER_TABLE + ((event & 0xFF) * EVENT_STRIDE + task_type) * 4
    task = bytearray(0x40)
    struct.pack_into("<H", task, 0x1C, task_type)
    return {
        TASK: bytes(task),
        OUTPUT: bytes(4),
        GET_AMMO_EVENT_GLOBAL: struct.pack("<I", event),
        slot: struct.pack("<I", HANDLER_RECORDER),
        HANDLER_RECORDED: struct.pack("<I", HANDLER_SENTINEL),
    }


def test_Weapon_GetAmmo_dispatches_the_get_ammo_handler(h) -> None:
    assert h.emu.has_func("Weapon_GetAmmo"), "Weapon_GetAmmo left the active table"
    h.check("Weapon_GetAmmo", [TASK, OUTPUT], mem=_memory(5, 0x42),
            watch={HANDLER_RECORDED: 4})
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == TASK, f"handler must receive the task; got {recorded:#x}"


def test_Weapon_GetAmmo_uses_the_event_byte_and_the_task_type(h) -> None:
    h.check("Weapon_GetAmmo", [TASK, OUTPUT], mem=_memory(0x2A, 0x1234),
            watch={HANDLER_RECORDED: 4})
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == TASK, f"handler must receive the task; got {recorded:#x}"
