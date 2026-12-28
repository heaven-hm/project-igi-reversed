#!/usr/bin/env python3
"""Live smoke test for the warning/error message box (hybrid mode, macOS).

Starts the built ``igi1`` with the Reversed Mods toolkit enabled and the
runtime's own message-box test trigger set (``IGI_MESSAGE_TEST=warn|error``),
which calls the game's real ``Warning_Show`` / ``Error_Show`` entry points from
the frame boundary.  The recovered ``App_MessageBox`` then reaches the toolkit
message box hook.

* warning run: the warning box is raised and the game keeps running after it
  returns (the process is stopped by the script's timeout, not by the game);
* error run: the error box is raised, the retail exit handler runs after it
  and the process exits 1 on its own.

In ``--headless`` runs the platform dialog is skipped and the message is
logged, so the automated check does not wait for a person to click OK.  Run
without ``--headless`` to see the modal host dialog on screen.

    # warning + error, headless
    python3 scripts/message_box_smoke.py --binary build/igi1 --game-dir ~/Downloads/IGI --headless

    # show the commands without launching the game
    python3 scripts/message_box_smoke.py --dry-run
"""
from __future__ import annotations

import argparse
import configparser
import json
import os
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

WARNING_TEXT = "test warning for the message box"
ERROR_TEXT = "test error for the message box"

EXPECTED = {
    "warning": (
        r"toolkit-message: warning box",
        r"Warning:",
        re.escape(WARNING_TEXT),
        r"toolkit-message: Warning_Show returned",
    ),
    "error": (
        r"toolkit-message: error box",
        r"Fatal error:",
        re.escape(ERROR_TEXT),
    ),
}


def prepare_smoke_ini(source: Path, destination: Path) -> None:
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read_string(source.read_text())
    if not parser.has_section("execution"):
        parser.add_section("execution")
    parser.set("execution", "mode", "hybrid")
    if not parser.has_section("toolkit"):
        parser.add_section("toolkit")
    parser.set("toolkit", "enabled", "true")
    parser.set("toolkit", "console", "true")
    parser.set("toolkit", "console_file", "")
    parser.set("toolkit", "overlay", "false")
    with destination.open("w") as handle:
        parser.write(handle)


def analyze(kind: str, log_text: str) -> dict:
    checks = {pattern: re.search(pattern, log_text) is not None
              for pattern in EXPECTED[kind]}
    samples = [line.rstrip() for line in log_text.splitlines()
               if "toolkit-message:" in line][:20]
    return {
        "checks": checks,
        "all_effects": all(checks.values()),
        "samples": samples,
        "warning_text_seen": WARNING_TEXT in log_text,
        "error_text_seen": ERROR_TEXT in log_text,
    }


def build_env(args: argparse.Namespace, ini: Path, kind: str) -> dict[str, str]:
    env = os.environ.copy()
    env["IGI_CONFIG"] = str(ini)
    env["IGI_NO_HOST_INPUT"] = "1"
    env["IGI_MESSAGE_TEST"] = kind
    env["IGI_MESSAGE_TEST_DELAY_MS"] = str(args.delay_ms)
    if args.headless:
        env["IGI_HEADLESS"] = "1"
    return env


def build_command(args: argparse.Namespace, kind: str, ini: Path) -> tuple[list[str], dict[str, str]]:
    command = [str(args.binary), str(args.game_dir), f"Level{args.level}"]
    return command, build_env(args, ini, kind)


def run_kind(args: argparse.Namespace, kind: str) -> dict:
    out_dir = args.out_dir / kind
    out_dir.mkdir(parents=True, exist_ok=True)
    ini = out_dir / "smoke.igi.ini"
    prepare_smoke_ini(args.ini, ini)
    log_path = out_dir / f"message-box-{kind}.log"
    command, env = build_command(args, kind, ini)
    if args.dry_run:
        print(f"[{kind}] command={' '.join(command)} IGI_MESSAGE_TEST={kind} "
              f"IGI_MESSAGE_TEST_DELAY_MS={args.delay_ms}")
        return {"kind": kind, "dry_run": True, "log": str(log_path)}
    timed_out = False
    with log_path.open("w") as handle:
        proc = subprocess.Popen(command, stdout=handle, stderr=subprocess.STDOUT, env=env,
                                cwd=str(args.game_dir))
        try:
            returncode = proc.wait(timeout=args.seconds)
        except subprocess.TimeoutExpired:
            timed_out = True
            proc.terminate()
            try:
                returncode = proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                returncode = proc.wait(timeout=5)
    log_text = log_path.read_text(errors="replace")
    analysis = analyze(kind, log_text)
    if kind == "warning":
        behaviour_ok = timed_out
    else:
        behaviour_ok = not timed_out and returncode == 1
    return {
        "kind": kind,
        "status": "pass" if analysis["all_effects"] and behaviour_ok else "fail",
        "checks": analysis["checks"],
        "samples": analysis["samples"],
        "log": str(log_path),
        "timed_out": timed_out,
        "returncode": returncode,
        "behaviour_ok": behaviour_ok,
    }


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", type=Path, default=REPO / "build" / "igi1")
    parser.add_argument("--game-dir", type=Path, default=Path.home() / "Downloads" / "IGI")
    parser.add_argument("--ini", type=Path, default=None)
    parser.add_argument("--level", type=int, default=4)
    parser.add_argument("--seconds", type=int, default=12)
    parser.add_argument("--delay-ms", type=int, default=5000)
    parser.add_argument("--headless", action="store_true")
    parser.add_argument("--out-dir", type=Path, default=None)
    parser.add_argument("--json", type=Path, default=None)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args(argv)
    args.binary = args.binary.expanduser()
    if not args.binary.is_absolute():
        args.binary = (REPO / args.binary).resolve()
    args.game_dir = args.game_dir.expanduser()
    args.ini = args.ini.expanduser() if args.ini else args.game_dir / "igi.ini"
    args.out_dir = (args.out_dir.expanduser() if args.out_dir
                    else REPO / "scratch" / "reports" / "message-box-smoke")
    args.json = args.json.expanduser() if args.json else args.out_dir / "message-box-smoke.json"
    return args


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if not args.binary.is_file():
        print(f"error: built binary not found: {args.binary}", file=sys.stderr)
        return 2
    if not args.ini.is_file():
        print(f"error: game ini not found: {args.ini}", file=sys.stderr)
        return 2
    if not args.game_dir.is_dir():
        print(f"error: game directory not found: {args.game_dir}", file=sys.stderr)
        return 2
    results = [run_kind(args, kind) for kind in ("warning", "error")]
    passed = all(item.get("dry_run") or item.get("status") == "pass" for item in results)
    args.out_dir.mkdir(parents=True, exist_ok=True)
    args.json.write_text(json.dumps({"status": "pass" if passed else "fail", "results": results},
                                    indent=2) + "\n")
    if args.dry_run:
        return 0
    for item in results:
        print(f"[{item['kind']}] {item['status']} (exit {item.get('returncode')}, "
              f"timed_out={item.get('timed_out')})")
        for name, ok in (item.get("checks") or {}).items():
            print(f"  {'PASS' if ok else 'FAIL'}  {name}")
        for line in item.get("samples", [])[:8]:
            print(f"    {line}")
        print(f"  log: {item.get('log')}")
    print(f"message box smoke: {'PASS' if passed else 'FAIL'} ({args.json})")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
