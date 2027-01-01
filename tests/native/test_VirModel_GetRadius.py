"""Differential test for VirModel_GetRadius (US retail VA 0x004D0950).

Retail walks virtualMachine -> owner -> virmodel -> mesh and loads the float at
mesh+0x78 into ST(0); a null virtualMachine or a null owner loads the constant at
0x005333E0 (1.0f). The value is returned in x87 ST(0), not eax, so the comparison
reads the ST(0) both sides carry.
"""
from __future__ import annotations

import struct

VIRTUAL_MACHINE = 0x00B36000
OWNER = 0x00B36100
VIRMODEL = 0x00B36200
MESH = 0x00B36300


def _memory(radius: float) -> dict:
    return {
        VIRTUAL_MACHINE: struct.pack("<I", OWNER),
        OWNER + 0x0C: struct.pack("<I", VIRMODEL),
        VIRMODEL + 0x0C: struct.pack("<I", MESH),
        MESH + 0x78: struct.pack("<f", radius),
    }


def test_VirModel_GetRadius_returns_the_radius_in_st0(h) -> None:
    assert h.emu.has_func("VirModel_GetRadius"), "VirModel_GetRadius left the active table"
    result = h.check("VirModel_GetRadius", [VIRTUAL_MACHINE], mem=_memory(3.25), call_src=True)
    assert result.st0 is not None, "the ST(0) return must be compared for VirModel_GetRadius"


def test_VirModel_GetRadius_null_virtual_machine_returns_the_unit_radius(h) -> None:
    result = h.check("VirModel_GetRadius", [0], mem={}, call_src=True)
    assert result.st0 is not None, "the ST(0) return must be compared for VirModel_GetRadius"


def test_VirModel_GetRadius_null_owner_returns_the_unit_radius(h) -> None:
    result = h.check("VirModel_GetRadius", [VIRTUAL_MACHINE],
                     mem={VIRTUAL_MACHINE: struct.pack("<I", 0)}, call_src=True)
    assert result.st0 is not None, "the ST(0) return must be compared for VirModel_GetRadius"
