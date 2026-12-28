"""The guest scratch arena is scoped to the recovered C11 call that used it.

Retail keeps those temporaries on its stack, so a body that backs them with
scratch_alloc must give them back when it returns; otherwise every call to a
scratch-using native moves the bump pointer and the arena runs out (level 14
exited with "guest scratch area exhausted").
"""
from __future__ import annotations

import re
import struct
from pathlib import Path

TASKS_GLOBAL = 0x00A5E60C
TASK_TABLE = 0x00A96AE0
EVENT_INDEX = 3
FLAG_GLOBAL = 0x0054DB6A
TARGET = 0x0048F530


def test_scratch_top_is_restored_after_a_scratch_using_native(h) -> None:
    def setup(harness):
        tasks = harness.alloc(bytes(0x20))
        harness.write(TASKS_GLOBAL, struct.pack("<I", tasks))
        harness.write(tasks, struct.pack("<I", 1))
        obj = harness.alloc(bytes(0x40))
        harness.write(tasks + 8, struct.pack("<I", obj))
        harness.write(obj + 0x1C, struct.pack("<H", EVENT_INDEX))
        matrix = harness.alloc(bytes(0x40))
        harness.write(matrix + 8, struct.pack("<I", harness.alloc(bytes(0x10))))
        return [matrix]

    h.emu.reset()
    before = h.emu.scratch_top()
    h.check("SoundSysMicrophone_Run", setup=setup,
            mem={FLAG_GLOBAL: b"\x00",
                 TASK_TABLE + EVENT_INDEX * 4: struct.pack("<I", TARGET)},
            fakes={TARGET: (1, 0, 0)})
    assert h.emu.scratch_top() == before


def test_scratch_temporaries_are_scoped_to_the_recovered_call() -> None:
    """A cached scratch address dangles once the call releases its blocks.

    scratch_release() gives every block allocated by a dispatch entry back at return,
    so a static slot holding a scratch address can also collide with a live block of
    an enclosing body when the same native is reached through a nested dispatch.
    """
    body = (
        Path(__file__).resolve().parent.parent
        / "src/sound/SoundSysMicrophone_Run.c"
    ).read_text()
    assert not re.search(r"\bstatic\b[^;]*state_address", body), (
        "SoundSysMicrophone_Run caches its scratch state record across calls"
    )
    assert "scratch_top_address" not in body, (
        "SoundSysMicrophone_Run still guards a cached scratch address"
    )
