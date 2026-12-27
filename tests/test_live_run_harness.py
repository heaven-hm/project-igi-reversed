"""Regression tests for scripts/igi_live_run_testing.py planning and diagnostics."""
from __future__ import annotations

import importlib.util
from pathlib import Path
import pytest

ROOT = Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "scripts" / "igi_live_run_testing.py"


def _load_harness_module():
    spec = importlib.util.spec_from_file_location("igi_live_run_testing", SCRIPT)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_config_input_plan_emits_all_actions_including_rmb() -> None:
    mod = _load_harness_module()
    cp = mod.load_config(ROOT / "scripts" / "config.ini")
    assert cp is not None
    plan = mod.plan_from_config(cp)
    script = mod.plan_to_input(plan)
    events = script.split(",")

    order = mod.split_list(cp.get("input", "order"))
    mouse = set(cp.options("mouse")) if cp.has_section("mouse") else set()
    moves = cp["moves"] if cp.has_section("moves") else {}
    move_taps = [
        tap
        for token in order
        if cp.has_option("moves", token)
        for tap in mod.parse_chord(cp.get("moves", token))["taps"]
    ]
    assert order.count("rmb") > 0 and order.count("lmb") > 0
    assert sum(e.endswith(":rmb") for e in events) == order.count("rmb") + move_taps.count("rmb")
    assert sum(e.endswith(":lmb") for e in events) == order.count("lmb") + move_taps.count("lmb")
    # The plan itself must span at least 60 s of actions inside the 90 s soak.
    last_ms = max(int(e.split(":", 1)[0]) for e in events)
    settle_ms = int(float(cp.get("input", "settle")) * 1000)
    assert last_ms - settle_ms >= 60_000
    assert last_ms <= 90_000
    # The cheat combo holds both modifiers and taps the cheat scancodes.
    assert "key+1D" in [e.split(":", 1)[1] for e in events]
    assert "key+2A" in [e.split(":", 1)[1] for e in events]
    assert "key+43" in [e.split(":", 1)[1] for e in events]

    # Every key in the configured order yields its down and release event.
    for token in order:
        if token in mouse or token in ("wait", "combo") or cp.has_option("moves", token):
            continue
        code = mod.DIK[token]
        assert any(e.endswith(f":key+{code}") for e in events), token
        assert any(e.endswith(f":key-{code}") for e in events), token


def test_default_plan_is_a_soak_with_cheat_keys_movement_and_firing() -> None:
    mod = _load_harness_module()
    script = mod.plan_to_input(mod.DEFAULT_PLAN)
    events = [e.split(":", 1) for e in script.split(",")]
    last_ms = max(int(at) for at, _ in events)
    assert last_ms - 6_000 >= 60_000
    assert last_ms <= 90_000
    actions = [action for _, action in events]
    assert "key+43" in actions and "key-43" in actions  # Game_CheatKeyPressed(0x43)
    for name in mod.CHEAT_KEYS:
        code = mod.DIK[name]
        assert f"key+{code}" in actions and f"key-{code}" in actions
    # The cheat taps happen while LCTRL and LSHIFT are held.
    lctrl_down = next(int(at) for at, action in events if action == "key+1D")
    lctrl_up = next(int(at) for at, action in events if action == "key-1D")
    shift_down = next(int(at) for at, action in events if action == "key+2A")
    shift_up = next(int(at) for at, action in events if action == "key-2A")
    for at, action in events:
        if action.startswith("key+") and action[4:] in {mod.DIK[k] for k in mod.CHEAT_KEYS}:
            assert lctrl_down < int(at) < lctrl_up, action
            assert shift_down < int(at) < shift_up, action
    for key in ("w", "a", "s", "d", "c", "r", "1", "2"):
        assert f"key+{mod.DIK[key]}" in actions, key
    assert sum(action == "lmb" for action in actions) >= 12
    assert sum(action == "rmb" for action in actions) >= 4


