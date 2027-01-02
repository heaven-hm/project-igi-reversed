"""The `kind = hud` viewer section and the value-to-HUD wiring (portable checks).

No retail executable and no built viewer here: these pin what the portable CI leg
can see -- the shipped `igi1vm.ini` carries the section, the section's keys reach
the viewer configuration, and the HUD module draws it with the game's own HUD
natives rather than a host overlay or a raw guest-memory poke.  The picture
itself is verified against the retail game by `tests/test_viewer_hud.py`.
"""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

HUD_KEYS = ("kind", "weapon", "ammo", "mag", "health")
HUD_NATIVES = (
    "StatusScreen_New",
    "Draw_Sprite",
    "QVertex_DrawQuadUV",
    "Text_SetString",
    "Text_DrawAlt",
)


def _ini_section(text: str, name: str) -> dict[str, str]:
    values: dict[str, str] = {}
    inside = False
    for raw_line in text.splitlines():
        line = raw_line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("["):
            inside = line.strip("[]").strip() == name
            continue
        if inside and "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    return values


def test_the_shipped_ini_has_a_hud_section_naming_the_values_it_draws() -> None:
    section = _ini_section((ROOT / "igi1vm.ini").read_text(), "hud")
    assert section.get("kind") == "hud", f"igi1vm.ini has no kind = hud section: {section}"
    for key in HUD_KEYS[1:]:
        assert key not in section, (
            f"the shipped [hud] section carries a demo value '{key} = {section.get(key)}': "
            "a section that names no value must resolve it from the game or the file being run"
        )


def test_the_hud_defaults_come_from_the_game_not_a_placeholder() -> None:
    source = (ROOT / "runtime/src/viewer_hud.c").read_text()
    assert "config->hud_health >= 0 ? config->hud_health : 100" in source, (
        "an absent health must default to the game's full starting health, not 0%"
    )
    assert "WEAPON_ID_%s" in source, (
        "an absent weapon must resolve from the WEAPONS/<name> file being run"
    )
    assert "strcmp(key, \"health\")" not in source
    assert "health = 55" not in source and "weapon = 4" not in source and "weapon = 5" not in source


def test_the_section_values_reach_the_viewer_configuration() -> None:
    section_header = (ROOT / "runtime/include/runtime_vm.h").read_text()
    for field in ("hud_weapon", "hud_ammo", "hud_mag", "hud_health"):
        assert field in section_header, f"RtVmSection does not carry {field}"
    parser = (ROOT / "runtime/src/runtime_vm.c").read_text()
    for key in ("weapon", "ammo", "mag", "health"):
        assert f'strcmp(key, "{key}")' in parser, f"the ini parser does not read '{key}'"
    viewer_header = (ROOT / "runtime/include/viewer.h").read_text()
    for field in ("hud_weapon", "hud_ammo", "hud_mag", "hud_health"):
        assert field in viewer_header, f"ViewerConfig does not carry {field}"
    viewer = (ROOT / "runtime/src/viewer.c").read_text()
    assert 'viewer_presentation_for_kind(section ? section->kind : "")' in viewer, (
        "the viewer does not resolve the section kind through the presentation table"
    )
    assert "g_viewer.presentation->shows_hud" in viewer, "the viewer does not recognise the HUD presentation"
    for field in ("section->hud_weapon", "section->hud_ammo", "section->hud_mag", "section->hud_health"):
        assert field in viewer, f"the viewer drops {field}"


def test_the_hud_module_draws_with_the_game_hud_natives() -> None:
    source = (ROOT / "runtime/src/viewer_hud.c").read_text()
    for native in HUD_NATIVES:
        assert native in source, f"the HUD module does not call the game's {native}"
    for value in ("config->hud_weapon", "config->hud_ammo", "config->hud_mag", "config->hud_health"):
        assert value in source, f"the HUD draw ignores {value}"


def test_the_hud_module_has_no_raw_guest_memory_pokes() -> None:
    source = (ROOT / "runtime/src/viewer_hud.c").read_text()
    for banned in ("memcpy(g_mem", "_guest_u32", "WR32(", "WR64(", "RD32(", "RD64("):
        assert banned not in source, f"raw guest-memory poke in the HUD module: {banned}"
    assert "igi_ptr((uintptr_t)0x" not in source, "hard-coded guest address in the HUD module"
