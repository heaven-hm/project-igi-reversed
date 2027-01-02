"""Game Runtime: the VM Runtime's two modes, `game` and `console`.

A section with `kind = game` runs the real game in the game's own window
(`mode = game`, the default).  `mode = console` — or `--mode console` on the
command line — runs the same game headless with the same log lines: the
playable run does not open a window on the person's screen.

The portable checks compile the ini reader (`runtime_vm.c`) for a host C
compiler and prove the section's `mode` key is read and the CLI override lands;
they also pin the headless switch in `runtime_game.c`.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
VM_SOURCE = ROOT / "runtime/src/runtime_vm.c"
GAME_SOURCE = ROOT / "runtime/src/runtime_game.c"

DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include "runtime_vm.h"

int main(int argc, char **argv) {
    if (argc < 2)
        return 2;
    if (rt_vm_load_file(argv[1], "level3") != 0) {
        printf("error: %s\n", rt_vm_error());
        return 1;
    }
    const RtVmSection *section = rt_vm_section();
    if (section == NULL)
        return 1;
    printf("mode=%s\n", section->mode);
    if (argc >= 3) {
        rt_vm_set_mode(argv[2]);
        printf("override=%s\n", rt_vm_section()->mode);
    }
    return 0;
}
"""


def _compile_vm_reader(tmp_path: Path) -> Path:
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if compiler is None:
        pytest.skip("no host C compiler available")
    driver = tmp_path / "vm_mode_driver.c"
    driver.write_text(DRIVER, encoding="utf-8")
    binary = tmp_path / "vm_mode_driver"
    built = subprocess.run(
        [compiler, "-std=c11", "-I", str(ROOT / "runtime/include"), str(driver),
         str(VM_SOURCE), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert built.returncode == 0, built.stderr
    return binary


def test_the_section_mode_key_is_read_and_the_cli_override_lands(tmp_path: Path) -> None:
    binary = _compile_vm_reader(tmp_path)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[level3]\nkind = game\nlevel = 3\nmode = console\n", encoding="utf-8")
    result = subprocess.run([str(binary), str(ini)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "mode=console" in result.stdout

    result = subprocess.run([str(binary), str(ini), "game"], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "override=game" in result.stdout


def test_a_section_without_a_mode_key_defaults_to_the_game_window(tmp_path: Path) -> None:
    binary = _compile_vm_reader(tmp_path)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[level3]\nkind = game\nlevel = 3\n", encoding="utf-8")
    result = subprocess.run([str(binary), str(ini), "console"], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "mode=\n" in result.stdout
    assert "override=console" in result.stdout


def test_console_mode_switches_the_playable_run_to_headless() -> None:
    source = GAME_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(section->mode, "console") == 0' in source, (
        "runtime_game.c does not read the section's mode key"
    )
    assert "IGI_HEADLESS" in source, (
        "console mode does not set the headless switch the shim reads"
    )
    assert '"mode %s' in source, "the playable log line does not name the mode"
