"""VM Runtime command-line surface (`igi1vm`) regression tests.

These cover the lifecycle manager (start / ps / pause / resume / stop) and the
ini introspection (`runtime list`, `--list-viewer`, `inspect`, `help`,
`version`).  The lifecycle cases point the launcher at a stub runner through
`IGI1VM_RUNNER`, so they need no window and no game boot; they do need the
built binary, which is why the whole module is in the exe-gated suite.
"""
from __future__ import annotations

import os
import re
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
import fcntl
import os
import sys
import time

name = sys.argv[2] if len(sys.argv) > 2 else "runtime"
state_dir = os.environ.get("IGI1VM_STATE_DIR")
if state_dir:
    lock = open(os.path.join(state_dir, name + ".lock"), "w")
    fcntl.flock(lock, fcntl.LOCK_EX)
    with open(os.path.join(state_dir, name + ".runs"), "a") as record:
        record.write("%d %.3f %s\\n" % (os.getpid(), time.time(), " ".join(sys.argv[1:])))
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


def _start_pid(output: str) -> int:
    match = re.search(r"started \(pid (\d+)", output)
    assert match, output
    return int(match.group(1))


def _process_alive(pid: int) -> bool:
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    return True


def _process_state(pid: int) -> str:
    proc = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True)
    return proc.stdout.strip()


def _wait_gone(pid: int, timeout: float = 5.0) -> bool:
    deadline = time.time() + timeout
    while time.time() < deadline:
        if not _process_alive(pid):
            return True
        time.sleep(0.05)
    return not _process_alive(pid)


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
    assert "start runtime <name>" in help_proc.stdout
    assert "--mode console|game" in help_proc.stdout
    assert "runtime-game / runtime-console" in help_proc.stdout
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
        started = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--frames", "3"], runner_env)
        assert started.returncode == 0, started.stderr
        assert "runtime 'human' started (pid " in started.stdout
        assert "mode game" in started.stdout
        pid = _start_pid(started.stdout)
        assert _process_alive(pid)

        running = _run(tmp_path, ["ps"], runner_env)
        assert running.returncode == 0, running.stderr
        assert "human" in running.stdout and "game" in running.stdout
        assert "running" in running.stdout

        paused = _run(tmp_path, ["pause", "runtime", "human"], runner_env)
        assert paused.returncode == 0, paused.stderr
        assert "paused" in _run(tmp_path, ["ps"], runner_env).stdout
        assert _process_state(pid).startswith("T"), _process_state(pid)

        resumed = _run(tmp_path, ["resume", "runtime", "human"], runner_env)
        assert resumed.returncode == 0, resumed.stderr
        assert "running" in _run(tmp_path, ["ps"], runner_env).stdout
        assert "T" not in _process_state(pid), _process_state(pid)

        stopped = _run(tmp_path, ["stop", "runtime", "human"], runner_env)
        assert stopped.returncode == 0, stopped.stderr
        assert "stopped" in stopped.stdout
        assert "stopped" in _run(tmp_path, ["ps"], runner_env).stdout
        assert _wait_gone(pid), "the runtime process is still alive after stop"
    finally:
        if "pid" in locals():
            try:
                os.kill(pid, 9)
            except OSError:
                pass
        _run(tmp_path, ["stop", "runtime", "human"], runner_env)


def test_start_rejects_an_unknown_section(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    proc = _run(tmp_path, ["start", "runtime", "nope"], {"IGI1VM_RUNNER": "/bin/true"})
    assert proc.returncode == 2
    assert "not in" in proc.stderr and "human" in proc.stderr


def test_start_logs_follows_the_runtime_until_it_exits(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=0.2)
    proc = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--frames", "2", "--logs"],
                {"IGI1VM_RUNNER": str(stub)})
    assert proc.returncode == 0, proc.stderr
    assert "viewer: stub" in proc.stdout
    assert "viewer: done" in proc.stdout
    assert "exited" in _run(tmp_path, ["ps"]).stdout


def test_restart_reuses_the_recorded_options(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=30)
    runner_env = {"IGI1VM_RUNNER": str(stub)}
    try:
        started = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--frames", "3"], runner_env)
        assert started.returncode == 0, started.stderr
        first_pid = _start_pid(started.stdout)
        restarted = _run(tmp_path, ["restart", "runtime", "human"], runner_env)
        assert restarted.returncode == 0, restarted.stderr
        assert "frames 3" in restarted.stdout
        second_pid = _start_pid(restarted.stdout)
        assert _process_alive(second_pid)
        assert "running" in _run(tmp_path, ["ps"], runner_env).stdout
        # The restarted child records its own pid and arguments; the first child
        # may have been stopped before it could write its line.
        runs_file = tmp_path / "state" / "human.runs"
        deadline = time.time() + 5.0
        runs: list[str] = []
        while time.time() < deadline:
            runs = runs_file.read_text().strip().splitlines() if runs_file.exists() else []
            if runs and runs[-1].split(" ", 1)[0] == str(second_pid):
                break
            time.sleep(0.05)
        assert runs and runs[-1].split(" ", 1)[0] == str(second_pid), runs
        assert "--frames 3" in runs[-1], runs[-1]
        assert _wait_gone(first_pid), "restart left the previous process alive"
    finally:
        for candidate in (locals().get("first_pid"), locals().get("second_pid")):
            if candidate:
                try:
                    os.kill(candidate, 9)
                except OSError:
                    pass
        _run(tmp_path, ["stop", "runtime", "human"], runner_env)


