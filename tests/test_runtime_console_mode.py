"""VM Runtime: the two modes, `game` and `console`.

A section with `kind = game` runs the real game in its own window
(`mode = game`) or headless (`mode = console`), and the command line's
`--mode game|console` overrides the section.  `console` runs the same thing
with no UI window, logs only: `main.c` sets `IGI_HEADLESS=1` before any SDL
init, so the platform and renderer layers stay headless.

The portable checks compile the ini reader (`runtime_vm.c`) for the host C
compiler and prove the section's `mode` key is read; the rest pin the wiring
that applies the override and switches the run to headless.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
VM_SOURCE = ROOT / "runtime/src/runtime_vm.c"
CLI_SOURCE = ROOT / "runtime/src/runtime_cli.c"
MAIN_SOURCE = ROOT / "runtime/src/main.c"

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


def test_the_section_mode_key_is_read(tmp_path: Path) -> None:
    binary = _compile_vm_reader(tmp_path)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[level3]\nkind = game\nlevel = 3\nmode = console\n", encoding="utf-8")
    result = subprocess.run([str(binary), str(ini)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "mode=console" in result.stdout

    ini.write_text("[level3]\nkind = game\nlevel = 3\nmode = game\n", encoding="utf-8")
    result = subprocess.run([str(binary), str(ini)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "mode=game" in result.stdout


def test_a_section_without_a_mode_key_leaves_the_mode_empty(tmp_path: Path) -> None:
    binary = _compile_vm_reader(tmp_path)
    ini = tmp_path / "igi1vm.ini"
    ini.write_text("[level3]\nkind = game\nlevel = 3\n", encoding="utf-8")
    result = subprocess.run([str(binary), str(ini)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "mode=\n" in result.stdout


def test_the_cli_override_and_headless_switch_are_wired() -> None:
    cli = CLI_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(resolved->mode, "console") == 0' in cli, (
        "runtime_cli.c does not apply the section's mode key"
    )
    assert "g_cli_mode_given" in cli, "the command line's --mode does not override the section"
    main = MAIN_SOURCE.read_text(encoding="utf-8")
    assert "runtime_cli_console_mode()" in main, "main.c does not read the console mode"
    assert "IGI_HEADLESS" in main, "console mode does not set the headless switch the shim reads"
