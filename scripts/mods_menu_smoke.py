#!/usr/bin/env python3
"""Live smoke test for the Reversed Mods menu (hybrid mode, macOS).

Drives a built ``igi1`` for about a minute through the existing live harness
(``scripts/igi_live_run_testing.py``), presses the Reversed Mods menu key
(F8 by default, the menu lane's default ``[toolkit] menu_key``), activates the
first row (God Mode), and requires two runtime markers in the log:

* the menu opened: ``toolkit-menu: requested screen 2000``;
* the row toggle took effect: ``toolkit-cheat: god mode on`` (override with
  ``--toggle-pattern`` when a different row is exercised).

Host keyboard/mouse events are ignored (``IGI_NO_HOST_INPUT=1``) so the only
menu key in the run is the scripted one, and ``--headless`` runs the game with
``IGI_HEADLESS=1`` for a display-free session.

    # against the live build (level 4, 60 s)
    python3 scripts/mods_menu_smoke.py --binary build/igi1 --game-dir ~/Downloads/IGI

    # headless session with a different menu key / row marker
    python3 scripts/mods_menu_smoke.py --headless --menu-key F9 \
        --toggle-pattern "toolkit-cheat: unlimited ammo on"

    # show the generated plan and command without launching the game
    python3 scripts/mods_menu_smoke.py --dry-run
"""
from __future__ import annotations

import argparse
import configparser
import importlib.util
import json
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
HARNESS = REPO / "scripts" / "igi_live_run_testing.py"
DEFAULT_MENU_PATTERN = r"toolkit-menu: requested screen 2000"
DEFAULT_TOGGLE_PATTERN = r"toolkit-cheat: god mode on"


def _load_harness():
    spec = importlib.util.spec_from_file_location("igi_live_run_testing", HARNESS)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def prepare_smoke_ini(source: Path, destination: Path, menu_key: str) -> None:
    """Copy the game ini and pin the toolkit/menu options for the smoke run."""
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read_string(source.read_text())
    if not parser.has_section("execution"):
        parser.add_section("execution")
    parser.set("execution", "mode", "hybrid")
    if not parser.has_section("toolkit"):
        parser.add_section("toolkit")
    parser.set("toolkit", "enabled", "true")
    parser.set("toolkit", "menu_key", menu_key)
    with destination.open("w") as handle:
        parser.write(handle)


def build_plan(settle: float, menu_key: str, toggle_key: str) -> list[dict]:
    """The scripted input: open the menu, activate the first row, navigate once."""
    return [
        {"type": "wait", "seconds": settle},
        {"type": "key", "key": menu_key, "hold": 0.15},
        {"type": "wait", "seconds": 1.0},
        {"type": "key", "key": toggle_key, "hold": 0.15},
        {"type": "wait", "seconds": 0.5},
        {"type": "key", "key": "down", "hold": 0.15},
        {"type": "wait", "seconds": 0.2},
        {"type": "key", "key": toggle_key, "hold": 0.15},
    ]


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


def analyze_smoke(log_text: str, menu_pattern: str, toggle_pattern: str,
                  menu_key_code: str) -> dict:
    """Decide whether the live log shows the menu opening and a row toggle."""
    import re

    menu_open = re.search(menu_pattern, log_text) is not None
    row_toggled = re.search(toggle_pattern, log_text) is not None
    menu_key_sent = re.search(
        rf"(?m)^\[[^\]]+\]\s+\[input\]\s+t=\d+\s+key\+{re.escape(menu_key_code)}\s*$",
        log_text) is not None
    menu_lines = re.findall(r"(?m)^.*toolkit-menu:.*$", log_text)
    cheat_lines = re.findall(r"(?m)^.*toolkit-cheat:.*$", log_text)
    return {
        "menu_opened": menu_open,
        "row_toggled": row_toggled,
        "menu_key_sent": menu_key_sent,
        "menu_lines": [line.strip() for line in menu_lines[:8]],
        "cheat_lines": [line.strip() for line in cheat_lines[:8]],
    }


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
    parser.add_argument("--menu-pattern", default=DEFAULT_MENU_PATTERN,
                        help="regex required in the log for the menu opening")
    parser.add_argument("--toggle-pattern", default=DEFAULT_TOGGLE_PATTERN,
                        help="regex required in the log for the row toggle")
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
    plan = build_plan(args.settle, menu_key_token, args.toggle_key.lower())
    prepare_smoke_ini(args.ini, smoke_ini, args.menu_key)

    input_script = live.plan_to_input(plan)
    if f"key+{live.DIK[menu_key_token]}" not in input_script:
        print("error: menu key missing from the generated input plan", file=sys.stderr)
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

    print(f"mods-menu smoke: level {args.level}, {args.seconds}s, menu key {args.menu_key}"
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
    markers = analyze_smoke(log_text, args.menu_pattern, args.toggle_pattern,
                            live.DIK[menu_key_token])
    info = live.analyze_log(log_text, expected_mode="hybrid")
    crashed = bool(info.get("stop_reason") or info.get("runtime_errors"))
    passed = (markers["menu_opened"] and markers["row_toggled"] and markers["menu_key_sent"]
              and not crashed)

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
        "markers": markers,
        "crashed": crashed,
        "stop_reason": info.get("stop_reason"),
        "runtime_errors": info.get("runtime_errors"),
        "harness_rc": launch.returncode,
    }
    args.json.write_text(json.dumps(result, indent=2) + "\n")

    print(f"log: {log_path}")
    print(f"  menu key delivered: {'yes' if markers['menu_key_sent'] else 'no'}")
    print(f"  menu opened: {'yes' if markers['menu_opened'] else 'no'}")
    print(f"  row toggle: {'yes' if markers['row_toggled'] else 'no'}"
          f" (pattern: {args.toggle_pattern})")
    if crashed:
        print(f"  crash: {info.get('stop_reason') or info.get('runtime_errors')}")
    if markers["cheat_lines"]:
        print("  toolkit-cheat lines:")
        for line in markers["cheat_lines"]:
            print(f"    {line}")
    print(f"mods-menu smoke: {'PASS' if passed else 'FAIL'} ({args.json})")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