def test_stop_when_not_running_is_a_no_op(tmp_path: Path) -> None:
    proc = _run(tmp_path, ["stop", "runtime", "human"])
    assert proc.returncode == 0
    assert "is not running" in proc.stdout


def test_start_passes_the_shadow_directory_to_the_runtime(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    shadow = tmp_path / "shadow"
    shadow.mkdir()
    stub = _write_stub(tmp_path, sleep=0.2)
    proc = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--frames", "1",
                           "--shadow", str(shadow), "--logs"],
                {"IGI1VM_RUNNER": str(stub)})
    assert proc.returncode == 0, proc.stderr
    assert f"shadow: {shadow}" in proc.stdout
    # The child is launched with the resolved shadow directory.
    runs_file = tmp_path / "state" / "human.runs"
    assert runs_file.exists(), proc.stdout
    assert f"--shadow {shadow}" in runs_file.read_text()


def test_start_rejects_a_missing_shadow_directory(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    missing = tmp_path / "no-such-shadow"
    proc = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--shadow", str(missing)],
                {"IGI1VM_RUNNER": "/bin/true"})
    assert proc.returncode == 2
    assert "shadow directory not found" in proc.stderr
    assert missing.name in proc.stderr


def test_restart_reuses_the_recorded_shadow_directory(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    shadow = tmp_path / "shadow"
    shadow.mkdir()
    stub = _write_stub(tmp_path, sleep=30)
    runner_env = {"IGI1VM_RUNNER": str(stub)}
    try:
        started = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--shadow", str(shadow)],
                       runner_env)
        assert started.returncode == 0, started.stderr
        first_pid = _start_pid(started.stdout)
        restarted = _run(tmp_path, ["restart", "runtime", "human"], runner_env)
        assert restarted.returncode == 0, restarted.stderr
        assert f"shadow: {shadow}" in restarted.stdout
        second_pid = _start_pid(restarted.stdout)
    finally:
        for candidate in (locals().get("first_pid"), locals().get("second_pid")):
            if candidate:
                try:
                    os.kill(candidate, 9)
                except OSError:
                    pass
        _run(tmp_path, ["stop", "runtime", "human"], runner_env)


def test_console_mode_is_recorded_and_passed_to_the_runtime(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=0.2)
    proc = _run(tmp_path, ["start", "runtime", "human", "--mode", "console", "--frames", "2", "--logs"],
                {"IGI1VM_RUNNER": str(stub)})
    assert proc.returncode == 0, proc.stderr
    assert "mode console" in proc.stdout
    assert "viewer: stub" in proc.stdout
    assert "console" in _run(tmp_path, ["ps"]).stdout
    runs_file = tmp_path / "state" / "human.runs"
    assert runs_file.exists(), proc.stdout
    assert "--mode console" in runs_file.read_text()


def test_console_mode_is_the_default_and_mode_game_can_be_named(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=0.2)
    default = _run(tmp_path, ["start", "runtime", "human", "--logs"], {"IGI1VM_RUNNER": str(stub)})
    assert default.returncode == 0, default.stderr
    assert "mode console" in default.stdout
    named = _run(tmp_path, ["start", "runtime", "human", "--mode", "game", "--logs"],
                 {"IGI1VM_RUNNER": str(stub)})
    assert named.returncode == 0, named.stderr
    assert "mode game" in named.stdout
    aliased = _run(tmp_path, ["start", "runtime-game", "human", "--logs"],
                   {"IGI1VM_RUNNER": str(stub)})
    assert aliased.returncode == 0, aliased.stderr
    assert "mode game" in aliased.stdout
    console_alias = _run(tmp_path, ["start", "runtime-console", "human", "--logs"],
                         {"IGI1VM_RUNNER": str(stub)})
    assert console_alias.returncode == 0, console_alias.stderr
    assert "mode console" in console_alias.stdout


def test_an_unknown_mode_is_refused(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    proc = _run(tmp_path, ["start", "--mode", "shell", "human"], {"IGI1VM_RUNNER": "/bin/true"})
    assert proc.returncode == 2
    assert "unknown mode 'shell'" in proc.stderr


def test_restart_reuses_the_recorded_console_mode(tmp_path: Path) -> None:
    _write_ini(tmp_path)
    stub = _write_stub(tmp_path, sleep=30)
    runner_env = {"IGI1VM_RUNNER": str(stub)}
    try:
        started = _run(tmp_path, ["start", "runtime", "human"], runner_env)
        assert started.returncode == 0, started.stderr
        first_pid = _start_pid(started.stdout)
        restarted = _run(tmp_path, ["restart", "human"], runner_env)
        assert restarted.returncode == 0, restarted.stderr
        assert "mode console" in restarted.stdout
        second_pid = _start_pid(restarted.stdout)
    finally:
        for candidate in (locals().get("first_pid"), locals().get("second_pid")):
            if candidate:
                try:
                    os.kill(candidate, 9)
                except OSError:
                    pass
        _run(tmp_path, ["stop", "runtime", "human"], runner_env)
