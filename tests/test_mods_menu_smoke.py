"""Tests for scripts/mods_menu_smoke.py log analysis and walk-plan generation."""
from __future__ import annotations

import configparser
import importlib.util
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SMOKE = ROOT / "scripts" / "mods_menu_smoke.py"
HARNESS = ROOT / "scripts" / "igi_live_run_testing.py"

FULL_LOG = """\
[  0.000] config: igi.ini | execution.mode=hybrid | toolkit=1
[ 20.000] [input] t=20000 key+42
[ 20.004] toolkit-menu: screen ids root 2000 overlay 2040 console 2039
[ 20.004] toolkit-menu: open screen 2000
[ 20.004] toolkit-menu: screen 2000 requested
[ 20.150] [input] t=20150 key-42
[ 20.600] toolkit-capture: wrote captures/toolkit_000100.png (1280x720)
[ 22.400] toolkit-cheat: health on
[ 22.401] toolkit-menu: Health: ON
[ 22.800] toolkit-cheat: ammo on
[ 22.801] toolkit-menu: Ammo: ON
[ 22.850] toolkit-cheat: ammo off
[ 22.851] toolkit-menu: Ammo: OFF
[ 22.900] toolkit-cheat: ammo on
[ 22.901] toolkit-menu: Ammo: ON
[ 23.000] toolkit-menu: Magz: ON
[ 23.001] toolkit-cheat: magz on
[ 23.050] toolkit-menu: Anaconda Ammo: ON
[ 23.051] toolkit-cheat: anaconda on
[ 23.200] toolkit-cheat: slow motion 50%
[ 23.201] toolkit-menu: slow motion 50%
[ 23.300] toolkit-menu: fps limit 60
[ 23.310] toolkit-cheat: weather rain
[ 23.311] toolkit-menu: Weather: rain
[ 23.350] toolkit-cheat: weather snow
[ 23.351] toolkit-menu: Weather: snow
[ 23.400] toolkit-cheat: weather rain
[ 23.401] toolkit-menu: Weather: rain
[ 23.450] toolkit-cheat: jump 1025
[ 23.320] toolkit-cheat: speed 2.75
[ 25.350] toolkit-overlay: published 4 lines
[ 23.600] toolkit-menu: teleport X set
[ 23.700] toolkit-menu: teleport Y set
[ 23.800] toolkit-menu: teleport Z set
[ 24.200] toolkit-cheat: teleport to 12.50 -3.00 7.25 armed
[ 24.210] toolkit-cheat: teleport applied at 12.50 -3.00 7.25
[ 24.220] toolkit-menu: Teleport: target armed
[ 24.300] toolkit-menu: weapon selected 2
[ 24.400] toolkit-menu: weapon ammo 99
[ 24.600] toolkit-cheat: weapon 2 (+99) armed
[ 24.610] toolkit-cheat: weapon 2 (+99) equipped
[ 24.620] toolkit-menu: Add Weapon: armed
[ 24.900] toolkit-menu: Reset All: every mod returned to stock
[ 25.400] toolkit-overlay: shown
[ 25.401] toolkit-menu: Debug Overlay: ON
[ 25.500] toolkit-overlay: hidden
[ 25.600] toolkit-overlay: shown
[ 25.700] toolkit-overlay: mode green box
[ 25.800] toolkit-overlay: mode text only
[ 25.900] toolkit-menu: screen 2040 requested
[ 26.000] toolkit-menu: screen 2040 requested
[ 25.800] toolkit-menu: Console opened
[ 25.900] toolkit-menu: screen 2000 requested
[ 25.950] toolkit-menu: console frame 0 "> status OK health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0"
[ 26.100] toolkit-menu: console frame 1 "> frobnicate FAILED unknown command '"
[ 26.400] toolkit-capture: wrote captures/toolkit_000200.png (1280x720)
[ 26.500] toolkit-menu: screen 2039 requested
[ 26.900] toolkit-console: status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0
[ 26.910] toolkit-console: jump 70
[ 26.911] toolkit-cheat: jump 70
[ 26.920] toolkit-console: speed 30
[ 26.921] toolkit-cheat: speed 30
[ 26.950] toolkit-console: fps 60
[ 27.000] toolkit-console: debug on
[ 27.050] toolkit-console: debug off
[ 27.100] toolkit-console: unknown command 'frobnicate'
[ 27.150] toolkit-menu: console history recall "frobnicate"
[ 27.200] toolkit-console: unknown command 'frobnicate'
[ 27.200] toolkit-menu: Resume
[ 27.201] toolkit-menu: closed
[ 27.900] toolkit-menu: screen 2000 requested
[ 28.400] toolkit-menu: closed
[ 26.900] [input] t=26900 key+29
[ 29.300] toolkit-menu: open screen 2039
[ 29.300] toolkit-menu: screen 2039 requested
[ 30.000] toolkit-console: status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0
[ 30.500] toolkit-menu: closed
[ 31.000] toolkit-cheat: health on
[ 31.001] toolkit-menu: Health: ON
[ 31.400] toolkit-cheat: ammo on
[ 31.401] toolkit-menu: Ammo: ON
[ 31.700] toolkit-cheat: magz on
[ 31.701] toolkit-menu: Magz: ON
[ 32.000] toolkit-cheat: anaconda on
[ 32.001] toolkit-menu: Anaconda Ammo: ON
[ 33.000] toolkit-menu: Cheats opened
[ 33.100] toolkit-cheat: country germany via Main_ParseGermanyCB (country='Germany' german=1)
[ 33.101] toolkit-menu: Country: germany
[ 33.200] toolkit-cheat: country usa via Main_ParseUSACB (country='USA' german=1)
[ 33.201] toolkit-menu: Country: usa
[ 33.300] toolkit-cheat: hardcore on via Main_ParseHardcoreGermanCB (german=0)
[ 33.301] toolkit-menu: Hardcore: ON
[ 33.400] toolkit-cheat: wininput on via Main_ParseWinInputCB (win_input=1)
[ 33.401] toolkit-menu: Win Input: ON
[ 33.500] toolkit-cheat: country stock via AppContext_SetCountry (country='US' german=0)
[ 33.501] toolkit-cheat: hardcore off via AppContext_SetGerman (german=0)
[ 33.502] toolkit-cheat: wininput off via AppContext_SetWinInput (win_input=0)
"""


