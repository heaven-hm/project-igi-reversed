"""Blocked-record tripwire for ``Direct3D_ZBufferCapsCB`` (``src/d3d/Direct3D_ZBufferCapsCB.c``).

This native is inactive: the source bridge rejects it at the ``stdcall-ret-imm`` stage, so
no differential comparison of its C11 body against retail exists. The honest
status is BLOCKED in ``docs/US_VERIFIED_BLOCKED.md``. This test only pins the
record and the body path so a later change cannot drop them silently.
"""
from __future__ import annotations

from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
BLOCKED = REPO_ROOT / "docs" / "US_VERIFIED_BLOCKED.md"
SOURCE = REPO_ROOT / "src/d3d/Direct3D_ZBufferCapsCB.c"
NAME = "Direct3D_ZBufferCapsCB"


def test_Direct3D_ZBufferCapsCB_is_blocked_recorded() -> None:
    assert SOURCE.is_file()
    text = BLOCKED.read_text()
    assert f"## {NAME} — " in text or f"## {NAME} - " in text
