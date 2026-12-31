#!/usr/bin/env python3
"""Live smoke test for the Reversed Mods menu (hybrid mode, macOS).

Launches a built ``igi1`` directly with ``IGI_INPUT`` in hybrid mode (no
debugger), opens the Reversed Mods menu with the menu key (F8 by default),
walks every root-menu row through the game's own focus handling, and then uses
the ``~`` console command page.  The toolkit defers the first open until the
MenuManager leaves its gameplay state, so the plan presses Escape right after
F8; the pending Reversed Mods screen opens on the next tick.  The run is
headless-friendly (``--headless`` sets ``IGI_HEADLESS=1``) and ignores host
input (``IGI_NO_HOST_INPUT=1``) so only the scripted keys fire.

The walk, in order, with the log marker each step must leave behind:

* Health row            -> ``toolkit-cheat: health on``
* Unlimited Ammo row     -> ``toolkit-cheat: ammo on``
* Anaconda Ammo row      -> ``toolkit-cheat: anaconda on``
* Slow Motion strip      -> ten Left presses step 100% down to 50%
  (``toolkit-cheat: slow motion 50%``)
* Teleport X/Y/Z rows    -> ``toolkit-cheat: teleport to 12.50 -3.00 7.25 armed``
  (each axis is typed into its InputBox before the Teleport action row runs)
* Add Weapon row       -> ``toolkit-cheat: weapon 1 (+100) armed``
* Reset All row          -> confirmed by the console ``status`` line
  ``toolkit-console: status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0``
* Debug Overlay row      -> ``toolkit-menu: screen <overlay> requested`` and
  its Back row returns to the root screen
* Console row + ``status`` and ``frobnicate`` -> one console frame per command
  (``toolkit-menu: console frame ... "> status OK ..."`` and a FAILED frame)
* Resume row + F8 reopen -> the menu closes and reopens at the root screen
* F12 capture          -> one PNG of the Reversed Mods page and one of the
  console page, checked for a PNG signature and non-zero size
* ``~`` console + ``status`` -> a second console state line

Row selection uses the menu's keyboard focus (title is focus item 0, row i is
item i+1; Down/Up move focus, Return activates the focused row's On Click
script from the recovered MenuManager input path).  The Left/Right toggle path
flips Health with Left after Right, and the mouse path reopens the root page and
clicks the toggle boxes through the fullscreen cursor mapping.

    # full walk against the built game (level 4, 60 s)
    python3 scripts/mods_menu_smoke.py --binary build/igi1 --game-dir ~/Downloads/IGI

    # headless session
    python3 scripts/mods_menu_smoke.py --headless

    # show the generated plan and command without launching the game
    python3 scripts/mods_menu_smoke.py --dry-run
"""
from __future__ import annotations

import argparse
import configparser
import importlib.util
import json
import os
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
HARNESS = REPO / "scripts" / "igi_live_run_testing.py"

# Reversed Mods root menu rows: 12 rows; row i is focus item i+1 because the
# title is item 0.  The overlay page has four rows (focus items 1..4) and the
# console page one input row.
TELEPORT_X_TEXT = "12.5"
TELEPORT_Y_TEXT = "-3"
TELEPORT_Z_TEXT = "7.25"
CONSOLE_PAGE_COMMAND = "status"
CONSOLE_KEY_COMMAND = "status"
CONSOLE_HISTORY_COMMAND = "status"
JUMP_COMMAND = "jump 70"
SPEED_COMMAND = "speed 30"
FROBNICATE_COMMAND = "frobnicate"
FPS_COMMAND = "fps 60"
DEBUG_ON_COMMAND = "debug on"
DEBUG_OFF_COMMAND = "debug off"

# Reversed Mods layout (runtime/src/toolkit_menu.c, toolkit_menu_game.c): the
# root page sits at frame (160, 10), rows start 20 px below the title, the
# pitch is 26 px (height 25 + 1 spacing).  The toolkit pointer dispatcher hit
# tests the row frame in that same layout space; scripted IGI_INPUT mouse
# coordinates are the game-space coordinates the platform hands the toolkit.
MENU_FRAME_X = 160
MENU_FRAME_WIDTH = 360
MENU_FRAME_Y = 10
MENU_TITLE_HEIGHT = 20
MENU_ROW_HEIGHT = 25
MENU_ROW_PITCH = 26
MENU_CLICK_X = 300
CAPTURE_KEY = "F12"
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"

SCREEN_IDS_PATTERN = r"toolkit-menu: screen ids root (\d+) overlay (\d+) console (\d+)"


