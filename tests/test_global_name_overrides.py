"""Readable global names stay tied to their retail addresses and old aliases."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OVERRIDES = json.loads((ROOT / "tools" / "global_name_overrides.json").read_text())


def test_every_override_keeps_its_retail_address_and_alias() -> None:
    header = (ROOT / "src" / "globals.h").read_text()
    for old_name, new_name in OVERRIDES.items():
        address = re.search(r"_([0-9a-f]{8})$", old_name)
        assert address is not None, old_name
        declaration = re.search(
            rf"^#define {new_name} .*0x{address.group(1).upper()}u",
            header,
            re.MULTILINE,
        )
        assert declaration, new_name
        assert re.search(rf"^#define {old_name} {new_name}$", header, re.MULTILINE), old_name


def test_no_source_uses_the_old_global_macro_names() -> None:
    old_names = set(OVERRIDES)
    for path in (ROOT / "src").rglob("*"):
        if path.suffix not in (".c", ".h") or path.name == "globals.h":
            continue
        tokens = set(re.findall(r"\b[A-Za-z_]\w*\b", path.read_text(errors="replace")))
        used = tokens & old_names
        assert not used, f"{path}: {sorted(used)[:3]}"