def test_plan_has_diagonal_holds_strafe_fire_and_aim_bursts() -> None:
    mod = _load_harness_module()
    script = mod.plan_to_input(mod.DEFAULT_PLAN)
    events = [e.split(":", 1) for e in script.split(",")]
    downs = {}
    ups = {}
    for at, action in events:
        if action.startswith("key+"):
            downs.setdefault(action[4:], []).append(int(at))
        elif action.startswith("key-"):
            ups.setdefault(action[4:], []).append(int(at))
    # Diagonal pairs share a down timestamp and a release timestamp.
    diagonal_pairs = [("w", "d"), ("w", "a"), ("s", "d"), ("s", "a")]
    for first, second in diagonal_pairs:
        first_code, second_code = mod.DIK[first], mod.DIK[second]
        shared_down = set(downs.get(first_code, [])) & set(downs.get(second_code, []))
        shared_up = set(ups.get(first_code, [])) & set(ups.get(second_code, []))
        assert shared_down and shared_up, (first, second)
        assert any(down < up for down in shared_down for up in shared_up), (first, second)
    # Strafe-while-firing: an LMB tap lands between a strafe key's down and up.
    assert any(
        down < int(at) < up
        for key in ("a", "d")
        for down in downs.get(mod.DIK[key], [])
        for up in ups.get(mod.DIK[key], [])
        for at, action in events
        if action == "lmb" and down < int(at) < up), "no strafe-while-firing burst"
    # Aim burst: two RMB clicks land inside one held movement chord.
    rmb_times = sorted(int(at) for at, action in events if action == "rmb")
    assert len(rmb_times) >= 4
    assert any(
        down < rmb_times[index] < rmb_times[index + 1] < up
        for key in ("w", "a", "s", "d")
        for down in downs.get(mod.DIK[key], [])
        for up in ups.get(mod.DIK[key], [])
        for index in range(len(rmb_times) - 1)), "no aim window with two RMB pulses"


def test_analyze_log_detects_crash_fatal_dispatch_and_scratch_faults() -> None:
    mod = _load_harness_module()
    text = _base_log(body=(
        "\nCRASH sig=11 eax=00000000 ecx=00000000\n"
        "[ 12.000] FATAL: guest stack frame of 16 bytes underflows at esp 00000000\n"
        "[ 12.100] FATAL: dispatch to unknown address 0047F120 (return address 00490000)\n"
        "guest scratch area exhausted\n"
    ))
    status, detail, info = mod.classify_run(text, timed_out=False, expected_mode="hybrid")
    assert status == "fatal"
    kinds = {error["kind"] for error in info["runtime_errors"]}
    assert {"crash", "fatal", "dispatch", "scratch"} <= kinds


def test_ensure_trace_logging_forces_hybrid_trace_keys(tmp_path) -> None:
    mod = _load_harness_module()
    ini = tmp_path / "igi.ini"
    ini.write_text(
        "[execution]\nmode = hybrid\n\n[logging]\n"
        "enabled = false\nlevel = info\nnative_methods = false\n"
        "native_calls = false\nguest_calls = false\n\n[other]\nx = 1\n")
    mod.ensure_trace_logging(ini)
    text = ini.read_text()
    assert "enabled = true" in text and "level = trace" in text
    assert "native_methods = true" in text and "native_calls = true" in text
    assert "guest_calls = false" in text and "[other]" in text
    assert text.count("[logging]") == 1

    missing_section = tmp_path / "no-logging.ini"
    missing_section.write_text("[execution]\nmode = hybrid\n")
    mod.ensure_trace_logging(missing_section)
    added = missing_section.read_text()
    assert "[logging]" in added and "level = trace" in added


def _base_log(mode: str = "hybrid", body: str = "") -> str:
    return (f"[  0.000] config: x | execution.mode={mode} | logging=on level=info\n"
            + body)


