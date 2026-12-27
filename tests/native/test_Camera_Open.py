"""Dedicated differential test for Camera_Open (US retail VA 0x004D9810).

Source under test: src/camera/Camera_Open.c
US retail IGI.EXE v1.0, SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01.

Retail takes the camera's detection event from the first free 6-byte TaskEvent record and
creates the camera task list with capacity 0x100. The event is a slot index, so the store
is compared directly against retail; the task list is a heap block whose address differs
between the two arenas, so the stored word is checked instead to be a guest address inside
the C11 heap that holds an empty list of the requested capacity.
"""
from __future__ import annotations

import struct

from tests.harness import SRC_HEAP_BASE, SRC_HEAP_SIZE
from tests.unicorn_oracle import HEAP_IMPORT_STUBS

CAMERA_EVENT = 0x00548644
CAMERA_TASK_LIST = 0x00A54690
TASK_EVENT_RECORD = 0x0054F930 + 6 * 0x20
TASK_LIST_CAPACITY = 0x100


def test_Camera_Open_creates_the_event_and_task_list(h) -> None:
    result = h.check(
        "Camera_Open",
        [],
        mem={TASK_EVENT_RECORD: bytes(6)},
        watch={TASK_EVENT_RECORD: 6, CAMERA_EVENT: 4},
        import_stubs=HEAP_IMPORT_STUBS,
    )
    assert result.status == "IDENTICAL", result.status
    task_list = h.emu.u32(CAMERA_TASK_LIST)
    assert SRC_HEAP_BASE <= task_list < SRC_HEAP_BASE + SRC_HEAP_SIZE, (
        f"Camera_Open stored {task_list:#010x}, which is not a guest address in the C11 heap"
    )
    head, capacity = struct.unpack("<II", h.emu.read(task_list, 8))
    assert (head, capacity) == (0, TASK_LIST_CAPACITY), (
        f"camera task list is head={head:#x} capacity={capacity:#x}"
    )
