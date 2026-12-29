#!/usr/bin/env python3
"""Live smoke test for the Reversed Mods menu (hybrid mode, macOS).

Drives a built ``igi1`` through the existing live harness
(``scripts/igi_live_run_testing.py``) in hybrid mode, opens the Reversed Mods
menu with the menu key (F8 by default), walks every root-menu row once, and
then uses the ``~`` console command page.  The toolkit defers the open until
the game's MenuManager is idle, so the plan presses Escape right after F8 to
bring the manager out of its gameplay state; the pending screen 2000 opens on
the next tick.  The run is headless-friendly (``--headless`` sets
``IGI_HEADLESS=1``) and ignores host input (``IGI_NO_HOST_INPUT=1``) so
only the scripted keys and clicks fire.

The walk, in order, with the log marker each step must leave behind:

* God Mode row           -> ``toolkit-cheat: god mode on``
* Unlimited Ammo row     -> ``toolkit-cheat: unlimited ammo on``
* Slow Motion row        -> ``toolkit-cheat: slow motion 75%``
* Teleport X/Y/Z rows    -> ``toolkit-cheat: teleport to 12.50 -3.00 7.25 armed``
  (each axis is typed into its InputBox before the Teleport action row runs)
* Weapon Spawn row       -> ``toolkit-cheat: weapon 1 (+100) armed``
* Reset All row          -> confirmed by the console ``cheat`` state line
  ``toolkit-console: cheats god=0 ammo=0 slow=100% teleport=0 weapon=0``
* ``~`` console + ``cheat`` command -> ``toolkit-menu: screen 2002 requested``
  and the console state line above

Row clicks use the menu's own geometry (frame x=160, width=360, first row
y=40, pitch 29) in game coordinates, with the scripted mouse starting at
(0, 0) because host input is disabled.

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
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
HARNESS = REPO / "scripts" / "igi_live_run_testing.py"

# Reversed Mods root menu rows: 12 rows at 25 px height + 4 px spacing inside
# a 360 px wide frame at x=160, starting at y=40 (runtime/src/toolkit_menu.c).
ROW_CLICK_X = 340
ROW_FIRST_CLICK_Y = 52
ROW_PITCH = 29
ROW_GOD = 0
ROW_AMMO = 1
ROW_SLOW = 2
ROW_TELEPORT = 3
ROW_TELEPORT_X = 4
ROW_TELEPORT_Y = 5
ROW_TELEPORT_Z = 6
ROW_WEAPON = 7
ROW_RESET = 8
ROW_CONSOLE_INPUT_Y = 52

TELEPORT_X_TEXT = "12.5"
TELEPORT_Y_TEXT = "-3"
TELEPORT_Z_TEXT = "7.25"
CONSOLE_COMMAND = "cheat"

EXPECTED_EFFECTS = {
    "menu_open": r"toolkit-menu: screen (?:2000|900) requested",
    "god_mode_on": r"toolkit-cheat: god mode on",
    "unlimited_ammo_on": r"toolkit-cheat: unlimited ammo on",
    "slow_motion_75": r"toolkit-cheat: slow motion 75%",
    "teleport_armed": r"toolkit-cheat: teleport to 12\.50 -3\.00 7\.25 armed",
    "weapon_armed": r"toolkit-cheat: weapon 1 \(\+100\) armed",
    "reset_all_state": r"toolkit-console: cheats god=0 ammo=0 slow=100% teleport=0 weapon=0",
    "console_open": r"toolkit-menu: screen (?!2000\b)\d+ requested",
}


def _load_harness():
    spec = importlib.util.spec_from_file_location("igi_live_run_testing", HARNESS)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def prepare_smoke_ini(source: Path, destination: Path, menu_key: str) -> None:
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
    with destination.open("w") as handle:
        parser.write(handle)


def _click(plan: list[dict], row: int, wait: float = 0.35) -> None:
    plan.append({"type": "move", "x": ROW_CLICK_X,
                 "y": ROW_FIRST_CLICK_Y + row * ROW_PITCH})
    plan.append({"type": "mouse", "button": "lmb", "clicks": 1})
    plan.append({"type": "wait", "seconds": wait})


def _type_and_submit(plan: list[dict], row: int, text: str, toggle_key: str) -> None:
    _click(plan, row, wait=0.25)
    plan.append({"type": "text", "value": text})
    plan.append({"type": "wait", "seconds": 0.1})
    plan.append({"type": "key", "key": toggle_key, "hold": 0.15})
    plan.append({"type": "wait", "seconds": 0.35})


def build_walk_plan(settle: float, menu_key: str, toggle_key: str) -> list[dict]:
    """Scripted input: open the menu, walk every row, then the ~ console."""
    plan: list[dict] = [
        {"type": "wait", "seconds": settle},
        {"type": "key", "key": menu_key, "hold": 0.15},
        {"type": "wait", "seconds": 0.3},
        # The toolkit defers the open until the MenuManager leaves its
        # non-idle gameplay state; one Escape press brings it to the idle
        # state, and the pending Reversed Mods screen opens on the next tick.
        {"type": "key", "key": "escape", "hold": 0.15},
        {"type": "wait", "seconds": 2.0},
    ]
    _click(plan, ROW_GOD)
    _click(plan, ROW_AMMO)
    _click(plan, ROW_SLOW)
    _type_and_submit(plan, ROW_TELEPORT_X, TELEPORT_X_TEXT, toggle_key)
    _type_and_submit(plan, ROW_TELEPORT_Y, TELEPORT_Y_TEXT, toggle_key)
    _type_and_submit(plan, ROW_TELEPORT_Z, TELEPORT_Z_TEXT, toggle_key)
    _click(plan, ROW_TELEPORT)
    _click(plan, ROW_WEAPON)
    _click(plan, ROW_RESET)
    plan += [
        {"type": "key", "key": "escape", "hold": 0.15},
        {"type": "wait", "seconds": 1.5},
        {"type": "key", "key": "backquote", "hold": 0.15},
        {"type": "wait", "seconds": 2.0},
        {"type": "move", "x": ROW_CLICK_X, "y": ROW_CONSOLE_INPUT_Y},
        {"type": "mouse", "button": "lmb", "clicks": 1},
        {"type": "wait", "seconds": 0.25},
        {"type": "text", "value": CONSOLE_COMMAND},
        {"type": "wait", "seconds": 0.1},
        {"type": "key", "key": toggle_key, "hold": 0.15},
        {"type": "wait", "seconds": 0.5},
        {"type": "key", "key": "escape", "hold": 0.15},
        {"type": "wait", "seconds": 0.3},
    ]
    return plan


def analyze_smoke(log_text: str, menu_key_code: str, console_key_code: str) -> dict:
    """Check every expected effect, key delivery and marker sample in the log."""
    checks = {name: re.search(pattern, log_text) is not None
              for name, pattern in EXPECTED_EFFECTS.items()}
    menu_key_sent = re.search(
        rf"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+key\+{re.escape(menu_key_code)}\s*$",
        log_text) is not None
    console_key_sent = re.search(
        rf"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+key\+{re.escape(console_key_code)}\s*$",
        log_text) is not None
    samples = {
        "menu": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-menu:.*$", log_text)][:10],
        "cheat": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-cheat:.*$", log_text)][:12],
        "console": [m.group(0).strip() for m in re.finditer(r"(?m)^.*toolkit-console:.*$", log_text)][:10],
    }
    return {
        "checks": checks,
        "menu_key_sent": menu_key_sent,
        "console_key_sent": console_key_sent,
        "samples": samples,
        "all_effects": all(checks.values()),
    }


def build_command(args: argparse.Namespace, ini: Path, plan_path: Path,
                  out_dir: Path, report_json: Path, env: list[str]) -> list[str]:
    command = [
        sys.executable, str(HARNESS),
        "--game-dir", str(args.game_dir),
        "--binary", str(args.binary),
        "--ini", str(ini),
        "--levels", str(args.level),
        "--modes", "hybrid",
        "--seconds", str(args.seconds),
        "--input-method", "sdl",
        "--plan", str(plan_path),
        "--out-dir", str(out_dir),
        "--json", str(report_json),
    ]
    if args.lldb:
        command += ["--lldb", args.lldb]
    for pair in env:
        command += ["--env", pair]
    return command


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
    parser.add_argument("--level", type=int, default=4,
                        help="level number to load (default: 4)")
    parser.add_argument("--seconds", type=int, default=60,
                        help="gameplay run time after startup (default: 60)")
    parser.add_argument("--settle", type=float, default=20.0,
                        help="seconds after launch before the menu key (default: 20)")
    parser.add_argument("--menu-key", default="F8",
                        help="menu key name, e.g. F8 (default: F8)")
    parser.add_argument("--toggle-key", default="return",
                        help="key that activates the focused row (default: return)")
    parser.add_argument("--headless", action="store_true",
                        help="run the game with IGI_HEADLESS=1 (no window)")
    parser.add_argument("--allow-host-input", action="store_true",
                        help="do not set IGI_NO_HOST_INPUT=1 (default ignores host input)")
    parser.add_argument("--out-dir", type=Path, default=None,
                        help="directory for the ini copy, plan, logs and report")
    parser.add_argument("--json", type=Path, default=None,
                        help="report path (default: <out-dir>/mods-menu-smoke.json)")
    parser.add_argument("--lldb", default=None, help="explicit lldb binary path")
    parser.add_argument("--dry-run", action="store_true",
                        help="print the plan and harness command without running")
    args = parser.parse_args(argv)
    args.binary = args.binary.expanduser()
    if not args.binary.is_absolute():
        args.binary = (REPO / args.binary).resolve()
    args.game_dir = args.game_dir.expanduser()
    args.ini = (args.ini.expanduser() if args.ini else args.game_dir / "igi.ini")
    args.out_dir = (args.out_dir.expanduser() if args.out_dir
                    else REPO / "scratch" / "reports" / "mods-menu-smoke")
    args.json = args.json.expanduser() if args.json else args.out_dir / "mods-menu-smoke.json"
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
    smoke_ini = args.out_dir / "smoke.igi.ini"
    plan_path = args.out_dir / "smoke-plan.json"
    plan = build_walk_plan(args.settle, menu_key_token, args.toggle_key.lower())
    prepare_smoke_ini(args.ini, smoke_ini, args.menu_key)

    input_script = live.plan_to_input(plan)
    for key_token in (menu_key_token, "backquote", args.toggle_key.lower()):
        if f"key+{live.DIK[key_token]}" not in input_script:
            print(f"error: {key_token} missing from the generated input plan",
                  file=sys.stderr)
            return 2
    plan_path.write_text(json.dumps(plan, indent=2) + "\n")

    env = []
    if not args.allow_host_input:
        env.append("IGI_NO_HOST_INPUT=1")
    if args.headless:
        env.append("IGI_HEADLESS=1")
    command = build_command(args, smoke_ini, plan_path, args.out_dir, args.json, env)
    if args.dry_run:
        print(f"binary={args.binary}\ngame_dir={args.game_dir}\nini={smoke_ini}")
        print(f"input={input_script}")
        print("command=" + " ".join(command))
        return 0

    print(f"mods-menu walk: level {args.level}, {args.seconds}s, menu key {args.menu_key}"
          f"{' (headless)' if args.headless else ''}", flush=True)
    launch = subprocess.run(command)
    log_path = None
    if args.json.is_file():
        try:
            records = json.loads(args.json.read_text())
            if records and records[0].get("log"):
                log_path = Path(records[0]["log"])
        except (OSError, json.JSONDecodeError, IndexError):
            log_path = None
    if not log_path or not log_path.is_file():
        print(f"error: harness reported no log (harness exit {launch.returncode})",
              file=sys.stderr)
        return 2

    log_text = log_path.read_text(errors="replace")
    analysis = analyze_smoke(log_text, live.DIK[menu_key_token], live.DIK["backquote"])
    info = live.analyze_log(log_text, expected_mode="hybrid")
    crashed = bool(info.get("stop_reason") or info.get("runtime_errors"))
    passed = (analysis["all_effects"] and analysis["menu_key_sent"]
              and analysis["console_key_sent"] and not crashed)

    result = {
        "status": "pass" if passed else "fail",
        "binary": str(args.binary),
        "game_dir": str(args.game_dir),
        "level": args.level,
        "seconds": args.seconds,
        "menu_key": args.menu_key,
        "menu_key_dik": live.DIK[menu_key_token],
        "headless": args.headless,
        "input": input_script,
        "log": str(log_path),
        "checks": analysis["checks"],
        "menu_key_sent": analysis["menu_key_sent"],
        "console_key_sent": analysis["console_key_sent"],
        "samples": analysis["samples"],
        "crashed": crashed,
        "stop_reason": info.get("stop_reason"),
        "runtime_errors": info.get("runtime_errors"),
        "harness_rc": launch.returncode,
    }
    args.json.write_text(json.dumps(result, indent=2) + "\n")

    print(f"log: {log_path}")
    print(f"  menu key delivered: {'yes' if analysis['menu_key_sent'] else 'no'}")
    print(f"  console key delivered: {'yes' if analysis['console_key_sent'] else 'no'}")
    for name, ok in analysis["checks"].items():
        print(f"  {'PASS' if ok else 'FAIL'}  {name}")
    if crashed:
        print(f"  crash: {info.get('stop_reason') or info.get('runtime_errors')}")
    for category in ("cheat", "menu", "console"):
        lines = analysis["samples"][category]
        if lines:
            print(f"  {category} lines:")
            for line in lines:
                print(f"    {line}")
    print(f"mods-menu walk: {'PASS' if passed else 'FAIL'} ({args.json})")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