def _load_harness():
    spec = importlib.util.spec_from_file_location("igi_live_run_testing", HARNESS)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def prepare_smoke_ini(source: Path, destination: Path, menu_key: str,
                      capture_dir: Path | None = None) -> None:
    """Copy the game ini and pin the toolkit options the walk needs."""
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read_string(source.read_text())
    if not parser.has_section("execution"):
        parser.add_section("execution")
    parser.set("execution", "mode", "hybrid")
    if not parser.has_section("toolkit"):
        parser.add_section("toolkit")
    parser.set("toolkit", "enabled", "true")
    parser.set("toolkit", "menu_key", menu_key)
    parser.set("toolkit", "console", "true")
    parser.set("toolkit", "console_file", "")
    parser.set("toolkit", "overlay", "false")
    parser.set("toolkit", "capture", "true" if capture_dir else "false")
    parser.set("toolkit", "capture_key", CAPTURE_KEY)
    parser.set("toolkit", "capture_dir", str(capture_dir.resolve()) if capture_dir else "")
    if not parser.has_section("logging"):
        parser.add_section("logging")
    parser.set("logging", "enabled", "true")
    parser.set("logging", "level", "info")
    for key in ("native_calls", "guest_calls", "dispatch", "rendering",
                "render", "resources", "memory", "audio", "player", "movement",
                "physics", "collision", "animation", "native_methods"):
        parser.set("logging", key, "false")
    parser.set("logging", "log_delay", "10")
    with destination.open("w") as handle:
        parser.write(handle)


def _key(plan: list[dict], key: str, wait: float = 0.5, hold: float = 0.15) -> None:
    plan.append({"type": "key", "key": key, "hold": hold})
    plan.append({"type": "wait", "seconds": wait})


def _focus_step(plan: list[dict], key: str, count: int) -> None:
    for _ in range(count):
        _key(plan, key, wait=0.45)


def _capture(plan: list[dict], wait: float = 1.0) -> None:
    _key(plan, CAPTURE_KEY.lower(), wait=wait, hold=0.15)


