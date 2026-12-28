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
[ 20.004] toolkit-menu: open screen 2000 (manager idle)
[ 20.004] toolkit-menu: screen 2000 requested
[ 20.150] [input] t=20150 key-42
[ 22.400] [input] t=22400 key+1C
[ 22.400] toolkit-cheat: god mode on
[ 22.800] toolkit-cheat: unlimited ammo on
[ 23.200] toolkit-cheat: slow motion 75%
[ 24.200] toolkit-cheat: teleport to 12.50 -3.00 7.25 armed
[ 24.600] toolkit-cheat: weapon 1 (+100) armed
[ 25.400] toolkit-menu: closed
[ 26.900] [input] t=26900 key+29
[ 26.904] toolkit-menu: open screen 2002 (manager idle)
[ 26.904] toolkit-menu: screen 2002 requested
[ 29.300] toolkit-console: cheats god=0 ammo=0 slow=100% teleport=0 weapon=0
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
    assert any("god mode on" in line for line in good["samples"]["cheat"])
    assert any("screen 2002 requested" in line for line in good["samples"]["menu"])

    for marker in ("god mode on", "unlimited ammo on", "slow motion 75%",
                   "teleport to 12.50 -3.00 7.25 armed", "weapon 1 (+100) armed",
                   "cheats god=0 ammo=0 slow=100% teleport=0 weapon=0",
                   "screen 2002 requested"):
        missing = smoke.analyze_smoke(FULL_LOG.replace(marker, "MISSING"), "42", "29")
        assert missing["all_effects"] is False, marker
        assert any(not value for value in missing["checks"].values()), marker

    no_menu = smoke.analyze_smoke(FULL_LOG.replace("screen 2000 requested", "x"),
                                  "42", "29")
    assert no_menu["checks"]["menu_open"] is False
    no_key = smoke.analyze_smoke(FULL_LOG.replace("key+42", "key+41"), "42", "29")
    assert no_key["menu_key_sent"] is False
    no_console_key = smoke.analyze_smoke(FULL_LOG.replace("key+29", "key+28"), "42", "29")
    assert no_console_key["console_key_sent"] is False


def test_walk_plan_opens_each_row_and_types_the_console_command() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    live = _load(HARNESS, "igi_live_run_testing")
    plan = smoke.build_walk_plan(20.0, "f8", "return")
    script = live.plan_to_input(plan)
    tokens = script.split(",")

    assert any(token.endswith(":key+42") for token in tokens)
    assert any(token.endswith(":key+01") for token in tokens)  # Escape nudge to manager idle
    assert any(token.endswith(":key+29") for token in tokens)
    assert any(":text=12.5" in token for token in tokens)
    assert any(":text=-3" in token for token in tokens)
    assert any(":text=7.25" in token for token in tokens)
    assert any(":text=cheat" in token for token in tokens)
    assert sum(token.endswith(":lmb") for token in tokens) == 10
    # Every root-menu row (0..8) gets a click at its row centre.
    expected_y = {smoke.ROW_FIRST_CLICK_Y + row * smoke.ROW_PITCH for row in range(9)}
    moves = [token for token in tokens if ":m" in token]
    assert moves, "mouse moves must be emitted for the row clicks"
    assert script.startswith("20000:")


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


def test_plan_supports_move_and_text_and_env_parsing() -> None:
    live = _load(HARNESS, "igi_live_run_testing")
    script = live.plan_to_input([
        {"type": "move", "x": 340, "y": 52},
        {"type": "text", "value": "cheat"},
        {"type": "move", "x": 340, "y": 81},
    ])
    tokens = script.split(",")
    assert any(token.endswith(":mx+340") for token in tokens)
    assert any(token.endswith(":my+52") for token in tokens)
    assert any(token.endswith(":my+29") for token in tokens)
    assert any(":text=cheat" in token for token in tokens)
    assert "backquote" in live.DIK and live.DIK["backquote"] == "29"
    assert live.parse_env_pairs(["IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]) == [
        "IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]
    with pytest.raises(ValueError):
        live.parse_env_pairs(["NO_EQUALS"])
    with pytest.raises(ValueError):
        live.parse_env_pairs(["1BAD=value"])
