"""Locate the POSIX bash the repository's shell scripts need.

On Windows `shutil.which("bash")` often resolves to the WSL launcher stub in
System32, which exits non-zero when no distribution is installed. Git for
Windows ships the bash the scripts were written for, so prefer that one.
"""
from __future__ import annotations

import os
import shutil
import sys
from pathlib import Path


def bash_path() -> str | None:
    named = shutil.which("bash")
    if sys.platform != "win32":
        return named
    candidates: list[Path] = []
    git = shutil.which("git")
    if git:
        git_dir = Path(git).resolve().parent
        candidates += [git_dir.parent / "bin" / "bash.exe", git_dir / "bash.exe"]
    for base in (os.environ.get("ProgramFiles"), os.environ.get("ProgramFiles(x86)")):
        if base:
            candidates.append(Path(base) / "Git" / "bin" / "bash.exe")
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    if named and "system32" not in Path(named).as_posix().lower():
        return named
    return None