def row_click_point(row_index: int) -> tuple[int, int]:
    """Pointer position that hits a root-menu row's frame."""
    y = (MENU_FRAME_Y + MENU_TITLE_HEIGHT + row_index * MENU_ROW_PITCH
         + MENU_ROW_HEIGHT // 2)
    return MENU_CLICK_X, y


def _click(plan: list[dict], x: int, y: int) -> None:
    plan.append({"type": "move", "x": x, "y": y})
    plan.append({"type": "wait", "seconds": 0.15})
    plan.append({"type": "mouse", "button": "lmb"})
    plan.append({"type": "wait", "seconds": 0.4})


def _submit_input(plan: list[dict], text: str, toggle_key: str) -> None:
    _key(plan, "return", wait=0.6)
    for _ in range(20):
        _key(plan, "backspace", wait=0.05, hold=0.05)
    plan.append({"type": "text", "value": text})
    plan.append({"type": "wait", "seconds": 0.6})
    _key(plan, toggle_key, wait=0.7)


def _console_command(plan: list[dict], toggle_key: str, command: str) -> None:
    # The console keeps the previous command after Enter so it can be edited;
    # clear it before typing the next one.
    for _ in range(24):
        _key(plan, "backspace", wait=0.05, hold=0.05)
    plan.append({"type": "text", "value": command})
    plan.append({"type": "wait", "seconds": 0.3})
    _key(plan, toggle_key, wait=0.6)


def build_walk_plan(settle: float, menu_key: str, toggle_key: str) -> list[dict]:
    """Scripted input: open the menu, walk every row, then the ~ console."""
    plan: list[dict] = [
        {"type": "wait", "seconds": settle},
        {"type": "key", "key": menu_key, "hold": 0.15},
        {"type": "wait", "seconds": 0.3},
        # The toolkit defers the first open until the MenuManager leaves its
        # non-idle gameplay state; one Escape press brings it to the state
        # where the pending Reversed Mods screen opens on the next tick.
        {"type": "key", "key": "escape", "hold": 0.15},
        {"type": "wait", "seconds": 2.0},
    ]
    _capture(plan)                                   # Reversed Mods page screenshot

    # Mouse click on the whole Health row (frame x=160, y=10, title 20,
    # row pitch 26): the row hit test runs the same toggle action as Right.
    plan.append({"type": "move", "x": 300, "y": 42})
    plan.append({"type": "mouse", "button": "lmb"})
    plan.append({"type": "wait", "seconds": 0.5})

    # Root focus starts on item 0 (the title); row i is focus item i+1.
    _focus_step(plan, "down", 1)
    _focus_step(plan, "down", 1)
    _key(plan, "right", wait=0.35)                    # Ammo ON (Right toggles)
    _key(plan, "left", wait=0.35)                     # Ammo OFF (Left flips it back)
    _key(plan, "right", wait=0.35)                    # Ammo ON again
    _focus_step(plan, "down", 1)
    _key(plan, "right", wait=0.35)                    # Magz
    _focus_step(plan, "down", 1)
    _key(plan, "right", wait=0.35)                    # Anaconda Ammo
    _focus_step(plan, "down", 1)
    for _ in range(10):
        _key(plan, "left", wait=0.2)                  # Slow Motion strip: 100% -> 50%
    _focus_step(plan, "down", 1)                      # FPS Limit strip
    _key(plan, "right", wait=0.35)                    # FPS 30 -> 60
    _focus_step(plan, "down", 1)                      # Weather strip (row 6)
    _key(plan, "right", wait=0.45)                    # Off -> Rain
    _key(plan, "right", wait=0.45)                    # Rain -> Snow
    _key(plan, "left", wait=0.45)                     # Snow -> Rain
    _focus_step(plan, "down", 1)                      # Jump row
    _key(plan, "right", wait=0.35)                    # Jump step 27 -> 28
    _focus_step(plan, "down", 1)                      # Speed row
    _key(plan, "right", wait=0.35)                    # Speed step 1.75 -> 2.75
    _focus_step(plan, "down", 1)                      # Teleport (skip)
    _focus_step(plan, "down", 1)
    _submit_input(plan, TELEPORT_X_TEXT, toggle_key)   # Teleport X
    _focus_step(plan, "down", 1)
    _submit_input(plan, TELEPORT_Y_TEXT, toggle_key)   # Teleport Y
    _focus_step(plan, "down", 1)
    _submit_input(plan, TELEPORT_Z_TEXT, toggle_key)   # Teleport Z
    _focus_step(plan, "up", 3)
    _key(plan, "return", wait=0.4)                    # Teleport (armed)
    _focus_step(plan, "down", 4)
    _key(plan, "right", wait=0.4)                     # Weapon list selection
    _focus_step(plan, "down", 1)
    _submit_input(plan, "99", toggle_key)             # Ammo Amount
    _focus_step(plan, "down", 1)
    _key(plan, "return", wait=0.4)                    # Add Weapon

    # Resume so the armed teleport and weapon grant are applied by the player
    # bodies, then reopen at the root and click the fixed rows: Reset All,
    # the Debug Overlay toggle and the Console row.  Weather owns root row 6,
    # so every row below it moved down one.  A capture while the weather mode
    # is still Rain shows the precipitation in the world.
    _key(plan, "escape", wait=4.0)
    _capture(plan)                                   # gameplay with Rain
    _key(plan, menu_key, wait=2.0)
    x, y = row_click_point(16)
    _click(plan, x, y)                                 # Reset All
    x, y = row_click_point(17)
    _click(plan, x, y)                                 # Debug Overlay ON
    x, y = row_click_point(18)
    _click(plan, x, y)                                 # Console page
    _console_command(plan, toggle_key, CONSOLE_PAGE_COMMAND)
    _console_command(plan, toggle_key, JUMP_COMMAND)
    _console_command(plan, toggle_key, SPEED_COMMAND)
    _console_command(plan, toggle_key, FPS_COMMAND)
    _console_command(plan, toggle_key, DEBUG_ON_COMMAND)
    _console_command(plan, toggle_key, DEBUG_OFF_COMMAND)
    _console_command(plan, toggle_key, FROBNICATE_COMMAND)
    # Up/Down history: clear the box, Up recalls the last command, Enter re-runs it.
    for _ in range(24):
        _key(plan, "backspace", wait=0.05, hold=0.05)
    _key(plan, "up", wait=0.4)
    _key(plan, toggle_key, wait=0.7)
    _capture(plan)                                   # Console page screenshot
    _key(plan, "escape", wait=2.5)

    # Reopen through F8; Load Game is row 20, the Cheats page sits at row 21 above Resume (row 22).
    _key(plan, menu_key, wait=2.0)
    x, y = row_click_point(21)
    _click(plan, x, y)                                 # Cheats page
    _focus_step(plan, "down", 1)                       # Country strip
    _key(plan, "right", wait=0.45)                     # Stock -> Germany
    _key(plan, "right", wait=0.45)                     # Germany -> USA
    _focus_step(plan, "down", 1)                       # Hardcore toggle
    _key(plan, "right", wait=0.45)                     # Hardcore ON
    _focus_step(plan, "down", 1)                       # Win Input toggle
    _key(plan, "right", wait=0.45)                     # Win Input ON
    _focus_step(plan, "down", 1)                       # Back
    _key(plan, "return", wait=1.0)                     # back to the root page
    x, y = row_click_point(16)
    _click(plan, x, y)                                 # Reset All restores stock cheats
    x, y = row_click_point(22)
    _click(plan, x, y)                                 # Resume row

    # `~` opens the console directly for a second console command.
    _key(plan, "backquote", wait=2.0)
    _console_command(plan, toggle_key, CONSOLE_KEY_COMMAND)
    _key(plan, "escape", wait=0.3)

    # F9 opens the Debug Overlay settings page; toggle the overlay off/on,
    # select the green-box look, resume into gameplay to publish it, then
    # switch back to plain text and resume again.
    _key(plan, "F9", wait=2.0)
    _focus_step(plan, "down", 1)
    _key(plan, "right", wait=0.8)                    # Debug Overlay ON
    _focus_step(plan, "down", 1)
    _key(plan, "right", wait=0.5)                    # Green Box ON
    _key(plan, "escape", wait=6.0)
    _capture(plan)                                   # gameplay with 3-line overlay
    _key(plan, "F9", wait=1.5)
    x, y = row_click_point(1)
    _click(plan, x, y)                               # back to text only
    _key(plan, "escape", wait=4.0)
    return plan


def build_mouse_plan(settle: float, menu_key: str) -> list[dict]:
    """Scripted mouse clicks on the Reversed Mods toggle rows."""
    plan: list[dict] = [
        {"type": "wait", "seconds": settle},
        {"type": "key", "key": menu_key, "hold": 0.15},
        {"type": "wait", "seconds": 0.3},
        {"type": "key", "key": "escape", "hold": 0.15},
        {"type": "wait", "seconds": 2.0},
    ]
    for row_index in range(4):
        x, y = row_click_point(row_index)
        _click(plan, x, y)
    _key(plan, "escape", wait=1.0)
    return plan


def analyze_smoke(log_text: str, menu_key_code: str, console_key_code: str,
                  input_path: str = "keys") -> dict:
    """Check every expected effect, key delivery and marker sample in the log."""
    ids = re.search(SCREEN_IDS_PATTERN, log_text)
    if ids:
        root_id, overlay_id, console_id = (int(value) for value in ids.groups())
    else:
        root_id, overlay_id, console_id = 2000, 2001, 2002
    console_requests = len(re.findall(
        rf"toolkit-menu: screen {console_id} requested", log_text))
    closed_count = len(re.findall(r"toolkit-menu: closed", log_text))
    state_lines = len(re.findall(
        r"toolkit-console: status health=0 ammo=0 magz=0 anaconda=0 slow=100% teleport=0 weapon=0",
        log_text))
    capture_writes = re.findall(r"toolkit-capture: wrote (\S+) \((\d+)x(\d+)\)", log_text)
    click_count = len(re.findall(r"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+lmb\s*$", log_text))
    checks = {
        "screen_ids_logged": ids is not None,
        "menu_open": re.search(rf"toolkit-menu: screen {root_id} requested", log_text) is not None,
        "health_row_toggle": re.search(r"toolkit-menu: Health: ON", log_text) is not None,
        "health_mode_on": re.search(r"toolkit-cheat: health on", log_text) is not None,
        "arrow_key_left_off": re.search(
            r"toolkit-cheat: ammo off", log_text) is not None and
            re.search(r"toolkit-menu: Ammo: OFF", log_text) is not None,
        "arrow_key_down_focus": re.search(r"toolkit-menu: Ammo: ON", log_text) is not None,
        "arrow_key_up_focus": re.search(
            r"toolkit-menu: Teleport: target armed", log_text) is not None,
        "ammo_row_toggle": re.search(r"toolkit-menu: Ammo: ON", log_text) is not None,
        "unlimited_ammo_on": re.search(r"toolkit-cheat: ammo on", log_text) is not None,
        "magz_row": re.search(r"toolkit-menu: Magz: ON", log_text) is not None,
        "magz_on": re.search(r"toolkit-cheat: magz on", log_text) is not None,
        "anaconda_row": re.search(r"toolkit-menu: Anaconda Ammo: ON", log_text) is not None,
        "anaconda_on": re.search(r"toolkit-cheat: anaconda on", log_text) is not None,
        "slow_motion_row": re.search(r"toolkit-menu: slow motion 50%", log_text) is not None,
        "slow_motion_50": re.search(r"toolkit-cheat: slow motion 50%", log_text) is not None,
        "fps_row": re.search(r"toolkit-menu: fps limit 60", log_text) is not None,
        "weather_row": re.search(r"toolkit-menu: Weather: rain", log_text) is not None,
        "weather_snow_row": re.search(r"toolkit-menu: Weather: snow", log_text) is not None,
        "weather_mode_on": re.search(r"toolkit-cheat: weather rain", log_text) is not None,
        "weather_snow_on": re.search(r"toolkit-cheat: weather snow", log_text) is not None,
        "jump_row_step": (re.search(r"toolkit-cheat: jump 28$", log_text, re.M) is not None),
        "speed_row_step": (re.search(r"toolkit-cheat: speed 2\.75$", log_text, re.M) is not None),
        "console_frame_ok": re.search(
            r'toolkit-menu: console frame \d+ "> status OK', log_text) is not None,
        "console_frame_failed": re.search(
            r'toolkit-menu: console frame \d+ "> frobnicate FAILED', log_text) is not None,
        "teleport_axes_input": (re.search(r"toolkit-menu: teleport X set", log_text) is not None and
                                re.search(r"toolkit-menu: teleport Y set", log_text) is not None and
                                re.search(r"toolkit-menu: teleport Z set", log_text) is not None),
        "teleport_armed": re.search(
            r"toolkit-cheat: teleport to 12\.50 -3\.00 7\.25 armed", log_text) is not None,
        "teleport_applied": re.search(
            r"toolkit-cheat: teleport applied at 12\.50 -3\.00 7\.25", log_text) is not None,
        "weapon_list_selected": re.search(r"toolkit-menu: weapon selected \d+", log_text) is not None,
        "ammo_amount_input": re.search(r"toolkit-menu: weapon ammo 99$", log_text, re.M) is not None,
        "weapon_armed": re.search(
            r"toolkit-cheat: weapon \d+ \(\+99\) armed", log_text) is not None,
        "weapon_row_action": re.search(r"toolkit-menu: Add Weapon: armed", log_text) is not None,
        "weapon_equipped": re.search(r"toolkit-cheat: weapon \d+ \(\+99\) equipped", log_text) is not None,
        "console_fps": re.search(r"toolkit-console: fps 60$", log_text, re.M) is not None,
        "console_debug_on": re.search(r"toolkit-console: debug on$", log_text, re.M) is not None,
        "console_debug_off": re.search(r"toolkit-console: debug off$", log_text, re.M) is not None,
        "console_jump": (re.search(r"toolkit-console: jump 70$", log_text, re.M) is not None and
                         re.search(r"toolkit-cheat: jump 70$", log_text, re.M) is not None),
        "console_speed": (re.search(r"toolkit-console: speed 30$", log_text, re.M) is not None and
                          re.search(r"toolkit-cheat: speed 30$", log_text, re.M) is not None),
        "console_history_recall": re.search(
            r'toolkit-menu: console history recall "frobnicate"', log_text) is not None,
        "console_history_rerun": len(re.findall(
            r"toolkit-console: unknown command 'frobnicate'", log_text)) >= 2,
        "reset_all_menu": re.search(
            r"toolkit-menu: Reset All: every mod returned to stock", log_text) is not None,
        "reset_all_state": state_lines >= 1,
        "overlay_toggled": re.search(r"toolkit-overlay: shown", log_text) is not None,
        "overlay_hidden": re.search(r"toolkit-overlay: hidden", log_text) is not None,
        "overlay_green_box": re.search(r"toolkit-overlay: mode green box", log_text) is not None,
        "overlay_text_only": re.search(r"toolkit-overlay: mode text only", log_text) is not None,
        "overlay_f9_page": len(re.findall(rf"toolkit-menu: screen {overlay_id} requested", log_text)) >= 2,
        "debug_overlay_row": re.search(r"toolkit-menu: Debug Overlay: ON", log_text) is not None,
        "overlay_published": re.search(
            r"toolkit-overlay: published 3 lines", log_text) is not None,
        "overlay_live": (re.search(r"toolkit-overlay: shown", log_text) is not None and
                         re.search(r"toolkit-status: FPS", log_text) is None),
        "console_row_action": re.search(r"toolkit-menu: Console opened", log_text) is not None,
        "cheats_page_row": re.search(r"toolkit-menu: Cheats opened", log_text) is not None,
        "cheats_country_germany": re.search(
            r"toolkit-cheat: country germany via Main_ParseGermanyCB \(country='Germany' german=1\)",
            log_text) is not None,
        "cheats_country_usa": re.search(
            r"toolkit-cheat: country usa via Main_ParseUSACB \(country='USA' german=1\)",
            log_text) is not None,
        "cheats_country_strip": re.search(r"toolkit-menu: Country: usa", log_text) is not None,
        "cheats_hardcore": re.search(
            r"toolkit-cheat: hardcore on via Main_ParseHardcoreGermanCB \(german=0\)",
            log_text) is not None,
        "cheats_hardcore_row": re.search(r"toolkit-menu: Hardcore: ON", log_text) is not None,
        "cheats_wininput": re.search(
            r"toolkit-cheat: wininput on via Main_ParseWinInputCB \(win_input=1\)",
            log_text) is not None,
        "cheats_wininput_row": re.search(r"toolkit-menu: Win Input: ON", log_text) is not None,
        "cheats_reset_stock": re.search(
            r"toolkit-cheat: country stock via AppContext_SetCountry", log_text) is not None,
        "cheats_reset_wininput": re.search(
            r"toolkit-cheat: wininput off via AppContext_SetWinInput \(win_input=0\)",
            log_text) is not None,
        "console_row_open": console_requests >= 1,
        "console_key_command": state_lines >= 2,
        "resume_row_action": re.search(r"toolkit-menu: Resume", log_text) is not None,
        "resume_closed": closed_count >= 2,
        "console_opened_twice": console_requests >= 2,
        "no_crash_or_fatal": re.search(r"\b(?:CRASH|FATAL)\b", log_text) is None,
    }
    mouse_checks = {
        "screen_ids_logged": ids is not None,
        "menu_open": re.search(rf"toolkit-menu: screen {root_id} requested", log_text) is not None,
        "mouse_lmb_sent": click_count >= 4,
        "mouse_health_click": re.search(r"toolkit-cheat: health on", log_text) is not None,
        "mouse_ammo_click": re.search(r"toolkit-cheat: ammo on", log_text) is not None,
        "mouse_magz_click": re.search(r"toolkit-cheat: magz on", log_text) is not None,
        "mouse_anaconda_click": re.search(r"toolkit-cheat: anaconda on", log_text) is not None,
        "mouse_health_row": re.search(r"toolkit-menu: Health: ON", log_text) is not None,
        "mouse_ammo_row": re.search(r"toolkit-menu: Ammo: ON", log_text) is not None,
        "no_crash_or_fatal": re.search(r"\b(?:CRASH|FATAL)\b", log_text) is None,
    }
    if input_path == "mouse":
        checks = mouse_checks
    menu_key_sent = re.search(
        rf"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+key\+{re.escape(menu_key_code)}\s*$",
        log_text) is not None
    console_key_sent = re.search(
        rf"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+key\+{re.escape(console_key_code)}\s*$",
        log_text) is not None
    samples = {
        "menu": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-menu:.*$", log_text)][:30],
        "cheat": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-cheat:.*$", log_text)][:12],
        "console": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-console:.*$", log_text)][:10],
    }
    return {
        "checks": checks,
        "screen_ids": {"root": root_id, "overlay": overlay_id, "console": console_id},
        "captures": [
            {"path": path, "width": int(width), "height": int(height)}
            for path, width, height in capture_writes
        ],
        "menu_key_sent": menu_key_sent,
        "console_key_sent": console_key_sent,
        "samples": samples,
        "all_effects": all(checks.values()),
    }


def direct_env(args: argparse.Namespace, ini: Path, input_script: str,
               env: list[str]) -> dict[str, str]:
    environment = dict(os.environ)
    for key in list(environment):
        if key.startswith(("IGI_LOG_", "IGI_TOOLKIT", "IGI_CONFIG", "IGI_INPUT")):
            environment.pop(key, None)
    for pair in env:
        name, _, value = pair.partition("=")
        environment[name] = value
    environment["IGI_CONFIG"] = str(ini.resolve())
    environment["IGI_INPUT"] = input_script
    return environment


def run_direct(args: argparse.Namespace, ini: Path, input_script: str,
               env: list[str], done=None) -> tuple[str, int, bool]:
    """Run igi1 straight from the shell with IGI_INPUT (no debugger)."""
    log_path = args.out_dir / (
        f"{datetime.now():%Y%m%d-%H%M%S}-direct-L{args.level}.log")
    command = [str(args.binary), str(args.game_dir), f"Level{args.level}"]
    scheduled_ms = [int(match.group(1)) for match in re.finditer(r"(?:^|,)(\d+):", input_script)]
    duration = max(scheduled_ms, default=0) / 1000.0 + 3.0
    timed_out = False
    with log_path.open("w") as handle:
        proc = subprocess.Popen(
            command, stdout=handle, stderr=subprocess.STDOUT,
            env=direct_env(args, ini, input_script, env), cwd=str(args.game_dir),
            start_new_session=True)
        deadline = time.time() + duration
        while proc.poll() is None and time.time() < deadline:
            if done is not None:
                try:
                    if done(log_path.read_text(errors="replace")):
                        break
                except OSError:
                    pass
            time.sleep(0.15)
        if proc.poll() is None:
            timed_out = time.time() >= deadline
            proc.kill()
            proc.wait(timeout=5)
        returncode = proc.returncode
    return str(log_path), returncode, timed_out


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", type=Path, default=REPO / "build" / "igi1",
                        help="built igi1 binary (default: build/igi1)")
    parser.add_argument("--game-dir", type=Path, default=Path.home() / "Downloads" / "IGI",
                        help="game data directory containing IGI.EXE and missions/")
    parser.add_argument("--ini", type=Path, default=None,
                        help="source igi.ini (default: <game-dir>/igi.ini)")
    parser.add_argument("--levels", default="8,9",
                        help="comma-separated level numbers to load (default: 8,9)")
    parser.add_argument("--level", type=int, default=None,
                        help="single level override (kept for one-level invocations)")
    parser.add_argument("--seconds", type=int, default=60,
                        help="gameplay run time after startup (default: 60)")
    parser.add_argument("--settle", type=float, default=20.0,
                        help="seconds after launch before the menu key (default: 20)")
    parser.add_argument("--menu-key", default="F8",
                        help="menu key name, e.g. F8 (default: F8)")
    parser.add_argument("--toggle-key", default="return",
                        help="key that activates the focused row (default: return)")
    parser.add_argument("--input-path", choices=("keys", "mouse", "both"), default="both",
                        help="menu input path to exercise (default: both)")
    parser.add_argument("--headless", action="store_true",
                        help="run the game with IGI_HEADLESS=1 (no window)")
    parser.add_argument("--allow-host-input", action="store_true",
                        help="do not set IGI_NO_HOST_INPUT=1 (default ignores host input)")
    parser.add_argument("--out-dir", type=Path, default=None,
                        help="directory for the ini copy, plan, logs and report")
    parser.add_argument("--json", type=Path, default=None,
                        help="report path (default: <out-dir>/mods-menu-smoke.json)")
    parser.add_argument("--dry-run", action="store_true",
                        help="print the plan and direct command without running")
    args = parser.parse_args(argv)
    args.binary = args.binary.expanduser()
    if not args.binary.is_absolute():
        args.binary = (REPO / args.binary).resolve()
    args.game_dir = args.game_dir.expanduser()
    args.ini = (args.ini.expanduser() if args.ini else args.game_dir / "igi.ini")
    args.out_dir = (args.out_dir.expanduser() if args.out_dir
                    else REPO / "scratch" / "reports" / "mods-menu-smoke")
    args.json = args.json.expanduser() if args.json else args.out_dir / "mods-menu-smoke.json"
    if args.level is not None:
        args.level_list = [args.level]
    else:
        args.level_list = []
        for token in re.split(r"[\s,]+", args.levels):
            if not token:
                continue
            if not token.isdigit() or int(token) <= 0:
                parser.error(f"invalid level '{token}'")
            args.level_list.append(int(token))
        if not args.level_list:
            parser.error("no levels selected")
    return args


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    live = _load_harness()
    menu_key_token = args.menu_key.lower()
    if menu_key_token not in live.DIK:
        print(f"error: unknown menu key '{args.menu_key}' (known: {', '.join(sorted(live.DIK))})",
              file=sys.stderr)
        return 2
    if args.toggle_key.lower() not in live.DIK:
        print(f"error: unknown toggle key '{args.toggle_key}'", file=sys.stderr)
        return 2
    if not args.binary.is_file():
        print(f"error: built binary not found: {args.binary}", file=sys.stderr)
        return 2
    if not args.ini.is_file():
        print(f"error: game ini not found: {args.ini}", file=sys.stderr)
        return 2
    if not args.game_dir.is_dir():
        print(f"error: game directory not found: {args.game_dir}", file=sys.stderr)
        return 2

    args.out_dir.mkdir(parents=True, exist_ok=True)
    base_out_dir = args.out_dir
    base_json = args.json
    env = []
    if not args.allow_host_input:
        env.append("IGI_NO_HOST_INPUT=1")
    if args.headless:
        env.append("IGI_HEADLESS=1")

    results: list[dict] = []
    paths = ["keys", "mouse"] if args.input_path == "both" else [args.input_path]
    for level in args.level_list:
        for input_path in paths:
            suffix = f"{level}" if len(paths) == 1 and args.input_path == "keys" else f"{level}-{input_path}"
            level_dir = base_out_dir / f"level-{suffix}"
            level_dir.mkdir(parents=True, exist_ok=True)
            smoke_ini = level_dir / "smoke.igi.ini"
            plan_path = level_dir / "smoke-plan.json"
            capture_dir = level_dir / "captures" if input_path == "keys" else None
            if capture_dir is not None:
                capture_dir.mkdir(parents=True, exist_ok=True)
                for stale in capture_dir.glob("toolkit_*.png"):
                    stale.unlink()
            plan = (build_mouse_plan(args.settle, menu_key_token) if input_path == "mouse"
                    else build_walk_plan(args.settle, menu_key_token, args.toggle_key.lower()))
            prepare_smoke_ini(args.ini, smoke_ini, args.menu_key, capture_dir)

            input_script = live.plan_to_input(plan)
            required_keys = ([menu_key_token] if input_path == "mouse"
                             else [menu_key_token, "backquote", args.toggle_key.lower(), CAPTURE_KEY.lower()])
            for key_token in required_keys:
                if f"key+{live.DIK[key_token]}" not in input_script:
                    print(f"error: {key_token} missing from the generated input plan",
                          file=sys.stderr)
                    return 2
            if input_path == "mouse" and ":lmb" not in input_script:
                print("error: mouse click missing from the generated input plan",
                      file=sys.stderr)
                return 2
            plan_path.write_text(json.dumps(plan, indent=2) + "\n")

            args.out_dir = level_dir
            args.level = level
            command = [str(args.binary), str(args.game_dir), f"Level{level}"]
            if args.dry_run:
                print(f"level={level} path={input_path}\nbinary={args.binary}\ngame_dir={args.game_dir}\nini={smoke_ini}")
                print(f"input={input_script}")
                print("command=" + " ".join(command))
                continue

            print(f"mods-menu walk ({input_path}): level {level}, {args.seconds}s, menu key {args.menu_key}"
                  f"{' (headless)' if args.headless else ''}", flush=True)
            log_name, returncode, timed_out = run_direct(
                args, smoke_ini, input_script, env,
                done=lambda text, p=input_path: analyze_smoke(
                    text, live.DIK[menu_key_token], live.DIK["backquote"], p)["all_effects"])
            log_path = Path(log_name)
            if not log_path.is_file():
                print(f"error: direct run for level {level} produced no log", file=sys.stderr)
                return 2

            log_text = log_path.read_text(errors="replace")
            analysis = analyze_smoke(log_text, live.DIK[menu_key_token],
                                     live.DIK["backquote"], input_path)
            info = live.analyze_log(log_text, expected_mode="hybrid")
            crashed = bool(info.get("stop_reason") or info.get("runtime_errors"))
            captures = []
            screenshots_ok = True
            if capture_dir is not None:
                for shot in sorted(capture_dir.glob("toolkit_*.png")):
                    data = shot.read_bytes()
                    valid = len(data) > 1024 and data[:8] == PNG_SIGNATURE
                    captures.append({"path": str(shot), "bytes": len(data), "valid": valid})
                screenshots_ok = len(captures) >= 2 and all(item["valid"] for item in captures)
            checks = {**analysis["checks"], "screenshots_valid": screenshots_ok} if capture_dir else analysis["checks"]
            passed = (analysis["all_effects"] and analysis["menu_key_sent"]
                      and not crashed and screenshots_ok
                      and (input_path == "mouse" or analysis["console_key_sent"]))

            result = {
                "status": "pass" if passed else "fail",
                "input_path": input_path,
                "binary": str(args.binary),
                "game_dir": str(args.game_dir),
                "level": level,
                "seconds": args.seconds,
                "menu_key": args.menu_key,
                "menu_key_dik": live.DIK[menu_key_token],
                "headless": args.headless,
                "input": input_script,
                "log": str(log_path),
                "screen_ids": analysis["screen_ids"],
                "checks": checks,
                "captures": captures,
                "menu_key_sent": analysis["menu_key_sent"],
                "console_key_sent": analysis["console_key_sent"],
                "samples": analysis["samples"],
                "crashed": crashed,
                "stop_reason": info.get("stop_reason"),
                "runtime_errors": info.get("runtime_errors"),
                "returncode": returncode,
                "timed_out": timed_out,
            }
            level_json = level_dir / "mods-menu-smoke.json"
            level_json.write_text(json.dumps(result, indent=2) + "\n")
            results.append(result)

            print(f"level {level} ({input_path}) log: {log_path}")
            print(f"  menu key delivered: {'yes' if analysis['menu_key_sent'] else 'no'}")
            if input_path != "mouse":
                print(f"  console key delivered: {'yes' if analysis['console_key_sent'] else 'no'}")
            for name, ok in checks.items():
                print(f"  {'PASS' if ok else 'FAIL'}  {name}")
            for item in captures:
                print(f"  screenshot: {item['path']} ({item['bytes']} bytes, "
                      f"{'valid' if item['valid'] else 'INVALID'})")
            if crashed:
                print(f"  crash: {info.get('stop_reason') or info.get('runtime_errors')}")
            for category in ("cheat", "menu", "console"):
                lines = analysis["samples"][category]
                if lines:
                    print(f"  {category} lines:")
                    for line in lines:
                        print(f"    {line}")

    if args.dry_run:
        return 0

    summary = {
        "status": "pass" if results and all(r["status"] == "pass" for r in results) else "fail",
        "levels": results,
    }
    base_json.write_text(json.dumps(summary, indent=2) + "\n")
    print(f"mods-menu walk: {summary['status'].upper()} "
          f"(levels {','.join(str(r['level']) for r in results)}) ({base_json})")
    return 0 if summary["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
