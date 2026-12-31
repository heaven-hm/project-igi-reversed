"""Differential test for HumanPlayer_WeaponMedipackRun (US retail VA 0x0040FBE0).

The body reads the human's damage accumulator (+0x254) and maximum (+0x258),
finds the MEDIPACK ammo entry through the active AmmoList_Find, subtracts
max * weapon heal factor, clamps the result to [0, max], consumes one medipack
and stores the cooldown ticks at human+0xd6c.

The fixture seeds a valid weapon slot so Weapon_GetType runs through the
0x00A96AE0 handler table (Human_GetParamTableHandler writes the type pointer
from 0x005BDC18), replaces the AMMO_ID_MEDIPACK name with a numeric literal
so Script_EvalConst resolves it, and covers the heal, the zero clamp, the max
clamp and the cooldown countdown branches.
"""
from __future__ import annotations

import struct

from tests.unicorn_oracle import HEAP_IMPORT_STUBS

STATE_MACHINE = 0x00B10000
HUMAN = 0x00B20000
WEAPON = 0x00B30000
WEAPON_TYPE = 0x00B40000
HEAL_VALUE = 0x00B50000

TYPE_HANDLER = 0x0045F880
TYPE_HANDLER_OUT = 0x005BDC18
TYPE_BYTE = 0x005391B1
HANDLER_TABLE = 0x00A96AE0
AMMO_NAME_GLOBAL = 0x00538E2C


def _memory(damage: float, maximum: float, heal: float, count: int, cooldown: int,
            rate: int = 30) -> dict:
    human = bytearray(0xE00)
    struct.pack_into("<I", human, 0x4C4, WEAPON)
    struct.pack_into("<I", human, 0x4EC, 0)
    struct.pack_into("<I", human, 0x1C8, 0x3F800000)
    struct.pack_into("<I", human, 0xD6C, cooldown)
    struct.pack_into("<f", human, 0x254, damage)
    struct.pack_into("<f", human, 0x258, maximum)
    struct.pack_into("<I", human, 0x340, 1)
    struct.pack_into("<I", human, 0x344, 0)
    struct.pack_into("<I", human, 0x348, count)
    struct.pack_into("<I", human, 0x34C, 99)
    weapon = bytearray(0x40)
    struct.pack_into("<H", weapon, 0x1C, 0x11)
    weapon_type = bytearray(0x700)
    struct.pack_into("<I", weapon_type, 0x68C, 7)
    struct.pack_into("<I", weapon_type, 0x6E4, HEAL_VALUE)
    struct.pack_into("<i", weapon_type, 0x644, rate)
    slot = HANDLER_TABLE + 0x11 * 4
    return {
        HUMAN: bytes(human),
        WEAPON: bytes(weapon),
        WEAPON_TYPE: bytes(weapon_type),
        HEAL_VALUE: struct.pack("<f", heal),
        STATE_MACHINE: bytes(0x20),
        TYPE_HANDLER_OUT: struct.pack("<I", WEAPON_TYPE),
        TYPE_BYTE: b"\x00",
        slot: struct.pack("<I", TYPE_HANDLER),
        AMMO_NAME_GLOBAL: b"\x00" * 64,
    }


def _check_memory(h, expected_total_bits: int, expected_count: int,
                  expected_cooldown: int) -> None:
    total = struct.unpack("<I", h.emu.read(HUMAN + 0x254, 4))[0]
    assert total == expected_total_bits, f"damage total {total:#x} != {expected_total_bits:#x}"
    maximum = struct.unpack("<I", h.emu.read(HUMAN + 0x258, 4))[0]
    assert maximum == 0x3F800000, f"maximum changed to {maximum:#x}"
    count = struct.unpack("<I", h.emu.read(HUMAN + 0x348, 4))[0]
    assert count == expected_count, f"medipack count {count} != {expected_count}"
    cooldown = struct.unpack("<I", h.emu.read(HUMAN + 0xD6C, 4))[0]
    assert cooldown == expected_cooldown, f"cooldown {cooldown} != {expected_cooldown}"


def test_HumanPlayer_WeaponMedipackRun_heals_with_clamped_damage(h) -> None:
    assert h.emu.has_func("HumanPlayer_WeaponMedipackRun"), "medipack native left the active table"
    memory = _memory(0.75, 1.0, 0.5, 3, 0, rate=30)
    h.check("HumanPlayer_WeaponMedipackRun", [STATE_MACHINE, HUMAN], mem=memory,
            watch={HUMAN: 0xE00, WEAPON: 0x40, WEAPON_TYPE: 0x700}, import_stubs=HEAP_IMPORT_STUBS)
    _check_memory(h, 0x3E800000, 2, 60)


def test_HumanPlayer_WeaponMedipackRun_clamps_negative_damage_to_zero(h) -> None:
    assert h.emu.has_func("HumanPlayer_WeaponMedipackRun"), "medipack native left the active table"
    memory = _memory(0.1, 1.0, 0.5, 3, 0, rate=20)
    h.check("HumanPlayer_WeaponMedipackRun", [STATE_MACHINE, HUMAN], mem=memory,
            watch={HUMAN: 0xE00, WEAPON: 0x40, WEAPON_TYPE: 0x700}, import_stubs=HEAP_IMPORT_STUBS)
    _check_memory(h, 0x00000000, 2, 90)


def test_HumanPlayer_WeaponMedipackRun_clamps_damage_to_maximum(h) -> None:
    assert h.emu.has_func("HumanPlayer_WeaponMedipackRun"), "medipack native left the active table"
    memory = _memory(2.0, 1.0, 0.25, 1, 0, rate=10)
    h.check("HumanPlayer_WeaponMedipackRun", [STATE_MACHINE, HUMAN], mem=memory,
            watch={HUMAN: 0xE00, WEAPON: 0x40, WEAPON_TYPE: 0x700}, import_stubs=HEAP_IMPORT_STUBS)
    _check_memory(h, 0x3F800000, 0, 180)


def test_HumanPlayer_WeaponMedipackRun_counts_the_cooldown_down(h) -> None:
    assert h.emu.has_func("HumanPlayer_WeaponMedipackRun"), "medipack native left the active table"
    memory = _memory(0.75, 1.0, 0.5, 3, 5, rate=30)
    h.check("HumanPlayer_WeaponMedipackRun", [STATE_MACHINE, HUMAN], mem=memory,
            watch={HUMAN: 0xE00, WEAPON: 0x40, WEAPON_TYPE: 0x700}, import_stubs=HEAP_IMPORT_STUBS)
    _check_memory(h, 0x3F400000, 3, 4)

def test_HumanPlayer_WeaponMedipackRun_rounds_a_non_divisor_rate(h) -> None:
    assert h.emu.has_func("HumanPlayer_WeaponMedipackRun"), "medipack native left the active table"
    memory = _memory(0.75, 1.0, 0.5, 3, 0, rate=700)
    h.check("HumanPlayer_WeaponMedipackRun", [STATE_MACHINE, HUMAN], mem=memory,
            watch={HUMAN: 0xE00, WEAPON: 0x40, WEAPON_TYPE: 0x700}, import_stubs=HEAP_IMPORT_STUBS)
    _check_memory(h, 0x3E800000, 2, 3)
