"""Tests for scripts/mods_menu_smoke.py log analysis and plan generation."""
from __future__ import annotations

import configparser
import importlib.util
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SMOKE = ROOT / "scripts" / "mods_menu_smoke.py"
HARNESS = ROOT / "scripts" / "igi_live_run_testing.py"


def _load(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


LOG_WITH_MENU_AND_TOGGLE = """\
[  0.000] config: igi.ini | execution.mode=hybrid | toolkit=1
[ 18.000] [input] t=18000 key+42
[ 18.004] toolkit-menu: menu screens built in the game MenuManager
[ 18.004] toolkit-menu: request screen 2000 on manager 05CFFEAC state 9
[ 18.004] toolkit-menu: requested screen 2000 (state 6 screen 2000)
[ 19.150] [input] t=19150 key+1C
[ 19.160] toolkit-cheat: god mode on
"""


def test_analyze_smoke_requires_menu_open_toggle_and_key_delivery() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    good = smoke.analyze_smoke(LOG_WITH_MENU_AND_TOGGLE, smoke.DEFAULT_MENU_PATTERN,
                               smoke.DEFAULT_TOGGLE_PATTERN, "42")
    assert good["menu_opened"] is True
    assert good["row_toggled"] is True
    assert good["menu_key_sent"] is True
    assert any("request screen 2000" in line for line in good["menu_lines"])
    assert any("god mode on" in line for line in good["cheat_lines"])

    no_toggle = smoke.analyze_smoke(
        LOG_WITH_MENU_AND_TOGGLE.replace("[ 19.160] toolkit-cheat: god mode on\n", ""),
        smoke.DEFAULT_MENU_PATTERN, smoke.DEFAULT_TOGGLE_PATTERN, "42")
    assert no_toggle["menu_opened"] is True
    assert no_toggle["row_toggled"] is False

    no_menu = smoke.analyze_smoke(
        "\n".join(line for line in LOG_WITH_MENU_AND_TOGGLE.splitlines()
                  if "toolkit-menu:" not in line),
        smoke.DEFAULT_MENU_PATTERN, smoke.DEFAULT_TOGGLE_PATTERN, "42")
    assert no_menu["menu_opened"] is False
    assert no_menu["row_toggled"] is True

    no_key = smoke.analyze_smoke(
        LOG_WITH_MENU_AND_TOGGLE.replace("key+42", "key+41"),
        smoke.DEFAULT_MENU_PATTERN, smoke.DEFAULT_TOGGLE_PATTERN, "42")
    assert no_key["menu_key_sent"] is False


def test_build_plan_sends_f8_and_activation_through_harness_dik() -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    live = _load(HARNESS, "igi_live_run_testing")
    plan = smoke.build_plan(20.0, "f8", "return")
    script = live.plan_to_input(plan)
    tokens = script.split(",")
    assert any(token.endswith(":key+42") for token in tokens)
    assert any(token.endswith(":key-42") for token in tokens)
    assert any(token.endswith(":key+1C") for token in tokens)
    assert any(token.endswith(":key-1C") for token in tokens)
    assert any(token.endswith(":key+D0") for token in tokens)
    assert tokens[0].startswith("20000:")


def test_prepare_smoke_ini_pins_hybrid_and_toolkit_menu(tmp_path: Path) -> None:
    smoke = _load(SMOKE, "mods_menu_smoke")
    destination = tmp_path / "smoke.ini"
    smoke.prepare_smoke_ini(ROOT / "scripts" / "config.ini", destination, "F8")
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read(destination)
    assert parser.get("execution", "mode") == "hybrid"
    assert parser.get("toolkit", "enabled") == "true"
    assert parser.get("toolkit", "menu_key") == "F8"


def test_parse_env_pairs_accepts_extra_environment_and_rejects_bad_pairs() -> None:
    live = _load(HARNESS, "igi_live_run_testing")
    assert live.parse_env_pairs(["IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]) == [
        "IGI_NO_HOST_INPUT=1", "IGI_HEADLESS=1"]
    assert live.parse_env_pairs(None) == []
    with pytest.raises(ValueError):
        live.parse_env_pairs(["NO_EQUALS"])
    with pytest.raises(ValueError):
        live.parse_env_pairs(["1BAD=value"])
