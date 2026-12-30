"""Differential test for AIFunction_GetGunnerStatus (US retail VA 0x0044E5E0).

Retail reads the stationary-gun task id at [0x005BDA58 + 0x3AC8]. -1 returns
the zero ScriptValue; a valid task id resolves through Task_FindById and reads
the StationaryGun.used byte at +0x21C.
"""
from __future__ import annotations

import struct

OUTPUT = 0x00B20000
AI_CONTEXT = 0x00B00000
TASK_TABLE = 0x00A71890
TASK_SLOT = 0x00B01000
TASK = 0x00B02000


def _memory(gunner_id: int, used_flag: int = 0, resolve: bool = True) -> dict:
    memory = {
        0x005BDA58: struct.pack("<I", AI_CONTEXT),
        AI_CONTEXT + 0x3AC8: struct.pack("<I", gunner_id & 0xFFFFFFFF),
        OUTPUT: bytes(24),
    }
    if resolve and 0 <= gunner_id <= 0xFFF:
        memory[TASK_TABLE + gunner_id * 4] = struct.pack("<I", TASK_SLOT)
        memory[TASK_SLOT] = struct.pack("<I", TASK)
        memory[TASK] = bytes(0x220)
        memory[TASK + 0x21C] = bytes([used_flag])
    return memory


def _script_value(h) -> tuple[int, ...]:
    return struct.unpack("<6I", h.emu.read(OUTPUT, 24))


def test_AIFunction_GetGunnerStatus_missing_id_returns_zero(h) -> None:
    result = h.check(
        "AIFunction_GetGunnerStatus",
        [OUTPUT],
        mem=_memory(-1, resolve=False),
        watch={OUTPUT: 24},
    )
    assert _script_value(h) == (0, 0, 0, 0, 0x00567C74, 0)
    assert result.eax == OUTPUT


def test_AIFunction_GetGunnerStatus_reports_the_used_flag(h) -> None:
    for gunner_id, flag in ((2, 1), (9, 0), (0xFFF, 1)):
        h.check(
            "AIFunction_GetGunnerStatus",
            [OUTPUT],
            mem=_memory(gunner_id, flag),
            watch={OUTPUT: 24},
        )
        value = _script_value(h)
        assert value[0] == flag
        assert value[1] == 0
        assert struct.unpack("<d", struct.pack("<II", value[2], value[3]))[0] == float(flag)
        assert value[4] == 0x00567C74
        assert value[5] == 0
