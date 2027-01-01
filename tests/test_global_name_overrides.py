"""Readable global names stay tied to their retail addresses and old aliases."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def test_verified_global_names_keep_their_retail_address() -> None:
    header = (ROOT / "src" / "globals.h").read_text()
    expected = {
        "g_game": "0x0057BABCu",
        "g_terrain": "0x00A44344u",
    }
    for name, address in expected.items():
        assert re.search(
            rf"^#define {name} \(\*\(uint32_t \*\)\(g_mem \+ {re.escape(address)}\)\)$",
            header,
            re.MULTILINE,
        ), name
        old = "globalData_0057babc" if name == "g_game" else "globalData_00a44344"
        assert re.search(rf"^#define {old} {name}$", header, re.MULTILINE), old


def test_no_source_uses_the_old_global_macro_names() -> None:
    old_names = ("globalData_0057babc", "globalData_00a44344")
    for path in (ROOT / "src").rglob("*"):
        if path.suffix not in (".c", ".h") or path.name == "globals.h":
            continue
        text = path.read_text(errors="replace")
        for old in old_names:
            assert old not in text, f"{path}: {old}"
