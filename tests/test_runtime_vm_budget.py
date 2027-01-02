"""Game Runtime ini budget: a playable section carries no frames/seconds budget.

`frames` and `seconds` are the viewer's run budget.  A playable section
(`kind = game`) is the real game on its own loop, so the ini reader drops those
two keys for that kind: a viewer section switched to `game` cannot leak its
budget into the playable run and end it after a few frames.  An explicit
`--frames` on the command line still bounds a playable run.

The parser is compiled against a small driver so the applied values are
measured from the compiled code, not read back from the source text.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
PARSER_SOURCE = ROOT / "runtime/src/runtime_vm.c"
PARSER_HEADER = ROOT / "runtime/include/runtime_vm.h"

DRIVER = r"""
#include "runtime_vm.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc < 3)
        return 2;
    if (rt_vm_load_file(argv[1], argv[2]) != 0) {
        fprintf(stderr, "%s\n", rt_vm_error());
        return 1;
    }
    const RtVmSection *section = rt_vm_section();
    printf("load %s %d %d\n", section->kind, section->frames, section->seconds);
    rt_vm_set_frames(7);
    section = rt_vm_section();
    printf("cli %d %d\n", section->frames, section->seconds);
    RtVmSection sections[RT_VM_MAX_SECTIONS];
    char active[RT_VM_NAME_MAX] = "";
    int count = rt_vm_scan(argv[1], sections, RT_VM_MAX_SECTIONS, active, sizeof(active));
    printf("scan %d\n", count);
    for (int index = 0; index < count; index++)
        printf("section %s %s %d %d\n", sections[index].name, sections[index].kind,
               sections[index].frames, sections[index].seconds);
    return 0;
}
"""

INI = """\
[runtime]
active = viewer

; The active section can be switched to the playable kind by the GUI; the
; viewer budget it carried must not apply to the playable run.
[viewer]
kind = game
level = 3
frames = 5
seconds = 2

[late]
frames = 5
seconds = 2
kind = game
level = 3

[hud]
kind = hud
frames = 5
seconds = 2
"""


@pytest.fixture(scope="module")
def parser_binary(tmp_path_factory: pytest.TempPathFactory) -> Path:
    compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if compiler is None:
        pytest.skip("no host C compiler available")
    directory = tmp_path_factory.mktemp("runtime-vm-budget")
    driver = directory / "budget_driver.c"
    driver.write_text(DRIVER)
    binary = directory / "budget_driver"
    built = subprocess.run(
        [compiler, "-std=c11", "-I", str(ROOT / "runtime/include"), str(driver),
         str(PARSER_SOURCE), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert built.returncode == 0, built.stderr
    return binary


def _dump(parser_binary: Path, tmp_path: Path, section: str) -> dict[str, object]:
    ini = tmp_path / "igi1vm.ini"
    ini.write_text(INI)
    result = subprocess.run([str(parser_binary), str(ini), section],
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    loaded: dict[str, object] = {}
    scan: dict[str, tuple[str, int, int]] = {}
    lines = result.stdout.strip().splitlines()
    for line in lines:
        fields = line.split()
        if fields[0] == "load":
            loaded["kind"] = fields[1]
            loaded["frames"] = int(fields[2])
            loaded["seconds"] = int(fields[3])
        elif fields[0] == "cli":
            loaded["cli_frames"] = int(fields[1])
            loaded["cli_seconds"] = int(fields[2])
        elif fields[0] == "section":
            scan[fields[1]] = (fields[2], int(fields[3]), int(fields[4]))
    loaded["scan"] = scan
    return loaded


def test_a_playable_section_drops_the_viewer_budget(parser_binary: Path, tmp_path: Path) -> None:
    loaded = _dump(parser_binary, tmp_path, "viewer")
    assert loaded["kind"] == "game"
    assert (loaded["frames"], loaded["seconds"]) == (0, 0), (
        "a kind = game section kept its frames/seconds budget: a viewer section switched to "
        "the playable kind would end the game early"
    )


def test_the_key_order_does_not_matter(parser_binary: Path, tmp_path: Path) -> None:
    loaded = _dump(parser_binary, tmp_path, "late")
    assert loaded["kind"] == "game"
    assert (loaded["frames"], loaded["seconds"]) == (0, 0), (
        "frames/seconds before kind = game still reached the playable section"
    )


def test_a_viewer_section_keeps_its_budget(parser_binary: Path, tmp_path: Path) -> None:
    loaded = _dump(parser_binary, tmp_path, "hud")
    assert loaded["kind"] == "hud"
    assert (loaded["frames"], loaded["seconds"]) == (5, 2), (
        "a viewer section's frames/seconds budget must still apply"
    )


def test_a_cli_frame_override_still_bounds_a_playable_run(parser_binary: Path, tmp_path: Path) -> None:
    loaded = _dump(parser_binary, tmp_path, "viewer")
    assert (loaded["cli_frames"], loaded["cli_seconds"]) == (7, 0), (
        "an explicit --frames (rt_vm_set_frames) must still bound a playable run"
    )


def test_the_scan_reports_no_budget_for_playable_sections(parser_binary: Path, tmp_path: Path) -> None:
    scan = _dump(parser_binary, tmp_path, "viewer")["scan"]
    assert scan["viewer"] == ("game", 0, 0)
    assert scan["late"] == ("game", 0, 0)
    assert scan["hud"] == ("hud", 5, 2)


def test_the_header_documents_the_playable_budget_exception() -> None:
    header = PARSER_HEADER.read_text()
    assert "ignored when kind = game" in header, (
        "runtime_vm.h does not document that the viewer budget is ignored for kind = game"
    )
