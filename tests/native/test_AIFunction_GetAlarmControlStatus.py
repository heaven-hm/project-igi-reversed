"""Differential test for AIFunction_GetAlarmControlStatus (US retail VA 0x0044E4F0).

Retail reads the alarm-control task id at [0x005BDA58 + 0x3AC4]. -1 returns the
zero ScriptValue; a valid task id resolves through Task_FindById and reads the
AlarmControl.isAlarm byte at +0x2A1; a missing task warns and returns zero.
"""
from __future__ import annotations

import struct

OUTPUT = 0x00B20000
AI_CONTEXT = 0x00B00000
TASK_TABLE = 0x00A71890
TASK_SLOT = 0x00B01000
TASK = 0x00B02000


def _memory(alarm_id: int, alarm_flag: int = 0, resolve: bool = True) -> dict:
    memory = {
        0x005BDA58: struct.pack("<I", AI_CONTEXT),
        AI_CONTEXT + 0x3AC4: struct.pack("<I", alarm_id & 0xFFFFFFFF),
        OUTPUT: bytes(24),
    }
    if resolve and 0 <= alarm_id <= 0xFFF:
        memory[TASK_TABLE + alarm_id * 4] = struct.pack("<I", TASK_SLOT)
        memory[TASK_SLOT] = struct.pack("<I", TASK)
        memory[TASK] = bytes(0x350)
        memory[TASK + 0x2A1] = bytes([alarm_flag])
    return memory


def _script_value(h) -> tuple[int, ...]:
    return struct.unpack("<6I", h.emu.read(OUTPUT, 24))


def test_AIFunction_GetAlarmControlStatus_missing_id_returns_zero(h) -> None:
    for alarm_id in (-1, 0xFFFFFFFF):
        result = h.check(
            "AIFunction_GetAlarmControlStatus",
            [OUTPUT],
            mem=_memory(alarm_id, resolve=False),
            watch={OUTPUT: 24},
        )
        assert _script_value(h) == (0, 0, 0, 0, 0x00567C74, 0)
        assert result.eax == OUTPUT


def test_AIFunction_GetAlarmControlStatus_reports_the_alarm_flag(h) -> None:
    for alarm_id, flag in ((1, 1), (5, 0), (0xFFF, 1)):
        h.check(
            "AIFunction_GetAlarmControlStatus",
            [OUTPUT],
            mem=_memory(alarm_id, flag),
            watch={OUTPUT: 24},
        )
        value = _script_value(h)
        assert value[0] == flag
        assert value[1] == 0
        assert struct.unpack("<d", struct.pack("<II", value[2], value[3]))[0] == float(flag)
        assert value[4] == 0x00567C74
        assert value[5] == 0
