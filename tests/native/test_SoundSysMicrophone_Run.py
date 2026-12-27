"""Differential test for SoundSysMicrophone_Run (US retail VA 0x004EBCD0)."""
from __future__ import annotations

import struct

SOUND_TASKS_GLOBAL = 0x00A5E60C
TABLE = 0x00A970E0
EVENT_INDEX = 7
TARGET = 0x0048F530
FAKE_RETURN = 0xCAFEBABE


def _run(h, with_node):
    seen = {}

    def setup(harness):
        tasks = harness.alloc(bytes(0x20))
        harness.write(SOUND_TASKS_GLOBAL, struct.pack("<I", tasks))
        matrix = harness.alloc(bytes(0x40))
        head_cell = harness.alloc(bytes(0x40))
        node = harness.alloc(bytes(0x40))
        harness.write(head_cell, struct.pack("<I", node if with_node else 0))
        harness.write(matrix + 8, struct.pack("<I", head_cell))
        harness.write(head_cell + 0x1C, struct.pack("<I", EVENT_INDEX))
        seen["matrix"] = matrix
        seen["head"] = head_cell
        return [matrix]

    h.check("SoundSysMicrophone_Run", setup=setup,
            mem={TABLE + EVENT_INDEX * 4: struct.pack("<I", TARGET)},
            fakes={TARGET: (1, 0, FAKE_RETURN)})
    return seen


def test_SoundSysMicrophone_Run_calls_list_handler(h) -> None:
    seen = _run(h, True)
    assert h.emu.calls(1) == [(TARGET, [seen["head"]])]


def test_SoundSysMicrophone_Run_skips_empty_list(h) -> None:
    seen = _run(h, False)
    assert h.emu.calls(1) == []


TASK_TABLE = 0x00A96AE0
TASK_EVENT_INDEX = 3
TASK_FLAG_GLOBAL = 0x0054DB6A


def test_SoundSysMicrophone_Run_dispatches_task_handler(h) -> None:
    # The task loop walks the global task array and calls the handler registered for
    # the object's event type; retail passes the object and the address of a two-field
    # state record (microphone pointer + flag). The fake records the object; the state
    # record's address is scratch memory on our side, so its contents are not part of
    # the call log the harness compares.
    seen = {}

    def setup(harness):
        tasks = harness.alloc(bytes(0x20))
        harness.write(SOUND_TASKS_GLOBAL, struct.pack("<I", tasks))
        harness.write(tasks, struct.pack("<I", 1))
        obj = harness.alloc(bytes(0x40))
        harness.write(tasks + 8, struct.pack("<I", obj))
        harness.write(obj + 0x1C, struct.pack("<H", TASK_EVENT_INDEX))
        matrix = harness.alloc(bytes(0x40))
        harness.write(matrix + 8, struct.pack("<I", harness.alloc(bytes(0x10))))
        seen["obj"] = obj
        return [matrix]

    h.check("SoundSysMicrophone_Run", setup=setup,
            mem={TASK_FLAG_GLOBAL: b"\x00",
                 TASK_TABLE + TASK_EVENT_INDEX * 4: struct.pack("<I", TARGET)},
            fakes={TARGET: (1, 0, FAKE_RETURN)})
    assert h.emu.calls(1) == [(TARGET, [seen["obj"]])]
