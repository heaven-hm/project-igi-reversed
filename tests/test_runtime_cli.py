"""Game Runtime command-line surface (`igi1vm`) regression tests.

These cover the lifecycle manager (start / ps / pause / resume / stop) and the
ini introspection (`runtime list`, `--list-viewer`, `inspect`, `help`,
`version`).  The lifecycle cases point the launcher at a stub runner through
`IGI1VM_RUNNER`, so they need no window and no game boot; they do need the
built binary, which is why the whole module is in the exe-gated suite.
"""
from __future__ import annotations

import os
import struct
import subprocess
import sys
import time
from pathlib import Path

import pytest

from tests.emu import find_igi1_binary

pytestmark = pytest.mark.retail

INI = """\
; hermetic runtime sections
[runtime]
active = human

[human]
kind = model
asset = human
capture = out.png
width = 1280
height = 960
frames = 0
seconds = 0

[weapon]
kind = model
asset = ak47
"""

STUB_RUNNER = """\
#!{python}
import sys
import time
print("viewer: stub " + " ".join(sys.argv[1:]), flush=True)
time.sleep({sleep})
print("viewer: done", flush=True)
"""


def _binary() -> Path:
    return find_igi1_binary()


def _environment(tmp_path: Path, extra: dict[str, str] | None = None) -> dict[str, str]:
    env = dict(os.environ)
    env["IGI1VM_STATE_DIR"] = str(tmp_path / "state")
    for key in ("IGI1VM_INI", "IGI1VM_RUNNER", "IGI_PATH", "IGI_DIR", "IGI_GAME_PATH"):
        env.pop(key, None)
    if extra:
        env.update(extra)
    return env


def _run(tmp_path: Path, args: list[str], extra_env: dict[str, str] | None = None,
         timeout: int = 20) -> subprocess.CompletedProcess:
    return subprocess.run(
        [str(_binary())] + args,
        cwd=tmp_path,
        env=_environment(tmp_path, extra_env),
        capture_output=True,
        text=True,
        timeout=timeout,
    )


def _write_ini(tmp_path: Path) -> Path:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(INI)
    return ini


def _write_stub(tmp_path: Path, sleep: float) -> Path:
    stub = tmp_path / "stub_runner.py"
    stub.write_text(STUB_RUNNER.format(python=sys.executable, sleep=sleep))
    stub.chmod(0o755)
    return stub


def _wait_for_state(tmp_path: Path, name: str, state: str, timeout: float = 5.0) -> str:
    record = tmp_path / "state" / f"{name}.json"
    deadline = time.time() + timeout
    last = ""
    while time.time() < deadline:
        if record.exists():
            import json

            last = json.loads(record.read_text()).get("state", "")
            if last == state:
                return last
        time.sleep(0.05)
    return last


