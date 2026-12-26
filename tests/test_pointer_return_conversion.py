"""Pointer-returning active natives must return a guest address, not a host pointer.

The dispatch wrapper hands a result back to the guest as a 32-bit *ret value. A native
whose declared C return type carries a pointer returns a host pointer inside the 4 GiB
guest arena; the wrapper has to convert it back to the guest offset explicitly. A bare
`(uint32_t)call(...)` relies on pointer truncation and silently turns into a wild guest
pointer if the guest arena is ever not 4 GiB aligned. This guard keeps every
pointer-returning wrapper on the explicit path (`igi_guest_addr` / `igi_addr`).

The portable half reads the generator's pointer-return branch, so it runs in CI without
the retail IGI.EXE. The wrapper-level half runs whenever a build has generated
`build/gen/src_dispatch.c` and checks every pointer-returning active wrapper there.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
GENERATOR = ROOT / "tools" / "gen_src_bridge.py"
DISPATCH = ROOT / "build" / "gen" / "src_dispatch.c"
ACTIVE = ROOT / "build" / "gen" / "active_src_files.txt"

CONVERSION = re.compile(r"\b(?:igi_guest_addr|igi_addr)\s*\(")


def _pointer_return_branch() -> str:
    lines = GENERATOR.read_text().splitlines()
    for index, line in enumerate(lines):
        if line.strip() != "elif is_pointer_ctype(ret_type):":
            continue
        indent = len(line) - len(line.lstrip())
        branch = []
        for following in lines[index + 1:]:
            if following.strip() and len(following) - len(following.lstrip()) <= indent:
                break
            branch.append(following)
        assert branch, "the pointer-return branch has an empty body"
        return "\n".join(branch)
    raise AssertionError("gen_src_bridge.py has no dedicated pointer-return wrapper branch")


def test_generator_converts_pointer_return():
    branch = _pointer_return_branch()
    assert CONVERSION.search(branch), (
        "the pointer-return wrapper branch does not convert the host pointer with "
        f"igi_guest_addr/igi_addr:\n{branch}"
    )
    assert not re.search(r"\(uint32_t\)\s*\{call_str\}", branch), (
        f"the pointer-return wrapper branch casts the call result straight to uint32_t:\n{branch}"
    )
    # The conversion helper has to be in scope in the generated dispatch file.
    assert re.search(
        r"static inline uint32_t (?:igi_guest_addr|igi_addr)\s*\(", GENERATOR.read_text()
    ), "gen_src_bridge.py does not define the guest-address conversion helper"


def _active_pointer_returning_names() -> list[str]:
    sys.path.insert(0, str(ROOT / "tools"))
    try:
        import gen_src_bridge
    except Exception as exc:  # pragma: no cover - dependency gap, not a regression
        pytest.skip(f"gen_src_bridge dependencies unavailable: {exc}")
    names = []
    for relative in ACTIVE.read_text().splitlines():
        relative = relative.strip()
        if not relative:
            continue
        parsed = gen_src_bridge.parse_src_signature(ROOT / relative)
        if not parsed or parsed[0] is None:
            continue
        if gen_src_bridge.is_pointer_ctype(parsed[3]):
            names.append(parsed[4])
    return names


def _wrapper_bodies(dispatch_text: str) -> dict[str, str]:
    bodies: dict[str, str] = {}
    for match in re.finditer(
        r"int rt_src_[0-9A-F]+\(Ctx \*c, uint32_t esp.*?\n\{(?P<body>.*?)\n\}",
        dispatch_text,
        re.S,
    ):
        body = match.group("body")
        name = re.search(r'src_should_run\([^,]+,\s*0x[0-9A-F]+u,\s*"([^"]+)"\)', body)
        if name:
            bodies[name.group(1)] = body
    return bodies


def test_generated_pointer_return_wrappers_convert_result():
    if not (DISPATCH.is_file() and ACTIVE.is_file()):
        pytest.skip("build/gen/src_dispatch.c is not present; generator guard still runs")
    names = _active_pointer_returning_names()
    assert names, "no pointer-returning active natives found; the active set parsed empty"
    bodies = _wrapper_bodies(DISPATCH.read_text())
    checked = 0
    for name in names:
        body = bodies.get(name)
        assert body is not None, f"active pointer-returning wrapper for {name} is missing"
        result = re.search(r"^\s*uint32_t rv = (?P<expr>.+);$", body, re.M)
        assert result, f"wrapper for {name} has no rv assignment"
        expression = result.group("expr")
        assert CONVERSION.search(expression), (
            f"wrapper for {name} returns the host pointer without conversion: {expression}"
        )
        assert not re.search(rf"^\(uint32_t\){re.escape(name)}\s*\(", expression), (
            f"wrapper for {name} casts the call result straight to uint32_t: {expression}"
        )
        checked += 1
    assert checked == len(names)
