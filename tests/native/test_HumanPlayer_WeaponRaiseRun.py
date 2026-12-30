"""Dedicated differential test for HumanPlayer_WeaponRaiseRun (US retail VA 0x0040F300).

Retail:
```
56                 push esi
8B 74 24 0C        mov  esi,[esp+0xc]          the human
83 BE 4C 0D 00 00 FF  cmp dword ptr [esi+0xd4c],-1  queued switch?
74 23              je   0x0040F331               no: take the target path
8B 44 24 08        mov  eax,[esp+8]            the state machine
56                 push esi
50                 push eax
8B 48 10           mov  ecx,[eax+0x10]
8B 50 04           mov  edx,[eax+4]            handler table
89 48 0C           mov  [eax+0xc],ecx
C7 40 10 04 00 00 00  mov  dword ptr [eax+0x10],4
8B 4A 10           mov  ecx,[edx+0x10]          handler slot 4 (switch)
89 48 14           mov  [eax+0x14],ecx
FF D1              call ecx
83 C4 08           add  esp,8
5E                 pop  esi
C3                 ret

8B 86 EC 04 00 00  mov  eax,[esi+0x4ec]       the human view
50                 push eax
E8 93 54 05 00     call 0x004647D0             HumanView_WeaponAtTarget
83 C4 04           add  esp,4
84 C0              test al,al
74 28              je   0x0040F36C               not at target: return
8B 44 24 08        mov  eax,[esp+8]
B9 01 00 00 00     mov  ecx,1
88 8E D0 04 00 00  mov  byte ptr [esi+0x4d0],cl  weapon ready
56                 push esi
8B 50 10           mov  edx,[eax+0x10]
89 48 10           mov  [eax+0x10],ecx           state 1 (idle)
8B 48 04           mov  ecx,[eax+4]
89 50 0C           mov  [eax+0xc],edx
50                 push eax
8B 49 04           mov  ecx,[ecx+4]             handler slot 1 (idle)
89 48 14           mov  [eax+0x14],ecx
FF D1              call ecx
83 C4 08           add  esp,8
5E                 pop  esi
C3                 ret
```

Three paths, each proven through a distinct guest handler:
* queued switch (human+0xd4c != -1): state 4, handler slot 4 called
  (AppContext_SetActive, 0x0048F140, records its argument at 0x005C8BFC);
* no switch, view at target: human+0x4d0 = 1, state 1, handler slot 1 called
  (AppContext_SetActiveCallback, 0x0048F180, records both arguments at
  0x005C8C18/0x005C8C1C, seeded null so it calls nothing else);
* no switch, view away from target: nothing changes and no handler runs.
"""
from __future__ import annotations

import struct

SET_ACTIVE_CALLBACK = 0x0048F180
SET_ACTIVE = 0x0048F140
RECORDED_FIRST = 0x005C8C18
RECORDED_SECOND = 0x005C8C1C
ACTIVE_FLAG = 0x005C8BFC
SENTINEL = 0x0BADF00D
PREVIOUS_STATE = 0x55


def _stored_flag(address: int) -> int:
    """AppContext_SetActive stores the sign-extended low byte of its argument."""
    low = address & 0xFF
    return (low - 0x100 if low & 0x80 else low) & 0xFFFFFFFF


def _run_case(h, queued_switch: int, at_target: bool):
    addresses = {}

    def setup(harness):
        table = bytearray(13 * 4)
        struct.pack_into("<I", table, 4, SET_ACTIVE_CALLBACK)
        struct.pack_into("<I", table, 0x10, SET_ACTIVE)
        table_address = harness.alloc(bytes(table))
        machine_buffer = bytearray(0x20)
        struct.pack_into("<I", machine_buffer, 4, table_address)
        struct.pack_into("<I", machine_buffer, 0x10, PREVIOUS_STATE)
        struct.pack_into("<I", machine_buffer, 0x14, SENTINEL)
        machine = harness.alloc(bytes(machine_buffer))
        view_buffer = bytearray(0x1E0)
        if not at_target:
            struct.pack_into("<I", view_buffer, 0x1CC, 0x3F800000)
        view = harness.alloc(bytes(view_buffer))
        human_buffer = bytearray(0xD50)
        struct.pack_into("<I", human_buffer, 0x4EC, view)
        struct.pack_into("<i", human_buffer, 0xD4C, queued_switch)
        human = harness.alloc(bytes(human_buffer))
        addresses["machine"] = machine
        addresses["human"] = human
        return [machine, human]

    h.check(
        "HumanPlayer_WeaponRaiseRun",
        setup=setup,
        mem={
            RECORDED_FIRST: struct.pack("<I", 0),
            RECORDED_SECOND: struct.pack("<I", SENTINEL),
            ACTIVE_FLAG: struct.pack("<I", SENTINEL),
        },
        watch={RECORDED_FIRST: 4, RECORDED_SECOND: 4, ACTIVE_FLAG: 4},
    )
    machine = addresses["machine"]
    human = addresses["human"]
    return {
        "machine": machine,
        "human": human,
        "state": struct.unpack("<I", h.emu.read(machine + 0x10, 4))[0],
        "previous": struct.unpack("<I", h.emu.read(machine + 0x0C, 4))[0],
        "handler": struct.unpack("<I", h.emu.read(machine + 0x14, 4))[0],
        "ready": h.emu.read(human + 0x4D0, 1)[0],
        "recorded_first": struct.unpack("<I", h.emu.read(RECORDED_FIRST, 4))[0],
        "recorded_second": struct.unpack("<I", h.emu.read(RECORDED_SECOND, 4))[0],
        "active_flag": struct.unpack("<I", h.emu.read(ACTIVE_FLAG, 4))[0],
    }


def test_HumanPlayer_WeaponRaiseRun_dispatches_a_queued_switch(h) -> None:
    got = _run_case(h, queued_switch=0x25, at_target=True)
    assert got["state"] == 4, f"state after a queued switch: {got['state']}"
    assert got["previous"] == PREVIOUS_STATE, f"previous state: {got['previous']:#x}"
    assert got["handler"] == SET_ACTIVE, f"switch handler slot: {got['handler']:#x}"
    assert got["ready"] == 0, "the weapon-ready flag must not be set on a switch"
    assert got["recorded_first"] == 0, "the idle handler must not run on a switch"
    assert got["recorded_second"] == SENTINEL
    assert got["active_flag"] == _stored_flag(got["machine"])


def test_HumanPlayer_WeaponRaiseRun_returns_to_idle_when_at_target(h) -> None:
    got = _run_case(h, queued_switch=-1, at_target=True)
    assert got["state"] == 1, f"state at target: {got['state']}"
    assert got["previous"] == PREVIOUS_STATE, f"previous state: {got['previous']:#x}"
    assert got["handler"] == SET_ACTIVE_CALLBACK, f"idle handler slot: {got['handler']:#x}"
    assert got["ready"] == 1, "the weapon-ready flag must be set at target"
    assert got["active_flag"] == SENTINEL, "the switch handler must not run"
    machine = got["machine"]
    assert got["recorded_first"] == machine
    assert got["recorded_second"] == got["human"]


def test_HumanPlayer_WeaponRaiseRun_waits_when_not_at_target(h) -> None:
    got = _run_case(h, queued_switch=-1, at_target=False)
    assert got["state"] == PREVIOUS_STATE, f"state must be unchanged: {got['state']}"
    assert got["handler"] == SENTINEL, f"no handler may be installed: {got['handler']:#x}"
    assert got["ready"] == 0
    assert got["recorded_first"] == 0
    assert got["recorded_second"] == SENTINEL
    assert got["active_flag"] == SENTINEL