def test_list_viewer_lists_the_ini_sections(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    proc = _run(tmp_path, ["--list-viewer"])
    assert proc.returncode == 0, proc.stderr
    assert "igi1vm.ini" in proc.stdout
    assert "(active: human)" in proc.stdout
    assert "human" in proc.stdout and "kind=model" in proc.stdout and "asset=human" in proc.stdout
    assert "weapon" in proc.stdout and "asset=ak47" in proc.stdout
    assert "(default)" in proc.stdout
    assert "stopped" in proc.stdout


def test_runtime_list_is_the_same_introspection(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    listed = _run(tmp_path, ["runtime", "list"])
    viewer = _run(tmp_path, ["--list-viewer"])
    assert listed.returncode == 0, listed.stderr
    assert listed.stdout == viewer.stdout


def test_list_viewer_without_an_ini_fails_loudly(tmp_path: Path) -> None:
    proc = _run(tmp_path, ["--list-viewer"])
    assert proc.returncode == 1
    assert "no igi1vm.ini" in proc.stderr


def test_help_and_version(tmp_path: Path) -> None:
    help_proc = _run(tmp_path, ["help"])
    assert help_proc.returncode == 0
    assert "start   runtime-cli" in help_proc.stdout
    assert "--list-viewer" in help_proc.stdout
    version_proc = _run(tmp_path, ["version"])
    assert version_proc.returncode == 0
    assert version_proc.stdout.startswith("igi1vm ")


def test_inspect_prints_a_qvm_header(tmp_path: Path) -> None:
    header = bytearray(64)
    header[0:4] = b"LOOP"
    struct.pack_into("<I", header, 4, 1)      # version major
    struct.pack_into("<I", header, 8, 0)      # version minor
    struct.pack_into("<I", header, 0x2C, 0)   # code offset
    struct.pack_into("<I", header, 0x30, 3)   # code size: three one-byte opcodes
    image = tmp_path / "sample.qvm"
    image.write_bytes(bytes(header))
    proc = _run(tmp_path, ["inspect", str(image)])
    assert proc.returncode == 0, proc.stderr
    assert "header: LOOP version 1.0" in proc.stdout
    assert "instructions: 3" in proc.stdout


def test_inspect_rejects_a_non_qvm_file(tmp_path: Path) -> None:
    bogus = tmp_path / "bogus.qvm"
    bogus.write_bytes(b"not a qvm image" + b"\0" * 64)
    proc = _run(tmp_path, ["inspect", str(bogus)])
    assert proc.returncode == 1
    assert "not a QVM image" in proc.stderr


def test_ps_reports_an_empty_state_dir(tmp_path: Path) -> None:
    proc = _run(tmp_path, ["ps"])
    assert proc.returncode == 0, proc.stderr
    assert "NAME" in proc.stdout
    assert "no runtime instances" in proc.stdout


def test_start_pause_resume_stop_lifecycle(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=30)
    runner_env = {"IGI1VM_RUNNER": str(stub)}
    try:
        started = _run(tmp_path, ["start", "runtime-cli", "human", "--frames", "3"], runner_env)
        assert started.returncode == 0, started.stderr
        assert "runtime 'human' started (pid " in started.stdout
        assert "mode runtime-cli" in started.stdout

        running = _run(tmp_path, ["ps"], runner_env)
        assert running.returncode == 0, running.stderr
        assert "human" in running.stdout and "runtime-cli" in running.stdout
        assert "running" in running.stdout

        paused = _run(tmp_path, ["pause", "runtime-cli", "human"], runner_env)
        assert paused.returncode == 0, paused.stderr
        assert "paused" in _run(tmp_path, ["ps"], runner_env).stdout

        resumed = _run(tmp_path, ["resume", "runtime-cli", "human"], runner_env)
        assert resumed.returncode == 0, resumed.stderr
        assert "running" in _run(tmp_path, ["ps"], runner_env).stdout

        stopped = _run(tmp_path, ["stop", "runtime-cli", "human"], runner_env)
        assert stopped.returncode == 0, stopped.stderr
        assert "stopped" in stopped.stdout
        assert "stopped" in _run(tmp_path, ["ps"], runner_env).stdout
    finally:
        _run(tmp_path, ["stop", "runtime-cli", "human"], runner_env)


def test_start_rejects_an_unknown_section(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    proc = _run(tmp_path, ["start", "runtime-cli", "nope"], {"IGI1VM_RUNNER": "/bin/true"})
    assert proc.returncode == 2
    assert "not in" in proc.stderr and "human" in proc.stderr


def test_start_logs_follows_the_runtime_until_it_exits(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=0.2)
    proc = _run(tmp_path, ["start", "runtime-cli", "human", "--frames", "2", "--logs"],
                {"IGI1VM_RUNNER": str(stub)})
    assert proc.returncode == 0, proc.stderr
    assert "viewer: stub" in proc.stdout
    assert "viewer: done" in proc.stdout
    assert _wait_for_state(tmp_path, "human", "exited") == "exited"


def test_restart_reuses_the_recorded_options(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=30)
    runner_env = {"IGI1VM_RUNNER": str(stub)}
    try:
        assert _run(tmp_path, ["start", "runtime-cli", "human", "--frames", "3"], runner_env).returncode == 0
        restarted = _run(tmp_path, ["restart", "runtime-cli", "human"], runner_env)
        assert restarted.returncode == 0, restarted.stderr
        assert "frames 3" in restarted.stdout
        assert "running" in _run(tmp_path, ["ps"], runner_env).stdout
    finally:
        _run(tmp_path, ["stop", "runtime-cli", "human"], runner_env)


def test_stop_when_not_running_is_a_no_op(tmp_path: Path) -> None:
    proc = _run(tmp_path, ["stop", "runtime-cli", "human"])
    assert proc.returncode == 0
    assert "is not running" in proc.stdout
