"""Game Runtime shadow directory: an edited WEAPONS/*/WEAPON.QVM wins, writes stay in shadow.

The playable mode (`kind = game`) boots the real game with the shadow directory
active: the game's own file layer reads through `win_path_to_host_read`, which
asks `rt_shadow_find` first, and writes through `win_path_to_host_write`, which
asks `rt_shadow_write_path`.  So an edited `WEAPONS/AK47/WEAPON.QVM` placed in
the shadow directory is the file the mission loads, and nothing the game writes
lands in the install folder.

These portable tests drive the real `runtime/src/runtime_shadow.c` through a
compiled harness (and pin the shim wiring in `shim/src/kernel32.c`): no retail
executable and no built viewer are needed.  The live run is exercised by the
exe-gated playable-mode test.
"""
from __future__ import annotations

import ctypes
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SHADOW_SOURCE = ROOT / "runtime" / "src" / "runtime_shadow.c"
SHADOW_HEADER = ROOT / "runtime" / "include" / "runtime_shadow.h"
KERNEL32_SOURCE = ROOT / "shim" / "src" / "kernel32.c"

PATH_SIZE = 1024


def _host_compiler() -> str | None:
    for name in ("cc", "gcc", "clang"):
        path = shutil.which(name)
        if path:
            return path
    return None


@pytest.fixture(scope="module")
def shadow_library(tmp_path_factory: pytest.TempPathFactory) -> ctypes.CDLL:
    compiler = _host_compiler()
    if not compiler:
        pytest.skip("no host C compiler to build the runtime_shadow harness")
    library_path = tmp_path_factory.mktemp("shadow-library") / (
        "libruntime_shadow.dylib" if sys.platform == "darwin" else "libruntime_shadow.so"
    )
    link_flag = "-dynamiclib" if sys.platform == "darwin" else "-shared"
    build = subprocess.run(
        [
            compiler,
            "-std=gnu11",
            link_flag,
            "-fPIC",
            "-O0",
            "-D_GNU_SOURCE",
            "-I",
            str(ROOT / "runtime" / "include"),
            str(SHADOW_SOURCE),
            "-o",
            str(library_path),
        ],
        capture_output=True,
        text=True,
    )
    assert build.returncode == 0, f"runtime_shadow.c did not compile: {build.stderr}"
    library = ctypes.CDLL(str(library_path))
    library.rt_shadow_set_dir.argtypes = [ctypes.c_char_p]
    library.rt_shadow_set_dir.restype = ctypes.c_int
    library.rt_shadow_dir.restype = ctypes.c_char_p
    library.rt_shadow_configured.restype = ctypes.c_int
    library.rt_shadow_find.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t]
    library.rt_shadow_find.restype = ctypes.c_int
    library.rt_shadow_find_directory.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t]
    library.rt_shadow_find_directory.restype = ctypes.c_int
    library.rt_shadow_write_path.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t]
    library.rt_shadow_write_path.restype = ctypes.c_int
    return library


def _shadow_find(library: ctypes.CDLL, relative: str) -> str | None:
    out = ctypes.create_string_buffer(PATH_SIZE)
    if not library.rt_shadow_find(relative.encode(), out, PATH_SIZE):
        return None
    return out.value.decode()


def _shadow_write_path(library: ctypes.CDLL, relative: str) -> str | None:
    out = ctypes.create_string_buffer(PATH_SIZE)
    if not library.rt_shadow_write_path(relative.encode(), out, PATH_SIZE):
        return None
    return out.value.decode()


def _shadow_directory(library: ctypes.CDLL, relative: str) -> str | None:
    out = ctypes.create_string_buffer(PATH_SIZE)
    if not library.rt_shadow_find_directory(relative.encode(), out, PATH_SIZE):
        return None
    return out.value.decode()


def _make_game_tree(install: Path, shadow: Path, relative: str) -> tuple[Path, Path]:
    install_file = install / relative
    install_file.parent.mkdir(parents=True, exist_ok=True)
    install_file.write_bytes(b"install weapon script\n")
    shadow_file = shadow / relative
    shadow_file.parent.mkdir(parents=True, exist_ok=True)
    shadow_file.write_bytes(b"edited weapon script\n")
    return install_file, shadow_file


def test_shadow_weapon_script_wins_over_the_install_copy(
    shadow_library: ctypes.CDLL, tmp_path: Path
) -> None:
    install = tmp_path / "IGI"
    shadow = tmp_path / "IGI-edits"
    install_file, shadow_file = _make_game_tree(install, shadow, "WEAPONS/AK47/WEAPON.QVM")
    assert shadow_library.rt_shadow_set_dir(str(shadow).encode()) == 0
    try:
        assert shadow_library.rt_shadow_configured() == 1
        resolved = _shadow_find(shadow_library, "WEAPONS/AK47/WEAPON.QVM")
        assert resolved is not None and os.path.samefile(resolved, shadow_file), (
            "the shadow copy of WEAPONS/AK47/WEAPON.QVM is not the file the runtime resolves"
        )
        assert Path(resolved).read_bytes() == b"edited weapon script\n"
        assert install_file.read_bytes() == b"install weapon script\n"
    finally:
        shadow_library.rt_shadow_set_dir(b"")


@pytest.mark.parametrize("weapon_dir", ["AK47", "M16A2", "MP5SD"])
def test_every_weapon_script_directory_is_shadowed(
    shadow_library: ctypes.CDLL, tmp_path: Path, weapon_dir: str
) -> None:
    install = tmp_path / "IGI"
    shadow = tmp_path / "IGI-edits"
    relative = f"WEAPONS/{weapon_dir}/WEAPON.QVM"
    _, shadow_file = _make_game_tree(install, shadow, relative)
    assert shadow_library.rt_shadow_set_dir(str(shadow).encode()) == 0
    try:
        resolved = _shadow_find(shadow_library, relative)
        assert resolved is not None and os.path.samefile(resolved, shadow_file)
    finally:
        shadow_library.rt_shadow_set_dir(b"")


