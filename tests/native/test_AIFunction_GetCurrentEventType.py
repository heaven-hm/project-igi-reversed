"""Differential test for AIFunction_GetCurrentEventType (US retail VA 0x0044DFA0).

Retail reads the AI event-stack pointer at global 0x005BDA60, follows the stack
object at +0, and when the head word is non-zero writes the ScriptValue for the
event type at [head+8]: the signed int32, the same value as an IEEE double, and
the type tag 0x00567C74.
"""
from __future__ import annotations

import struct

OUTPUT = 0x00B20000
EVENT_STACK_GLOBAL = 0x005BDA60
STACK_HOLDER = 0x00B00000
EVENT_STACK = 0x00B01000


def _memory(event_type: int, head_word: int = 1) -> dict:
    return {
        EVENT_STACK_GLOBAL: struct.pack("<I", STACK_HOLDER),
        STACK_HOLDER: struct.pack("<I", EVENT_STACK),
        EVENT_STACK: struct.pack("<III", head_word, 0, event_type & 0xFFFFFFFF),
        OUTPUT: bytes(24),
    }


def test_AIFunction_GetCurrentEventType_writes_the_script_value(h) -> None:
    for event_type in (0, 1, 7, 0x7FFFFFFF, -1, -2147483648):
        result = h.check(
            "AIFunction_GetCurrentEventType",
            [OUTPUT],
            mem=_memory(event_type),
            watch={OUTPUT: 24},
        )
        value = struct.unpack("<6I", h.emu.read(OUTPUT, 24))
        assert value[0] == event_type & 0xFFFFFFFF
        assert value[1] == 0
        assert struct.unpack("<d", struct.pack("<II", value[2], value[3]))[0] == float(event_type)
        assert value[4] == 0x00567C74
        assert value[5] == 0
        assert result.eax == OUTPUT


def test_AIFunction_GetCurrentEventType_reads_a_nondefault_head_word(h) -> None:
    h.check(
        "AIFunction_GetCurrentEventType",
        [OUTPUT],
        mem=_memory(42, head_word=0x80000000),
        watch={OUTPUT: 24},
    )
    value = struct.unpack("<6I", h.emu.read(OUTPUT, 24))
    assert value[0] == 42
