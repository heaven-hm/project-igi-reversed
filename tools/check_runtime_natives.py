#!/usr/bin/env python3
"""Verify the Game Runtime uses recovered game natives, not fakes or raw guesses.

The Game Runtime (`runtime/`, `shim/` and any viewer/HUD/sound/model path) may only
drive the game through a recovered native: a symbol in `src/` or the guest call path
to one.  Anything that imitates game behaviour instead is a violation of AGENTS.md
section 6 (differential-test integrity) and of the owner's rule against fake and mock
methods.  The five rules are:

``fake-stand-in``
    A local function or object named fake/mock/stub/dummy, i.e. a stand-in for a
    game behaviour that should come from a recovered native.
``hand-written-game-native``
    A hand-decompiled game function in the runtime whose recovered native already
    exists in ``src/``.
``hardcoded-game-data``
    A size, offset, value or game resource path that the game's own definitions
    should supply.
``raw-guest-poke``
    A raw guest-memory read or write (``memcpy(g_mem + ...)``, ``*_guest_u32``,
    ``igi_ptr`` dereference, or a record offset poked through a guest accessor)
    instead of a recovered native and its typed structs.
``bare-recovered-address``
    A bare US retail address literal in runtime code where the recovered symbol
    has a name; the readable symbol must be used instead.

Every finding names the file, line and rule it breaks.  Two registers keep the
check shippable on a tree that carries existing debt without letting that debt grow:

* ``tools/runtime_native_allowlist.json`` lists legitimate host-side plumbing (Win32
  and SDL shim entry points, file-system and window creation) one matching entry
  at a time.  Every entry requires a non-empty one-line reason; a bare entry is a
  register error, not an exemption.
* ``tools/runtime_native_debt.txt`` pins the existing violations per file and rule.
  A pinned count may only fall: a new occurrence is an error, and a stale row (the
  count fell) must be lowered in the same change.

Usage::

    python3 tools/check_runtime_natives.py
    python3 tools/check_runtime_natives.py --base-ref origin/develop
    python3 tools/check_runtime_natives.py --list
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

ALLOWLIST_FILE = "tools/runtime_native_allowlist.json"
DEBT_FILE = "tools/runtime_native_debt.txt"

C_SUFFIXES = {".c", ".h", ".cc", ".cpp", ".hpp"}

RULES = {
    "fake-stand-in": "local fake/mock/stub/dummy stand-in for a recovered game native",
    "hand-written-game-native": "hand-written game function where a recovered native exists in src/",
    "hardcoded-game-data": "hard-coded value, size, offset or string the game's own definitions supply",
    "raw-guest-poke": "raw guest-memory read/write instead of a recovered native and its typed structs",
    "bare-recovered-address": "bare US retail address where the recovered symbol has a name",
}

ALLOWLIST_KEYS = ("path", "rule", "match", "reason")

# Identifier families that claim to stand in for a real implementation.
FAKE_SNAKE = re.compile(r"(?:^|_)(?:fake|mock|stub|dummy)(?:_|$)", re.I)
FAKE_CAMEL = re.compile(r"(?:^|_)(?:Fake|Mock|Stub|Dummy|FAKE|MOCK|STUB|DUMMY)(?:[A-Z0-9_]|$)")

# A numeric literal that is a record layout value, not a US retail address.
DEFINE_RULE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)[ \t]+(?P<value>[^\s/]+)",
    re.M,
)
DEFINE_LAYOUT_NAME = re.compile(
    r"(?:^|_)(?:OFFSET|SIZE|BYTES|STRIDE|RECORD|HEADER|PRIORITY|WIDGET_COUNT|FOCUS_INDEX|"
    r"FRAME_SIZE|VERT_SIZE|TASK_TYPE_COUNT|WORLD_POOL)(?:$|_|[A-Z])"
)
NUMERIC_LITERAL = re.compile(r"^(?:0[xX][0-9A-Fa-f]+|\d+(?:\.\d+)?)(?:[uUlLfFdD]*)$")
ADDRESS_LITERAL = re.compile(r"0[xX]0{2}([0-9A-Fa-f]{6})[uU]?\b")

GAME_RESOURCE_STRING = re.compile(
    r'"(?:[^"\\]|\\.)*(?:LOCAL:|MISSIONS/|WEAPONS/|'
    r"\{[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}\})"
    r'(?:[^"\\]|\\.)*"'
)

GMEM_COPY = re.compile(r"\b(?:memcpy|memmove|memset)\s*\([^;\n]*\bg_mem\s*\+")
GUEST_HELPER = re.compile(r"\b\w*_guest_u(?:8|16|32|64)\w*\b|\bGuest_Memory\w*\b")
IGI_PTR = re.compile(
    r"\*\s*\([^)]*\)\s*igi_ptr\s*\(|igi_ptr\s*\([^)]*\)\s*(?:[+\-]|->|\[)"
)
ACCESSOR_CALL = re.compile(
    r"\b(?P<name>(?:WR|RD|WRF|RDF|WR8|RD8|WR16|RD16|WR32|RD32|WR64|RD64|"
    r"WRF32|RDF32|WRF64|RDF64|stf|ldf|st32|ld32|rt_st[A-Za-z0-9_]*|rt_ld[A-Za-z0-9_]*))"
    r"\s*\((?P<args>[^;\n]*)"
)
OFFSET_ARGUMENT = re.compile(r"\+\s*0[xX][0-9A-Fa-f]+")
DEFINE_ADDRESS_ALIAS = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)[ \t]+0[xX](?P<addr>00[0-9A-Fa-f]{6})[uU]?\b", re.M)


@dataclass(frozen=True)
class Finding:
    rule: str
    path: str
    line: int
    symbol: str
    detail: str

    def render(self) -> str:
        subject = f" ({self.symbol})" if self.symbol else ""
        return f"{self.path}:{self.line} [{self.rule}]{subject} {self.detail}"


def mask_source(text: str, *, keep_strings: bool = False) -> str:
    """Blank comments (and string/char contents) while keeping line numbers intact."""
    out: list[str] = []
    index = 0
    length = len(text)
    state = "code"
    while index < length:
        char = text[index]
        if state == "code":
            if char == "/" and index + 1 < length and text[index + 1] == "/":
                state = "line"
                out.append("  ")
                index += 2
                continue
            if char == "/" and index + 1 < length and text[index + 1] == "*":
                state = "block"
                out.append("  ")
                index += 2
                continue
            if char == '"' and not keep_strings:
                state = "string"
                out.append(" ")
                index += 1
                continue
            if char == "'" and not keep_strings:
                state = "char"
                out.append(" ")
                index += 1
                continue
            out.append(char)
            index += 1
            continue
        if state == "line":
            state = "code" if char == "\n" else state
            out.append("\n" if char == "\n" else " ")
            index += 1
            continue
        if state == "block":
            if char == "*" and index + 1 < length and text[index + 1] == "/":
                state = "code"
                out.append("  ")
                index += 2
                continue
            out.append("\n" if char == "\n" else " ")
            index += 1
            continue
        if state in ("string", "char"):
            quote = '"' if state == "string" else "'"
            if char == "\\":
                out.append("  " if not keep_strings else text[index : index + 2])
                index += 2
                continue
            if char == quote or char == "\n":
                if char == quote:
                    state = "code"
                elif char == "\n":
                    state = "code"
                out.append(" " if not keep_strings else char)
                index += 1
                continue
            out.append(" " if not keep_strings else char)
            index += 1
            continue
    return "".join(out)


def _line_at(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def _scan_files(root: Path) -> list[Path]:
    """Runtime C sources: runtime/, shim/, and any viewer/HUD/sound/model path."""
    files: set[Path] = set()
    for base in ("runtime", "shim"):
        directory = root / base
        if directory.is_dir():
            for path in directory.rglob("*"):
                if path.is_file() and path.suffix in C_SUFFIXES:
                    files.add(path)
    skip_parts = {
        ".git", "build", "docs", "src", "tests", "symbols", "tools", "evidence",
        "scripts", "node_modules", "__pycache__",
    }
    viewer_family = re.compile(r"(?:^|[/-])(?:viewer|hud|sound|model)(?:[/-]|$)", re.I)
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix not in C_SUFFIXES:
            continue
        relative = path.relative_to(root)
        if any(part in skip_parts or part.startswith("build.") for part in relative.parts):
            continue
        if viewer_family.search(relative.as_posix()):
            files.add(path)
    return sorted(files)


def load_symbol_index(root: Path) -> tuple[dict[int, str], dict[int, str], dict[int, str]]:
    """Return (function names, global names, recovered source paths) keyed by address."""
    functions: dict[int, str] = {}
    globals_: dict[int, str] = {}
    recovered: dict[int, str] = {}

    symbol_table = root / "symbols" / "symbols.tsv"
    if symbol_table.is_file():
        for row in symbol_table.read_text(errors="replace").splitlines()[1:]:
            parts = row.split("\t")
            if len(parts) >= 2 and re.fullmatch(r"[0-9A-Fa-f]{8}", parts[0]):
                functions.setdefault(int(parts[0], 16), parts[1])

    for relative in ("src/typed_globals.h", "src/globals.h"):
        header = root / relative
        if not header.is_file():
            continue
        for match in re.finditer(
            r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)[^\n]*?0[xX](?P<addr>00[0-9A-Fa-f]{6})[uU]?",
            header.read_text(errors="replace"),
            re.M,
        ):
            globals_.setdefault(int(match.group("addr"), 16), match.group("name"))

    source_root = root / "src"
    if source_root.is_dir():
        for source in sorted(source_root.rglob("*.c")):
            head = source.read_text(errors="replace")[:800]
            match = re.search(r"decompiled function ([0-9A-Fa-f]{8})", head)
            if match:
                recovered.setdefault(int(match.group(1), 16), source.relative_to(root).as_posix())
    return functions, globals_, recovered


def _fake_name(identifier: str) -> bool:
    return bool(FAKE_SNAKE.search(identifier) or FAKE_CAMEL.search(identifier))


def _retail_addresses(text: str) -> list[tuple[int, int]]:
    return [(_line_at(text, match.start()), int(match.group(1), 16)) for match in ADDRESS_LITERAL.finditer(text)]


def scan(root: Path = ROOT, files: list[Path] | None = None) -> list[Finding]:
    """Scan the Game Runtime and return every policy violation as a Finding."""
    root = root.resolve()
    functions, globals_, recovered = load_symbol_index(root)
    findings: set[Finding] = set()

    def suggest(address: int) -> str:
        return functions.get(address) or globals_.get(address) or ""

    for path in files or _scan_files(root):
        if path.is_absolute():
            path = path.resolve()
        relative = path.relative_to(root).as_posix()
        text = path.read_text(errors="replace")
        code = mask_source(text)
        with_strings = mask_source(text, keep_strings=True)

        # fake-stand-in: a named local stand-in for game behaviour.
        reported: set[str] = set()
        for match in re.finditer(r"\b[A-Za-z_]\w*\b", code):
            identifier = match.group(0)
            if identifier in reported or not _fake_name(identifier):
                continue
            reported.add(identifier)
            findings.add(
                Finding(
                    "fake-stand-in",
                    relative,
                    _line_at(code, match.start()),
                    identifier,
                    "local stand-in named like a fake/mock/stub/dummy instead of a recovered native",
                )
            )

        # hand-written-game-native: a hand-decompiled runtime implementation that
        # duplicates a recovered native already present in src/.
        header = text[: text.find("#include") if "#include" in text else len(text)]
        if "Hand-decompiled" in header:
            for line_number, address in _retail_addresses(header):
                if address in recovered:
                    symbol = functions.get(address) or suggest(address)
                    findings.add(
                        Finding(
                            "hand-written-game-native",
                            relative,
                            line_number,
                            symbol,
                            f"hand-written implementation at 0x{address:08X}; recovered native exists at {recovered[address]}",
                        )
                    )
                    break

        # hardcoded-game-data: layout constants and game resource paths.
        for match in DEFINE_RULE.finditer(code):
            name, value = match.group("name"), match.group("value")
            if not NUMERIC_LITERAL.match(value):
                continue
            if not DEFINE_LAYOUT_NAME.search(name):
                continue
            stripped = value.rstrip("uUlLfFdD")
            try:
                numeric = int(stripped, 16 if value.lower().startswith("0x") else 0)
            except ValueError:
                try:
                    numeric = float(stripped)
                except ValueError:
                    continue
            if numeric >= 0x00400000:
                continue
            findings.add(
                Finding(
                    "hardcoded-game-data",
                    relative,
                    _line_at(code, match.start()),
                    name,
                    f"hard-coded game layout constant {name} = {value}; use the recovered game definition",
                )
            )
        for match in GAME_RESOURCE_STRING.finditer(with_strings):
            findings.add(
                Finding(
                    "hardcoded-game-data",
                    relative,
                    _line_at(with_strings, match.start()),
                    "",
                    f"hard-coded game resource identifier {match.group(0)}; the game's own data path should supply it",
                )
            )

        # raw-guest-poke: raw guest-memory traffic instead of recovered natives.
        for match in GMEM_COPY.finditer(code):
            findings.add(
                Finding(
                    "raw-guest-poke",
                    relative,
                    _line_at(code, match.start()),
                    "g_mem",
                    "raw copy through g_mem instead of a recovered native and its typed structs",
                )
            )
        for match in GUEST_HELPER.finditer(code):
            findings.add(
                Finding(
                    "raw-guest-poke",
                    relative,
                    _line_at(code, match.start()),
                    match.group(0),
                    "raw guest-memory helper call instead of a recovered native",
                )
            )
        for match in IGI_PTR.finditer(code):
            findings.add(
                Finding(
                    "raw-guest-poke",
                    relative,
                    _line_at(code, match.start()),
                    "igi_ptr",
                    "raw guest-pointer dereference instead of a recovered native and a typed struct",
                )
            )
        aliases = {
            match.group("name"): int(match.group("addr"), 16)
            for match in DEFINE_ADDRESS_ALIAS.finditer(code)
        }
        for match in ACCESSOR_CALL.finditer(code):
            args = match.group("args")
            literal_offset = bool(OFFSET_ARGUMENT.search(args))
            alias = next((name for name in aliases if re.search(rf"\b{re.escape(name)}\b", args)), "")
            if not (literal_offset or alias):
                continue
            findings.add(
                Finding(
                    "raw-guest-poke",
                    relative,
                    _line_at(code, match.start()),
                    alias or match.group("name"),
                    "raw guest-memory access through a literal record offset or bare retail address",
                )
            )

        # bare-recovered-address: a retail address literal with a recovered name.
        for line_number, address in _retail_addresses(code):
            symbol = suggest(address)
            if not symbol:
                continue
            findings.add(
                Finding(
                    "bare-recovered-address",
                    relative,
                    line_number,
                    symbol,
                    f"bare retail address 0x{address:08X}; use the recovered symbol {symbol}",
                )
            )

    return sorted(findings, key=lambda finding: (finding.path, finding.line, finding.rule, finding.symbol))


def read_allowlist(root: Path = ROOT) -> tuple[list[dict], list[str]]:
    """Load the host-plumbing allowlist; every entry must carry a concrete reason."""
    path = root / ALLOWLIST_FILE
    if not path.is_file():
        return [], [f"{ALLOWLIST_FILE} is missing"]
    try:
        document = json.loads(path.read_text())
    except json.JSONDecodeError as error:
        return [], [f"{ALLOWLIST_FILE} is not valid JSON: {error}"]
    entries = document.get("entries") if isinstance(document, dict) else None
    if not isinstance(entries, list):
        return [], [f"{ALLOWLIST_FILE} must have an 'entries' list"]
    problems: list[str] = []
    for index, entry in enumerate(entries):
        if not isinstance(entry, dict):
            problems.append(f"{ALLOWLIST_FILE} entry {index}: not an object")
            continue
        missing = [key for key in ALLOWLIST_KEYS if not str(entry.get(key, "")).strip()]
        if missing:
            problems.append(f"{ALLOWLIST_FILE} entry {index}: missing {', '.join(missing)}")
            continue
        reason = str(entry["reason"]).strip()
        if len(reason.split()) < 4:
            problems.append(
                f"{ALLOWLIST_FILE} entry {index} ({entry['path']} {entry['match']}): reason is not a sentence"
            )
    return entries, problems


def _matches_allowlist(finding: Finding, entry: dict) -> bool:
    if finding.path != entry["path"] or finding.rule != entry["rule"]:
        return False
    if entry["match"] not in finding.symbol and entry["match"] not in finding.detail:
        return False
    return True


def read_debt(root: Path = ROOT) -> tuple[dict[tuple[str, str], int], list[str]]:
    """Load the pinned violation counts; each row carries path, rule, count and reason."""
    path = root / DEBT_FILE
    if not path.is_file():
        return {}, [f"{DEBT_FILE} is missing"]
    counts: dict[tuple[str, str], int] = {}
    problems: list[str] = []
    for number, line in enumerate(path.read_text().splitlines(), start=1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        columns = line.split("\t")
        if len(columns) != 4:
            problems.append(f"{DEBT_FILE}:{number}: expected four tab-separated columns")
            continue
        path_name, rule, count_text, reason = (column.strip() for column in columns)
        if rule not in RULES:
            problems.append(f"{DEBT_FILE}:{number}: unknown rule {rule!r}")
            continue
        if not count_text.isdigit():
            problems.append(f"{DEBT_FILE}:{number}: count {count_text!r} is not a number")
            continue
        if len(reason.split()) < 4:
            problems.append(f"{DEBT_FILE}:{number}: row needs a one-line reason, not {reason!r}")
            continue
        key = (path_name, rule)
        if key in counts:
            problems.append(f"{DEBT_FILE}:{number}: duplicate row for {path_name} {rule}")
            continue
        counts[key] = int(count_text)
    return counts, problems


def evaluate(findings: list[Finding], allowlist: list[dict], debt: dict[tuple[str, str], int]):
    """Split findings into allowlisted, pinned debt, and new (failing) violations."""
    allowlisted: list[Finding] = []
    remaining: list[Finding] = []
    for finding in findings:
        if any(_matches_allowlist(finding, entry) for entry in allowlist):
            allowlisted.append(finding)
        else:
            remaining.append(finding)

    actual: dict[tuple[str, str], int] = {}
    grouped: dict[tuple[str, str], list[Finding]] = {}
    for finding in remaining:
        key = (finding.path, finding.rule)
        actual[key] = actual.get(key, 0) + 1
        grouped.setdefault(key, []).append(finding)

    new_violations: list[Finding] = []
    stale_rows: list[str] = []
    for key, count in actual.items():
        pinned = debt.get(key, 0)
        if count > pinned:
            for finding in grouped[key][pinned:]:
                new_violations.append(finding)
    for key, pinned in debt.items():
        measured = actual.get(key, 0)
        if measured < pinned:
            stale_rows.append(
                f"{key[0]} {key[1]}: pinned {pinned}, measured {measured}; lower or remove the row"
            )
    return allowlisted, remaining, new_violations, stale_rows, actual


def allowlist_problems(entries: list[dict], problems: list[str], findings: list[Finding]) -> list[str]:
    """Validate that every allowlist entry is still load-bearing (no dead exemption)."""
    result = list(problems)
    for entry in entries:
        if not any(_matches_allowlist(finding, entry) for finding in findings):
            result.append(
                f"{ALLOWLIST_FILE}: stale entry {entry['path']} {entry['rule']} {entry['match']} matches no finding"
            )
    return result


def _git(root: Path, *arguments: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["git", *arguments], cwd=str(root), capture_output=True, text=True, check=False
    )


def changed_paths(root: Path, base_ref: str) -> tuple[set[str] | None, str]:
    """Return the files changed since the merge-base with base_ref, or an error."""
    base = _git(root, "merge-base", base_ref, "HEAD")
    if base.returncode != 0 or not base.stdout.strip():
        return None, f"cannot resolve {base_ref} to a merge-base in {root}"
    diff = _git(root, "diff", "--name-only", base.stdout.strip(), "HEAD")
    if diff.returncode != 0:
        return None, f"git diff against {base_ref} failed: {diff.stderr.strip()[:300]}"
    return {line.strip() for line in diff.stdout.splitlines() if line.strip()}, base.stdout.strip()


def run_check(root: Path = ROOT, base_ref: str | None = None, list_all: bool = False) -> dict:
    """Run the policy and return a report dict; ``ok`` is the verdict."""
    findings = scan(root)
    entries, problems = read_allowlist(root)
    debt, debt_problems = read_debt(root)
    problems = problems + debt_problems
    problems = allowlist_problems(entries, problems, findings)
    allowlisted, remaining, new_violations, stale_rows, actual = evaluate(findings, entries, debt)

    base = None
    changed: set[str] | None = None
    if base_ref:
        changed, base_info = changed_paths(root, base_ref)
        if changed is None:
            problems.append(base_info)
        else:
            base = base_info

    ok = not problems and not new_violations and not stale_rows
    return {
        "ok": ok,
        "root": str(root),
        "findings": findings,
        "allowlisted": allowlisted,
        "remaining": remaining,
        "new_violations": new_violations,
        "stale_rows": stale_rows,
        "actual": actual,
        "debt": debt,
        "allowlist": entries,
        "problems": problems,
        "base": base,
        "changed": changed,
        "list_all": list_all,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--base-ref", help="base branch/commit for a lane's pre-push check")
    parser.add_argument("--list", action="store_true", help="list every finding, including pinned debt")
    parser.add_argument("--root", default=str(ROOT), help="repository root to scan")
    arguments = parser.parse_args(argv)
    root = Path(arguments.root).resolve()

    report = run_check(root, base_ref=arguments.base_ref, list_all=arguments.list)
    if report["problems"]:
        for problem in report["problems"]:
            print(f"ERROR {problem}", file=sys.stderr)
    if report["new_violations"]:
        print("NEW VIOLATIONS (not allowlisted and not pinned in the debt register):")
        for finding in report["new_violations"]:
            print(f"  {finding.render()}")
    for row in report["stale_rows"]:
        print(f"STALE DEBT ROW: {row}")
    if arguments.list:
        print("ALL FINDINGS:")
        for finding in report["findings"]:
            print(f"  {finding.render()}")
    if report["base"]:
        changed_runtime = sorted(
            path for path in (report["changed"] or set()) if path.startswith(("runtime/", "shim/"))
        )
        print(
            f"Base {arguments.base_ref} -> merge-base {report['base'][:10]}: "
            f"{len(changed_runtime)} changed runtime/shim file(s)"
        )
    total = len(report["findings"])
    print(
        f"Runtime native policy: {total} finding(s); "
        f"{len(report['allowlisted'])} allowlisted, "
        f"{len(report['remaining']) - len(report['new_violations'])} pinned debt, "
        f"{len(report['new_violations'])} new, {len(report['problems'])} register problem(s)"
    )
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