def test_shadow_lookup_is_case_insensitive_like_the_games_paths(
    shadow_library: ctypes.CDLL, tmp_path: Path
) -> None:
    install = tmp_path / "IGI"
    shadow = tmp_path / "IGI-edits"
    _, shadow_file = _make_game_tree(install, shadow, "WEAPONS/AK47/WEAPON.QVM")
    assert shadow_library.rt_shadow_set_dir(str(shadow).encode()) == 0
    try:
        lowercase = _shadow_find(shadow_library, "weapons/ak47/weapon.qvm")
        assert lowercase is not None and os.path.samefile(lowercase, shadow_file)
        backslashed = _shadow_find(shadow_library, "WEAPONS\\AK47\\WEAPON.QVM")
        assert backslashed is not None and os.path.samefile(backslashed, shadow_file)
    finally:
        shadow_library.rt_shadow_set_dir(b"")


def test_shadow_lookup_does_not_escape_the_shadow_directory(
    shadow_library: ctypes.CDLL, tmp_path: Path
) -> None:
    install = tmp_path / "IGI"
    shadow = tmp_path / "IGI-edits"
    _make_game_tree(install, shadow, "WEAPONS/AK47/WEAPON.QVM")
    assert shadow_library.rt_shadow_set_dir(str(shadow).encode()) == 0
    try:
        assert _shadow_find(shadow_library, "../IGI/WEAPONS/AK47/WEAPON.QVM") is None
        assert _shadow_write_path(shadow_library, "../IGI/WEAPONS/AK47/WEAPON.QVM") is None
    finally:
        shadow_library.rt_shadow_set_dir(b"")


def test_a_game_write_is_redirected_into_the_shadow_directory(
    shadow_library: ctypes.CDLL, tmp_path: Path
) -> None:
    install = tmp_path / "IGI"
    shadow = tmp_path / "IGI-edits"
    shadow.mkdir()
    install_file, _ = _make_game_tree(install, shadow, "WEAPONS/AK47/WEAPON.QVM")
    install_before = (install_file.read_bytes(), install_file.stat().st_mtime_ns)
    assert shadow_library.rt_shadow_set_dir(str(shadow).encode()) == 0
    try:
        relative = "WEAPONS/NEW/WEAPON.QVM"
        destination = _shadow_write_path(shadow_library, relative)
        assert destination is not None, "a shadowed write was not redirected"
        destination_path = Path(destination)
        assert os.path.normcase(str(destination_path.resolve())) == os.path.normcase(str((shadow / relative).resolve()))
        destination_path.parent.mkdir(parents=True, exist_ok=True)
        destination_path.write_bytes(b"written by the game\n")
        assert destination_path.read_bytes() == b"written by the game\n"
        assert not (install / relative).exists(), "the write landed in the game folder"
        assert (install_file.read_bytes(), install_file.stat().st_mtime_ns) == install_before
    finally:
        shadow_library.rt_shadow_set_dir(b"")


def test_without_a_shadow_directory_no_write_is_redirected(
    shadow_library: ctypes.CDLL,
) -> None:
    shadow_library.rt_shadow_set_dir(b"")
    assert shadow_library.rt_shadow_configured() == 0
    assert _shadow_write_path(shadow_library, "WEAPONS/AK47/WEAPON.QVM") is None


def _strip_c_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    return re.sub(r"//[^\n]*", "", source)


def _function_body(source: str, marker: str) -> str:
    start = source.index(marker)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace : index + 1]
    raise AssertionError(f"no balanced body for {marker}")


def test_the_file_shim_routes_reads_through_the_shadow_lookup() -> None:
    source = _strip_c_comments(KERNEL32_SOURCE.read_text(encoding="utf-8"))
    read_body = _function_body(source, "void win_path_to_host_read(")
    assert "rt_shadow_find(rest, shadow_path" in read_body, (
        "win_path_to_host_read no longer resolves the shadow copy"
    )
    write_body = _function_body(source, "int win_path_to_host_write(")
    assert "rt_shadow_write_path(rest, shadow_path" in write_body, (
        "win_path_to_host_write no longer redirects game writes into the shadow directory"
    )
    create_body = _function_body(source, "SHIM(kernel32, CreateFileA)")
    assert "win_path_to_host_read(win, path" in create_body, (
        "CreateFileA no longer reads through the shadow-aware path"
    )
    assert "win_path_to_host_write(win, path" in create_body, (
        "CreateFileA no longer writes through the shadow-aware path"
    )
    delete_body = _function_body(source, "SHIM(kernel32, DeleteFileA)")
    assert "rt_shadow_find(rest, path" in delete_body, (
        "DeleteFileA no longer restricts a shadowed delete to the shadow copy"
    )
    find_body = _function_body(source, "SHIM(kernel32, FindFirstFileA)")
    assert "rt_shadow_find_directory" in find_body, (
        "FindFirstFileA no longer lists the shadow directory's entries"
    )


def test_the_shadow_contract_declares_the_three_operations() -> None:
    header = SHADOW_HEADER.read_text(encoding="utf-8")
    for function in ("rt_shadow_find", "rt_shadow_find_directory", "rt_shadow_write_path"):
        assert function in header, f"runtime_shadow.h does not declare {function}"
