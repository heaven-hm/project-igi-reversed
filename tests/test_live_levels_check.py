"""Self-test for scripts/live_levels_check.py: soak defaults, log scan, FAIL semantics."""
from __future__ import annotations

import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "scripts" / "live_levels_check.py"


def _load():
    spec = importlib.util.spec_from_file_location("live_levels_check", SCRIPT)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def _hybrid(**overrides) -> dict:
    base = {
        "mode": "hybrid",
        "status": "ran",
        "detail": "still running when the timeout expired",
        "log": None,
        "seconds": 90,
        "mode_verified": True,
        "config_mode": "hybrid",
        "gameplay_started": True,
        "level_loaded": True,
        "player_created": 1,
        "input_events": 100,
        "c11_traces": 1000,
        "runtime_errors": [],
        "lldb_errors": [],
        "log_faults": [],
        "stop_reason": None,
        "exit_status": None,
    }
    base.update(overrides)
    return base


def _control(**overrides) -> dict:
    base = _hybrid(mode="original", config_mode="original")
    base.update(overrides)
    return base


def test_default_soak_is_in_the_60_to_120_second_band() -> None:
    mod = _load()
    assert 60 <= mod.SOAK_SECONDS <= 120
    assert mod.SOAK_SECONDS == 90


def test_dry_run_prints_the_soak_seconds(capsys) -> None:
    mod = _load()
    assert mod.main(["--dry-run", "--levels", "1", "--seconds", str(mod.SOAK_SECONDS)]) == 0
    out = capsys.readouterr().out
    assert "seconds=90" in out
    assert "90s soak" in out


def test_scan_log_faults_finds_every_fatal_marker(tmp_path: Path) -> None:
    mod = _load()
    log = tmp_path / "level.log"
    log.write_text(
        "[  1.000] config: ok | execution.mode=hybrid\n"
        "\nCRASH sig=11 eax=00000000 ecx=00000000\n"
        "[  5.000] FATAL: guest stack frame underflows at esp 00000000\n"
        "[  6.000] FATAL: dispatch to unknown address 0047F120 (return address 00490000)\n"
        "guest scratch area exhausted\n")
    faults = mod.scan_log_faults(log)
    kinds = {fault["kind"] for fault in faults}
    assert {"crash", "fatal", "dispatch", "scratch"} <= kinds
    assert mod.scan_log_faults(tmp_path / "missing.log") == []
    clean = tmp_path / "clean.log"
    clean.write_text("[  1.000] player: created entity=00400000\n")
    assert mod.scan_log_faults(clean) == []


def test_clean_gameplay_passes_but_any_fault_or_non_gameplay_fails() -> None:
    mod = _load()
    clean = _hybrid()
    assert mod.reached_gameplay(clean)
    assert mod.classify(clean, None, 1)[0] == "PASS"

    crash = _hybrid(status="crash", log_faults=[
        {"kind": "crash", "line": 10, "message": "CRASH sig=11 eax=00000000"}])
    verdict, reason = mod.classify(crash, _control(), 1)
    assert verdict == "FAIL" and "crash" in reason
    assert mod.classify(crash, None, 1)[0] == "FAIL"

    fatal = _hybrid(log_faults=[
        {"kind": "fatal", "line": 11,
         "message": "FATAL: dispatch to unknown address 0047F120"}])
    assert mod.classify(fatal, _control(), 1)[0] == "FAIL"

    scratch = _hybrid(log_faults=[
        {"kind": "scratch", "line": 12, "message": "guest scratch area exhausted"}])
    assert not mod.reached_gameplay(scratch)
    assert mod.classify(scratch, _control(), 1)[0] == "FAIL"

    no_gameplay = _hybrid(gameplay_started=False)
    assert mod.classify(no_gameplay, None, 1)[0] == "FAIL"

    clean_exit_early = _hybrid(status="ok", gameplay_started=False, detail="process exited cleanly")
    assert mod.classify(clean_exit_early, None, 1)[0] == "FAIL"

    both_fail = mod.classify(_hybrid(status="crash"), _control(status="crash"), 14)
    assert both_fail[0] == "FAIL" and "terrain-free" in both_fail[1]


def test_table_reports_the_log_scan(capsys) -> None:
    mod = _load()
    rows = [
        {"level": 1, "terrain_hmp": True, "hybrid": _hybrid(), "control": None,
         "verdict": "PASS", "reason": "hybrid reached gameplay"},
        {"level": 2, "terrain_hmp": True,
         "hybrid": _hybrid(status="crash", log_faults=[
             {"kind": "fatal", "line": 4,
              "message": "FATAL: dispatch to unknown address 0047F120"}]),
         "control": None, "verdict": "FAIL", "reason": "hybrid fatal"},
    ]
    mod.print_table(rows)
    out = capsys.readouterr().out
    assert "Log scan" in out
    assert "clean" in out
    assert "fatal: FATAL: dispatch to unknown address" in out