def _load(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_analyze_smoke_passes_only_with_every_effect_and_key() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    good = smoke.analyze_smoke(FULL_LOG, "42", "29")
    assert good["all_effects"] is True
    assert good["menu_key_sent"] is True
    assert good["console_key_sent"] is True
    assert any("health on" in line for line in good["samples"]["cheat"])
    assert any("screen 2039 requested" in line for line in good["samples"]["menu"])

    for marker in ("health on", "ammo on", "ammo off", "magz on", "anaconda on", "slow motion 50%",
                   "fps limit 60",
                   "toolkit-cheat: weather rain",
                   "toolkit-menu: Weather: rain",
                   "toolkit-menu: Weather: snow",
                   "toolkit-cheat: jump 1025", "toolkit-cheat: speed 2.75",
                   "toolkit-overlay: published 4 lines",
                   "toolkit-console: jump 70", "toolkit-console: speed 30",
                   'console history recall "frobnicate"',
                   "unknown command 'frobnicate'",
                   "teleport to 12.50 -3.00 7.25 armed",
                   "teleport applied at 12.50 -3.00 7.25",
                   "weapon 2 (+99) armed", "weapon 2 (+99) equipped",
                   "toolkit-menu: Cheats opened",
                   "country germany via Main_ParseGermanyCB (country='Germany' german=1)",
                   "country usa via Main_ParseUSACB (country='USA' german=1)",
                   "toolkit-menu: Country: usa",
                   "hardcore on via Main_ParseHardcoreGermanCB (german=0)",
                   "toolkit-menu: Hardcore: ON",
                   "wininput on via Main_ParseWinInputCB (win_input=1)",
                   "toolkit-menu: Win Input: ON",
                   "country stock via AppContext_SetCountry",
                   "wininput off via AppContext_SetWinInput (win_input=0)",
                   "status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0",
                   "toolkit-overlay: shown",
                   "toolkit-overlay: hidden",
                   "toolkit-overlay: mode green box",
                   "toolkit-overlay: mode text only",
                   "> status OK ",
                   "> frobnicate FAILED",
                   "screen 2039 requested"):
        missing = smoke.analyze_smoke(FULL_LOG.replace(marker, "MISSING"), "42", "29")
        assert missing["all_effects"] is False, marker
        assert any(not value for value in missing["checks"].values()), marker

    for bad_line in ("CRASH sig=10 eax=FFFFFFFF", "FATAL: ListBox bind failed"):
        corrupted = smoke.analyze_smoke(FULL_LOG + bad_line + "\n", "42", "29")
        assert corrupted["checks"]["no_crash_or_fatal"] is False, bad_line
        assert corrupted["all_effects"] is False, bad_line

    no_menu = smoke.analyze_smoke(FULL_LOG.replace("screen 2000 requested", "x"),
                                  "42", "29")
    assert no_menu["checks"]["menu_open"] is False
    no_key = smoke.analyze_smoke(FULL_LOG.replace("key+42", "key+41"), "42", "29")
    assert no_key["menu_key_sent"] is False
    no_console_key = smoke.analyze_smoke(FULL_LOG.replace("key+29", "key+28"), "42", "29")
    assert no_console_key["console_key_sent"] is False


def test_walk_plan_navigates_rows_and_types_the_console_command() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    live = _load(HARNESS, "igi_live_run_testing")
    plan = smoke.build_walk_plan(20.0, "f8", "return")
    script = live.plan_to_input(plan)
    tokens = script.split(",")

    assert any(token.endswith(":key+42") for token in tokens)
    assert any(token.endswith(":key+01") for token in tokens)  # Escape nudge to manager idle
    assert any(token.endswith(":key+29") for token in tokens)
    assert any(token.endswith(":key+D0") for token in tokens)  # Down moves the row focus
    assert any(token.endswith(":key+C8") for token in tokens)  # Up returns to Teleport
    assert sum(token.endswith(":key+1C") for token in tokens) >= 12
    assert any(":text=12.5" in token for token in tokens)
    assert any(":text=-3" in token for token in tokens)
    assert any(":text=7.25" in token for token in tokens)
    assert sum(":text=status" in token for token in tokens) == 2
    assert sum(":text=jump 70" in token for token in tokens) == 1
    assert sum(":text=speed 30" in token for token in tokens) == 1
    assert sum(":text=frobnicate" in token for token in tokens) == 1
    assert sum(":text=fps 60" in token for token in tokens) == 1
    assert sum(":text=debug on" in token for token in tokens) == 1
    assert sum(":text=debug off" in token for token in tokens) == 1
    assert sum(":text=99" in token for token in tokens) == 1
    assert sum(token.endswith(":key+CB") for token in tokens) >= 10  # Slow Motion strip Left
    assert sum(token.endswith(":key+CD") for token in tokens) >= 4  # Right/Left on toggles
    assert script.startswith("20000:")


def test_mouse_plan_clicks_toggle_rows_through_cursor_mapping() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    live = _load(HARNESS, "igi_live_run_testing")
    plan = smoke.build_mouse_plan(20.0, "f8")
    script = live.plan_to_input(plan)
    tokens = script.split(",")
    assert smoke.row_click_point(0) == (300, 42)
    assert smoke.row_click_point(1) == (300, 68)
    assert smoke.row_click_point(3) == (300, 120)
    assert sum(token.endswith(":lmb") for token in tokens) == 4
    assert any(token.endswith(":mx+300") for token in tokens)
    assert any(token.endswith(":my+42") for token in tokens)
    assert any(token.endswith(":key+42") for token in tokens)
    assert script.startswith("20000:")


MOUSE_LOG = """\
[ 20.000] [input] t=20000 key+42
[ 20.004] toolkit-menu: screen ids root 2000 overlay 2040 console 2039
[ 20.004] toolkit-menu: screen 2000 requested
[ 20.150] [input] t=20150 key-42
[ 22.600] [input] t=22600 mx+809
[ 22.601] [input] t=22600 my+292
[ 22.800] [input] t=22800 lmb
[ 23.000] toolkit-cheat: health on
[ 23.001] toolkit-menu: Health: ON
[ 23.550] [input] t=23550 lmb
[ 23.750] toolkit-cheat: ammo on
[ 23.751] toolkit-menu: Ammo: ON
[ 24.440] [input] t=24440 lmb
[ 24.640] toolkit-cheat: magz on
[ 24.641] toolkit-menu: Magz: ON
[ 25.330] [input] t=25330 lmb
[ 25.530] toolkit-cheat: anaconda on
[ 25.531] toolkit-menu: Anaconda Ammo: ON
"""


def test_analyze_mouse_path_requires_clicks_and_toggle_effects() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    good = smoke.analyze_smoke(MOUSE_LOG, "42", "29", "mouse")
    assert good["all_effects"] is True
    assert good["checks"]["mouse_lmb_sent"] is True
    assert smoke.analyze_smoke(MOUSE_LOG, "42", "29", "keys")["all_effects"] is False
    for marker in ("health on", "ammo on", "magz on", "anaconda on",
                   "toolkit-menu: Health: ON", "toolkit-menu: Ammo: ON"):
        missing = smoke.analyze_smoke(MOUSE_LOG.replace(marker, "MISSING"), "42", "29", "mouse")
        assert missing["all_effects"] is False, marker
    no_click = smoke.analyze_smoke(MOUSE_LOG.replace(" lmb", " key+1C"), "42", "29", "mouse")
    assert no_click["checks"]["mouse_lmb_sent"] is False
    assert no_click["all_effects"] is False


def test_prepare_smoke_ini_pins_hybrid_and_toolkit_console(tmp_path: Path) -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    destination = tmp_path / "smoke.ini"
    smoke.prepare_smoke_ini(ROOT / "scripts" / "config.ini", destination, "F8")
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read(destination)
    assert parser.get("execution", "mode") == "hybrid"
    assert parser.get("toolkit", "enabled") == "true"
    assert parser.get("toolkit", "menu_key") == "F8"
    assert parser.get("toolkit", "console") == "true"
    assert parser.get("toolkit", "console_file") == ""

    shots = tmp_path / "shots"
    smoke.prepare_smoke_ini(ROOT / "scripts" / "config.ini", destination, "F8", shots)
    parser.read(destination)
    assert parser.get("toolkit", "capture") == "true"
    assert parser.get("toolkit", "capture_dir") == str(shots.resolve())
    assert parser.get("toolkit", "capture_key") == "F12"


def test_plan_supports_move_and_text_and_env_parsing() -> None:
    live = _load(HARNESS, "igi_live_run_testing")
    script = live.plan_to_input([
        {"type": "move", "x": 340, "y": 52},
        {"type": "text", "value": "status"},
        {"type": "move", "x": 340, "y": 81},
    ])
    tokens = script.split(",")
    assert any(token.endswith(":mx+340") for token in tokens)
    assert any(token.endswith(":my+52") for token in tokens)
    assert any(token.endswith(":my+29") for token in tokens)
    assert any(":text=status" in token for token in tokens)
    assert "backquote" in live.DIK and live.DIK["backquote"] == "29"
    assert live.parse_env_pairs(["IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]) == [
        "IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]
    with pytest.raises(ValueError):
        live.parse_env_pairs(["NO_EQUALS"])
    with pytest.raises(ValueError):
        live.parse_env_pairs(["1BAD=value"])