def test_classify_run_detects_crash_and_fatal_and_input_errors() -> None:
    mod = _load_harness_module()

    crash = _base_log(body=(
        "stop reason = EXC_BAD_ACCESS (code=2, address=0x700000000c)\n"
        "  frame #0: 0x00000000 f_004DBFA0 + 456\n"))
    status, detail, info = mod.classify_run(crash, timed_out=False, expected_mode="hybrid")
    assert (status, detail) == ("crash", "EXC_BAD_ACCESS (code=2, address=0x700000000c)")
    assert info["crash"]["exception"] == "EXC_BAD_ACCESS"
    assert info["crash"]["fault_address"] == "0x700000000c"

    fatal = _base_log(body="[ 10.000] FATAL: boom\n")
    status, detail, info = mod.classify_run(fatal, timed_out=False, expected_mode="hybrid")
    assert status == "fatal" and detail.startswith("fatal: ") and "boom" in detail
    assert info["runtime_errors"][0]["kind"] == "fatal"

    input_error = _base_log(body="[ 10.000] [input-error] unknown action 'bogus' at t=900\n")
    status, detail, info = mod.classify_run(input_error, timed_out=False, expected_mode="hybrid")
    assert status == "error" and "unknown action 'bogus'" in detail
    assert info["runtime_errors"][0]["kind"] == "input"


def test_classify_run_detects_lldb_errors_and_exit_status() -> None:
    mod = _load_harness_module()

    status, detail, info = mod.classify_run(
        _base_log(body="(lldb) error: process launch failed: not permitted\n"),
        timed_out=False, expected_mode="hybrid")
    assert status == "error" and detail.startswith("lldb error: process launch failed")
    assert info["lldb_errors"][0] == "process launch failed: not permitted"

    status, detail, info = mod.classify_run(
        _base_log(body="Process 123 exited with status = 2\n"),
        timed_out=False, expected_mode="hybrid")
    assert status == "fatal" and "exited with status 2" in detail
    assert info["exit_status"] == 2

    status, detail, info = mod.classify_run(
        _base_log(body="Process 123 exited with status = 0\n"),
        timed_out=False, expected_mode="hybrid")
    assert status == "ok" and detail == "process exited cleanly"
    assert info["exit_status"] == 0


def test_classify_run_detects_mode_mismatch() -> None:
    mod = _load_harness_module()
    text = _base_log(mode="original", body="")
    status, detail, info = mod.classify_run(text, timed_out=False, expected_mode="hybrid")
    assert status == "error"
    assert "mode mismatch" in detail
    assert info["config_mode"] == "original" and info["mode_mismatch"] is True


def test_classify_run_counts_delivered_inputs_and_gameplay() -> None:
    mod = _load_harness_module()
    body = (
        "[ 10.000] [input] t=100 rmb\n"
        "[ 10.100] [input-release] t=200 rmb\n"
        "[ 10.200] [input] t=300 key+11\n"
        "[ 10.400] [input-release] t=400 key+11\n"
        "[ 10.500] player: created entity=00400000\n"
    )
    status, detail, info = mod.classify_run(
        _base_log(body=body), timed_out=True, expected_mode="hybrid",
        require_gameplay=True, expected_inputs=2)
    assert status == "ran", detail
    assert info["markers"]["input_events"] == 2
    assert info["markers"]["input_releases"] == 2
    assert info["markers"]["player_created"] == 1
    assert info["missing_input_events"] == 0

    # Only one input action delivered => incomplete, even though process is alive.
    status, detail, info = mod.classify_run(
        _base_log(body="[ 10.000] [input] t=100 rmb\n"
                       "[ 10.100] [input-release] t=200 rmb\n"),
        timed_out=True, expected_mode="hybrid", expected_inputs=3)
    assert status == "incomplete"
    assert "1/3" in detail
    assert info["missing_input_events"] == 2

    # No gameplay marker => incomplete when require_gameplay is requested.
    status, detail, info = mod.classify_run(
        _base_log(body=body[:body.index("[ 10.500]")]),
        timed_out=True, expected_mode="hybrid",
        require_gameplay=True, expected_inputs=2)
    assert status == "incomplete"
    assert "no gameplay progress marker" in detail


def test_log_has_game_start_ignores_lldb_banner() -> None:
    mod = _load_harness_module()
    banner = (
        "(lldb) target create \"build/igi1\"\n"
        "(lldb) breakpoint set -n abort\n"
        "(lldb) run\n"
    )
    assert mod.log_has_game_start(banner) is False
    assert mod.log_has_game_start(
        banner + "[  0.000] config: path | execution.mode=hybrid\n") is True
    assert mod.log_has_game_start("2026-12-20 20:00:00.000 igi1[1:2] oops\n") is False
