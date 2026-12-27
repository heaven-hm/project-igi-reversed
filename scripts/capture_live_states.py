#!/usr/bin/env python3
"""Capture live-play native entry states for the offline Unicorn differential.

Runs the built ``igi1`` in hybrid mode on a real level with the scripted input
plan from ``scripts/config.ini`` and ``IGI_LIVE_TRACE`` enabled, so every sampled
active C11 native call is written as an IGTD entry-state capture. The game is
launched headless (no lldb), which is the same runtime path the live harness
drives; the resulting capture directory is turned into the committed corpus by
``tools/live_state_trace.py build``.

    python3 scripts/capture_live_states.py --level 1 --seconds 35 \
        --out scratch/live-trace-level1
"""
from __future__ import annotations

import argparse
import os
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "scripts"))
import igi_live_run_testing as live_harness  # noqa: E402


def shifted_plan(seconds: int, settle: float) -> list[dict]:
    config = live_harness.load_config(REPO / "scripts" / "config.ini")
    if config is None:
        plan = list(live_harness.DEFAULT_PLAN)
    else:
        plan = live_harness.plan_from_config(config)
    if plan and plan[0].get("type") == "wait":
        plan = plan[1:]
    return [{"type": "wait", "seconds": settle}] + plan


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game-dir", type=Path,
                        default=Path.home() / ".capy" / "work" / "igi-game" / "IGI")
    parser.add_argument("--binary", type=Path, default=REPO / "build" / "igi1")
    parser.add_argument("--level", type=int, default=1)
    parser.add_argument("--seconds", type=int, default=35)
    parser.add_argument("--settle", type=float, default=5.0)
    parser.add_argument("--after-ms", type=int, default=9000)
    parser.add_argument("--max-total", type=int, default=100)
    parser.add_argument("--per-fn", type=int, default=2)
    parser.add_argument("--stride", type=int, default=2000)
    parser.add_argument("--only", default="", help="comma-separated native names to sample (default: all)")
    parser.add_argument("--out", type=Path, default=REPO / "scratch" / "live-trace")
    args = parser.parse_args()

    game_dir = args.game_dir.resolve()
    exe_path = game_dir / "IGI.EXE"
    if not exe_path.is_file():
        parser.error(f"retail executable not found: {exe_path}")
    if not args.binary.is_file():
        parser.error(f"built igi1 not found: {args.binary}")

    out_dir = args.out.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    for stale in out_dir.glob("capture_*.bin"):
        stale.unlink()
    capture_prefix = out_dir / "capture"
    input_script = live_harness.plan_to_input(shifted_plan(args.seconds, args.settle))

    config_dir = Path(tempfile.mkdtemp(prefix="igi-live-trace-"))
    config_path = config_dir / "igi.ini"
    config_path.write_text(
        "[execution]\n"
        "mode = hybrid\n"
        "[logging]\n"
        "enabled = false\n"
    )

    env = dict(os.environ)
    for key in list(env):
        if key in ("IGI_DIFFTEST", "IGI_NATIVE_CHECK", "IGI_NATIVE_DUMP", "IGI_TERRAIN_DUMP",
                   "IGI_NATIVE_DUMP_MIN_US") or key.startswith("IGI_LOG_"):
            env.pop(key, None)
    env.update({
        "IGI_PATH": str(game_dir),
        "IGI_DIR": str(game_dir),
        "IGI_EXE": str(exe_path),
        "IGI_CONFIG": str(config_path),
        "IGI_HEADLESS": "1",
        "IGI_INPUT": input_script,
        "IGI_LIVE_TRACE": (f"{capture_prefix}:{args.max_total}:{args.per_fn}:"
                           f"{args.stride}:{args.after_ms}"),
    })
    if args.only:
        env["IGI_LIVE_TRACE_ONLY"] = args.only

    log_path = out_dir / "capture-run.log"
    started = time.monotonic()
    with log_path.open("w") as log_handle:
        process = subprocess.Popen(
            [str(args.binary), str(game_dir), f"Level{args.level}"],
            cwd=str(out_dir), env=env, stdout=log_handle, stderr=subprocess.STDOUT,
            start_new_session=True,
        )
        try:
            process.wait(timeout=args.seconds)
        except subprocess.TimeoutExpired:
            try:
                os.killpg(os.getpgid(process.pid), signal.SIGTERM)
            except ProcessLookupError:
                pass
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                try:
                    os.killpg(os.getpgid(process.pid), signal.SIGKILL)
                except ProcessLookupError:
                    pass
                process.wait(timeout=5)
    shutil.rmtree(config_dir, ignore_errors=True)

    captures = sorted(out_dir.glob("capture_*.bin"))
    print(f"captured {len(captures)} entry states into {out_dir} in "
          f"{time.monotonic() - started:.1f}s")
    if not captures:
        tail = log_path.read_text(errors="replace")[-2000:]
        print("no captures were written; log tail:\n" + tail, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
