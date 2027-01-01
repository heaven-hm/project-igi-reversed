"""Differential test for WeaponSlots_Set (US retail VA 0x004F2070).

Retail deselects the task in the slot through the state handler (0x00A76C03) and the
deselect handler (0x00A76C04), selects the incoming weapon through the state handler
and the select handler (0x00A76BFC), and stores the incoming task in the slot array.
The fixtures seed Gun_GetStateHandler as the state handler (it returns weapon+0xf4,
whose first byte retail clears or sets) and AppContext_SethWnd as the deselect/select
handler (it records the argument at 0x005C8BC4).
"""
from __future__ import annotations

import struct

SLOTS = 0x00B35400
OLD_WEAPON = 0x00B35600
NEW_WEAPON = 0x00B35800
WEAPON_SIZE = 0x200
STATE_EVENT_GLOBAL = 0x00A76C03
DESELECT_EVENT_GLOBAL = 0x00A76C04
SELECT_EVENT_GLOBAL = 0x00A76BFC
HANDLER_TABLE = 0x00A96AE0
EVENT_STRIDE = 0x180
STATE_OFFSET = 0xF4
STATE_HANDLER = 0x00478A80
HANDLER_RECORDER = 0x0048F0E0
HANDLER_RECORDED = 0x005C8BC4
STATE_EVENT = 3
DESELECT_EVENT = 5
SELECT_EVENT = 7


def _slot(event: int, task_type: int) -> int:
    return HANDLER_TABLE + (event * EVENT_STRIDE + task_type) * 4


def _weapon(task_type: int, selected: int) -> bytes:
    weapon = bytearray(WEAPON_SIZE)
    struct.pack_into("<H", weapon, 0x1C, task_type)
    weapon[STATE_OFFSET] = selected
    return bytes(weapon)


def _memory(slot_index: int, old_type: int, new_type: int, old_selected: int,
            new_selected: int) -> dict:
    slots = bytearray(12)
    if old_type:
        struct.pack_into("<I", slots, slot_index * 4, OLD_WEAPON)
    memory = {
        SLOTS: bytes(slots),
        OLD_WEAPON: _weapon(old_type, old_selected),
        NEW_WEAPON: _weapon(new_type, new_selected),
        STATE_EVENT_GLOBAL: bytes([STATE_EVENT]),
        DESELECT_EVENT_GLOBAL: struct.pack("<I", DESELECT_EVENT),
        SELECT_EVENT_GLOBAL: struct.pack("<I", SELECT_EVENT),
        HANDLER_RECORDED: struct.pack("<I", 0x0BADF00D),
    }
    if old_type:
        memory[_slot(STATE_EVENT, old_type)] = struct.pack("<I", STATE_HANDLER)
        memory[_slot(DESELECT_EVENT, old_type)] = struct.pack("<I", HANDLER_RECORDER)
    if new_type:
        memory[_slot(STATE_EVENT, new_type)] = struct.pack("<I", STATE_HANDLER)
        memory[_slot(SELECT_EVENT, new_type)] = struct.pack("<I", HANDLER_RECORDER)
    return memory


def _state(h, weapon: int) -> int:
    return h.emu.read(weapon + STATE_OFFSET, 1)[0]


def test_WeaponSlots_Set_deselects_the_old_weapon_and_selects_the_new_one(h) -> None:
    assert h.emu.has_func("WeaponSlots_Set"), "WeaponSlots_Set left the active table"
    h.check("WeaponSlots_Set", [SLOTS, 1, NEW_WEAPON],
            mem=_memory(1, 0x11, 0x22, 1, 0),
            watch={SLOTS: 12, OLD_WEAPON + STATE_OFFSET: 4,
                   NEW_WEAPON + STATE_OFFSET: 4, HANDLER_RECORDED: 4})
    stored = struct.unpack("<I", h.emu.read(SLOTS + 4, 4))[0]
    assert stored == NEW_WEAPON, f"slot 1 must hold the new weapon; got {stored:#x}"
    assert _state(h, OLD_WEAPON) == 0, "old weapon must be deselected"
    assert _state(h, NEW_WEAPON) == 1, "new weapon must be selected"
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == NEW_WEAPON, f"select handler must receive the new weapon; got {recorded:#x}"


def test_WeaponSlots_Set_clears_the_slot_without_a_new_weapon(h) -> None:
    h.check("WeaponSlots_Set", [SLOTS, 2, 0],
            mem=_memory(2, 0x11, 0, 1, 0),
            watch={SLOTS: 12, OLD_WEAPON + STATE_OFFSET: 4, HANDLER_RECORDED: 4})
    stored = struct.unpack("<I", h.emu.read(SLOTS + 8, 4))[0]
    assert stored == 0, f"slot 2 must be cleared; got {stored:#x}"
    assert _state(h, OLD_WEAPON) == 0, "old weapon must be deselected"
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == OLD_WEAPON, f"deselect handler must receive the old weapon; got {recorded:#x}"


def test_WeaponSlots_Set_selects_into_an_empty_slot(h) -> None:
    h.check("WeaponSlots_Set", [SLOTS, 1, NEW_WEAPON],
            mem=_memory(1, 0, 0x22, 0, 0),
            watch={SLOTS: 12, NEW_WEAPON + STATE_OFFSET: 4, HANDLER_RECORDED: 4})
    stored = struct.unpack("<I", h.emu.read(SLOTS + 4, 4))[0]
    assert stored == NEW_WEAPON, f"slot 1 must hold the new weapon; got {stored:#x}"
    assert _state(h, NEW_WEAPON) == 1, "new weapon must be selected"
    recorded = struct.unpack("<I", h.emu.read(HANDLER_RECORDED, 4))[0]
    assert recorded == NEW_WEAPON, f"select handler must receive the new weapon; got {recorded:#x}"
