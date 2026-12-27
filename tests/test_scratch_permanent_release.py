"""Host-lifetime scratch blocks survive a recovered call's scoped release.

The DirectDraw COM vtables are created by the shim while a recovered C11 body is
on the stack: the body calls a guest handler, and the handler reaches the
DirectDrawCreateEx import. The dispatch trampoline gives the call's scratch
blocks back when the body returns; the vtables are not the call's, so a release
that reclaims them lets the next scratch temporary zero the table and the next
COM method call dispatches through a null pointer (IDirectDrawClipper::SetHWnd
at 0x00494113).
"""
from __future__ import annotations

import struct

IAT_DIRECTDRAWCREATEEX = 0x00533030
HANDLER_TYPE_GLOBAL = 0x00548694
HANDLER_TABLE = 0x00A9A6E0
SECTOR_OBJECT_SLOT10 = 0x004DE240


def test_scratch_release_keeps_the_com_vtable_allocated_during_a_call(h) -> None:
    h.emu.reset()
    thunk = int.from_bytes(h.emu.read(IAT_DIRECTDRAWCREATEEX, 4), "little")
    assert thunk != 0, "DirectDrawCreateEx has no import thunk in the image"
    sector_object = h.emu.alloc(0x200)
    object_slot = h.emu.alloc(0x20)
    h.emu.write(HANDLER_TYPE_GLOBAL, struct.pack("<I", 0))
    h.emu.write(HANDLER_TABLE, struct.pack("<I", thunk))

    before = h.emu.scratch_top()
    result = h.emu.call_src(SECTOR_OBJECT_SLOT10, sector_object, object_slot)
    assert result.status == "IDENTICAL", f"SectorObject_Slot10: {result}"

    after = h.emu.scratch_top()
    assert after > before, "the scoped release reclaimed the COM vtables the call created"

    ddraw_object = h.emu.u32(object_slot)
    assert ddraw_object != 0, "the handler did not create a DirectDraw object"
    vtable = h.emu.u32(ddraw_object)
    assert before <= vtable < after, "the COM vtable should come from the scratch arena"
    assert h.emu.u32(vtable + 4 * 4) != 0, "the IDirectDraw7::CreateClipper slot was zeroed"
