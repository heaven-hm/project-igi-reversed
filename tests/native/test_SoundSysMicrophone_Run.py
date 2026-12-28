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


def test_SoundSysMicrophone_Run_task_handler_receives_the_state_record(h) -> None:
    """Retail's task-loop handler call pushes the object and the address of a two-field
    state record (microphone pointer, one-byte flag). A fake declared with two parameters
    records both, and the second must point at the recorded state; the pre-fix body passed
    only the object, so the handler read its second argument from stale stack (0x004EBD16).
    """
    emu = h.emu
    emu.reset()
    emu.unfake()
    tasks = h.alloc(bytes(0x20))
    h.write(SOUND_TASKS_GLOBAL, struct.pack("<I", tasks))
    h.write(tasks, struct.pack("<I", 1))
    obj = h.alloc(bytes(0x40))
    h.write(tasks + 8, struct.pack("<I", obj))
    h.write(obj + 0x1C, struct.pack("<H", TASK_EVENT_INDEX))
    matrix = h.alloc(bytes(0x40))
    h.write(matrix + 8, struct.pack("<I", h.alloc(bytes(0x10))))
    h.write(TASK_FLAG_GLOBAL, b"\x00")
    h.write(TASK_TABLE + TASK_EVENT_INDEX * 4, struct.pack("<I", TARGET))
    emu.fake(TARGET, 2, 0, FAKE_RETURN)
    res = emu.call_src(emu.by_name("SoundSysMicrophone_Run"), matrix)
    calls = emu.calls(1)
    emu.unfake()
    h._bufs.clear()
    assert res.status == "IDENTICAL", res
    assert len(calls) == 1 and calls[0][0] == TARGET, calls
    assert calls[0][1][0] == obj, calls
    assert len(calls[0][1]) == 2, calls
    state_address = calls[0][1][1]
    assert 0x00010000 <= state_address < 0x003FF000, (
        f"the handler's second argument 0x{state_address:08X} is not a guest scratch address; "
        "the body did not pass the state record"
    )
    state = emu.read(state_address, 8)
    assert struct.unpack("<I", state[:4])[0] == matrix, (
        f"state record @{state_address:08X} does not hold the microphone pointer: {state.hex()}"
    )
    assert state[4] != 0, "the state record's flag byte is clear"
