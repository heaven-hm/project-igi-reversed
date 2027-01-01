"""Game Runtime viewer sections never boot a level.

A viewer section (model, hud, human, sound, status, script) shows its asset and
nothing more: it never puts a `levelN` token on the guest command line, never
calls a level-boot native, and refuses a section script that calls one.  Only
the explicit playable mode (`kind = game`) boots a mission.

These portable checks pin those guards in the runtime sources; the live runs are
in the exe-gated viewer tests.
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VIEWER_SOURCE = ROOT / "runtime" / "src" / "viewer.c"
MAIN_SOURCE = ROOT / "runtime" / "src" / "main.c"
VIEWER_SCRIPT_SOURCE = ROOT / "runtime" / "src" / "viewer_script.c"

# Recovered US retail level-boot entry points (symbols/symbols.tsv).
LEVEL_BOOT_NATIVES = {
    "Flow_New": "0x00402800",
    "Flow_SetRequest": "0x004028A0",
    "Game_SetMission": "0x00415890",
    "Game_ParseLevelArg": "0x00415B10",
    "LevelFlow_Create": "0x00488ED0",
    "LevelFlow_Activate": "0x00488F90",
    "Level_New": "0x004F0CB0",
    "LevelLoad": "0x004F0E10",
}

# The commands a viewer section's script may not call: they start a level, a
# mission or the menu flow.
REFUSED_LEVEL_COMMANDS = ("Flow_RequestEvent", "Game_SetMission", "LevelFlow_LevelFailed")


def _strip_c_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    return re.sub(r"//[^\n]*", "", source)


def _symbol_addresses() -> dict[str, str]:
    table: dict[str, str] = {}
    for line in (ROOT / "symbols" / "symbols.tsv").read_text(encoding="utf-8").splitlines()[1:]:
        fields = line.split("\t")
        if len(fields) >= 2:
            table.setdefault(fields[1], "0x" + fields[0])
    return table


def test_the_viewer_module_calls_no_level_boot_native() -> None:
    source = _strip_c_comments(VIEWER_SOURCE.read_text(encoding="utf-8"))
    table = _symbol_addresses()
    for name, address in LEVEL_BOOT_NATIVES.items():
        assert table.get(name) == address, f"{name} moved in symbols.tsv: {table.get(name)}"
        assert not re.search(rf"\b{name}\b", source), (
            f"the viewer calls the level-boot native {name} ({address})"
        )
        assert address.lower() not in source.lower(), (
            f"the viewer references the level-boot address {address} ({name})"
        )


def test_the_viewer_never_calls_game_start() -> None:
    source = _strip_c_comments(VIEWER_SOURCE.read_text(encoding="utf-8"))
    table = _symbol_addresses()
    assert table.get("Game_Start") == "0x00401000"
    assert not re.search(r"guest_call\w*\([^;]*ADDR_GAME_START", source), (
        "the viewer calls Game_Start directly; a viewer section must not boot a level"
    )


def _function_body(source: str, marker: str) -> str:
    start = source.index(marker)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace : index + 1]
    raise AssertionError(f"no balanced body for {marker}")


def test_the_viewer_leaves_the_guest_command_line_alone() -> None:
    source = _strip_c_comments(VIEWER_SOURCE.read_text(encoding="utf-8"))
    assert "g_guest_cmdline_args" not in source, (
        "a viewer section writes the guest command line and can start a mission"
    )
    assert "level%d" not in source and "level%s" not in source, (
        "a viewer section builds a level token"
    )


def test_only_the_playable_section_puts_a_mission_on_the_guest_command_line() -> None:
    source = _strip_c_comments(MAIN_SOURCE.read_text(encoding="utf-8"))
    level_writes = [match.start() for match in re.finditer(r"level%d|level%s|level\s*=", source)]
    for position in level_writes:
        context = source[max(0, position - 700) : position + 200]
        assert "game" in context and "section" in context, (
            "a level token is added to the guest command line without a kind = game guard"
        )
    # If the playable mode's token builder is present, it must be gated by the
    # section kind check and by the playable configuration having succeeded.
    if "level%d" in source:
        context = source[max(0, source.index("level%d") - 900) : source.index("level%d")]
        assert "rt_game_configure()" in context, (
            "the playable level token is not gated by rt_game_configure()"
        )
        assert "section_kind_is_game()" in context or 'kind, "game"' in context, (
            "the playable level token is not gated by the section's kind"
        )


def test_a_viewer_script_that_boots_a_level_is_still_refused() -> None:
    source = _strip_c_comments(VIEWER_SCRIPT_SOURCE.read_text(encoding="utf-8"))
    for command in REFUSED_LEVEL_COMMANDS:
        assert f'"{command}"' in source, f"the viewer script guard no longer refuses {command}"
    run_body = _function_body(source, "int viewer_script_run(")
    refused_check = run_body.index("script_refused_command(host")
    script_run = run_body.index("guest_call(c, VIEWER_SCRIPT_RUN")
    assert refused_check < script_run, (
        "the viewer runs the section's script before checking it for level-boot commands"
    )
    assert "viewer: script '%s' refused" in source, "the refusal is no longer reported"
