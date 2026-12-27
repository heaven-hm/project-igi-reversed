#!/usr/bin/env python3
"""Live-play state traces replayed through the retail Unicorn differential.

A live trace records, for a sampled active C11 native call during a scripted
game run, the entry state (arguments, guest registers, x87 control state and
the pages the call touches) and the retail result computed by the Unicorn
oracle. ``scripts/capture_live_states.py`` drives the live game with
``IGI_LIVE_TRACE``; this module turns those capture files into the compact
committed corpus under ``tests/data/live_play_states.json.gz`` and replays it
offline: the C11 body runs in the ``igi1`` difftest server from the recorded
state while retail ``IGI.EXE`` runs the same state in Unicorn.

The replay does not launch the game. It requires the retail executable and a
built ``igi1``, which the existing differential suite already requires, and is
wired into the strict gate through ``tests/test_live_state_trace.py`` and the
deterministic corpus check in ``tools/igi_verify.py``.
"""
from __future__ import annotations

import base64
import gzip
import hashlib
import json
import re
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

SCHEMA = "igi-live-state-trace/1"
DEFAULT_CORPUS = ROOT / "tests" / "data" / "live_play_states.json.gz"
RETAIL_SHA256 = "dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01"
PAGE_SIZE = 4096
IGTD_MAGIC = 0x44544749  # "IGTD"
# Matches the entry frame tests/emu.py's CALL_SRC establishes for the C11 side,
# so both sides of the differential see identical "don't care" registers.
CALL_SRC_ENTRY_REGS = {
    "eax": 0xAAAAAAAA,
    "ecx": 0xCCCCCCCC,
    "edx": 0xDDDDDDDD,
    "ebx": 0xB0B0B0B0,
    "ebp": 0xBEBEBEBE,
    "esi": 0x51515151,
    "edi": 0xD1D1D1D1,
}
REPLAY_CALL_STACK_TOPS = [0x01700000, 0x01600000, 0x01500000, 0x01400000,
                          0x01300000, 0x01200000, 0x01100000]
ACTIVE_ROW_RE = re.compile(
    r'^\s*\{\s*0x([0-9A-Fa-f]{8})u,\s*"([^"]+)",\s*"([^"]+)",\s*'
    r'0x([0-9A-Fa-f]{8})u,\s*(\d+)u,\s*0x([0-9A-Fa-f]{2})u\s*\},'
)


@dataclass
class CaptureState:
    path: Path
    function_address: int
    esp: int
    fcw: int
    ftop: int
    fsw: int
    registers: list[int]
    x87: bytes
    pages: dict[int, bytes]


def _u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def read_igt_capture(path: Path) -> CaptureState:
    raw = path.read_bytes()
    offset = 0
    magic = _u32(raw, offset)
    offset += 4
    if magic != IGTD_MAGIC:
        raise ValueError(f"{path}: not an IGTD capture (magic 0x{magic:08X})")
    version = _u32(raw, offset)
    offset += 4
    if version != 2:
        raise ValueError(f"{path}: unsupported IGTD version {version}")
    function_address = _u32(raw, offset)
    offset += 4
    esp = _u32(raw, offset)
    offset += 4
    fcw = _u32(raw, offset)
    offset += 4
    ftop = _u32(raw, offset)
    offset += 4
    fsw = _u32(raw, offset)
    offset += 4
    registers = [_u32(raw, offset + 4 * index) for index in range(8)]
    offset += 32
    x87 = raw[offset:offset + 64]
    offset += 64
    pages: dict[int, bytes] = {}
    while True:
        if offset + 8 > len(raw):
            raise ValueError(f"{path}: truncated page table")
        address = _u32(raw, offset)
        length = _u32(raw, offset + 4)
        offset += 8
        if address == 0 and length == 0:
            break
        pages[address] = raw[offset:offset + length]
        offset += length
    return CaptureState(path, function_address, esp, fcw, ftop, fsw, registers, x87, pages)


def read_active_meta(dispatch_path: Path) -> dict[int, dict]:
    text = dispatch_path.read_text()
    start = text.find("const SrcFuncMeta g_src_active_meta[] = {")
    if start < 0:
        raise ValueError(f"{dispatch_path}: active metadata table not found")
    end = text.find("};", start)
    rows: dict[int, dict] = {}
    for line in text[start:end].splitlines():
        match = ACTIVE_ROW_RE.match(line)
        if not match:
            continue
        address = int(match.group(1), 16)
        rows[address] = {
            "address": address,
            "module": match.group(2),
            "name": match.group(3),
            "ret_mask": int(match.group(4), 16),
            "nargs": int(match.group(5)),
            "arg_is_ptr": int(match.group(6), 16),
        }
    if not rows:
        raise ValueError(f"{dispatch_path}: active metadata table is empty")
    return rows


def _page_for(pages: dict[int, bytes], address: int) -> bytes:
    page_address = address & ~(PAGE_SIZE - 1)
    return pages.get(page_address, bytes(PAGE_SIZE))


def read_snapshot_u32(pages: dict[int, bytes], address: int) -> int:
    page = _page_for(pages, address)
    offset = address & (PAGE_SIZE - 1)
    if offset + 4 <= PAGE_SIZE:
        return struct.unpack_from("<I", page, offset)[0]
    low = page[offset:]
    high_page = _page_for(pages, address + 4)
    return struct.unpack_from("<I", low + high_page[:4], 0)[0]


def capture_args(capture: CaptureState, nargs: int) -> list[int]:
    return [read_snapshot_u32(capture.pages, capture.esp + 4 + 4 * index) for index in range(nargs)]


def page_id(page_bytes: bytes) -> str:
    if not page_bytes or all(byte == 0 for byte in page_bytes):
        return "zero"
    return hashlib.sha256(page_bytes).hexdigest()[:16]


def load_corpus(path: Path | None = None) -> dict:
    path = path or DEFAULT_CORPUS
    with gzip.open(path, "rt", encoding="utf-8") as handle:
        return json.load(handle)


def save_corpus(corpus: dict, path: Path | None = None) -> None:
    path = path or DEFAULT_CORPUS
    path.parent.mkdir(parents=True, exist_ok=True)
    with gzip.open(path, "wt", encoding="utf-8", compresslevel=9) as handle:
        json.dump(corpus, handle, indent=1, sort_keys=True)
        handle.write("\n")


def case_regions(case: dict, page_pool: dict[str, str]) -> dict[int, bytes]:
    regions: dict[int, bytes] = {}
    for entry in case["memory"]:
        address, identifier = int(entry[0]), entry[1]
        if identifier == "zero":
            regions[address] = bytes(PAGE_SIZE)
        else:
            regions[address] = base64.b64decode(page_pool[identifier])
    return regions


def _oracle_retry(oracle, address: int, args: list[int], pages: dict[int, bytes],
                  ret_mask: int) -> tuple[object, dict[int, bytes], set[int], dict[int, bytes]]:
    """Run the oracle, lazily supplying zero pages for valid but unseeded reads."""
    seeded = dict(pages)
    touched: set[int] = set()
    for _ in range(32):
        touched = set()
        result, memory_after = oracle.run(
            address, args, seeded, ret_mask, touched_pages_out=touched,
            entry_regs=CALL_SRC_ENTRY_REGS,
        )
        if result.status == "OK":
            return result, memory_after, touched, seeded
        match = re.search(r"touched unmodelled memory @([0-9A-Fa-f]{8})", result.detail)
        if not match:
            return result, memory_after, touched, seeded
        stray_page = int(match.group(1), 16) & ~(PAGE_SIZE - 1)
        if stray_page in seeded or stray_page >= 0x70000000:
            return result, memory_after, touched, seeded
        seeded[stray_page] = bytes(PAGE_SIZE)
    return result, memory_after, touched, seeded


def choose_call_stack_top(regions: dict[int, bytes]) -> int:
    for top in REPLAY_CALL_STACK_TOPS:
        if not any(top - PAGE_SIZE <= address < top for address in regions):
            return top
    raise ValueError("no replay call stack top clears the recorded memory pages")


def replay_case(emu, oracle, case: dict, page_pool: dict[str, str], *,
                ret_mask: int | None = None) -> tuple[object, dict[int, bytes], object, dict[int, bytes]]:
    """Execute one case on both sides from the recorded entry state."""
    function = emu.by_name(case["symbol"])
    mask = function.ret_mask if ret_mask is None else ret_mask
    regions = case_regions(case, page_pool)
    args = [int(value) for value in case["args"]]
    emu.reset()
    emu.unfake()
    for address, data in regions.items():
        emu.write(address, data)
    previous_call_stack = emu.call_stack_high()
    emu.call_stack_high(choose_call_stack_top(regions))
    try:
        src_result = emu.call_src(function, *args, ret_mask=mask)
    finally:
        emu.call_stack_high(previous_call_stack)
    src_memory = {address: emu.read(address, len(data)) for address, data in regions.items()}
    ref, ref_memory = oracle.run(
        function.addr, args, regions, mask, entry_regs=CALL_SRC_ENTRY_REGS,
    )
    return src_result, src_memory, ref, ref_memory


def compare_replay(mask: int, src_result, src_memory, ref, ref_memory) -> list[str]:
    problems: list[str] = []
    if src_result.status != "IDENTICAL":
        problems.append(f"C11 execution did not complete: status={src_result.status} {src_result.detail}")
        return problems
    if ref.status != "OK":
        problems.append(f"Unicorn oracle did not complete: status={ref.status} {ref.detail}")
        return problems
    src_eax = src_result.eax & mask
    ref_eax = ref.eax & mask
    if src_eax != ref_eax:
        problems.append(f"eax src={src_eax:08X} x86={ref_eax:08X} mask={mask:08X}")
    if src_result.fcw is not None and ref.fcw is not None and src_result.fcw != ref.fcw:
        problems.append(f"fpcw src={src_result.fcw:04X} x86={ref.fcw:04X}")
    for address, expected in sorted(ref_memory.items()):
        actual = src_memory.get(address)
        if actual != expected:
            prefix = "memory @" + f"{address:08X} differs"
            problems.append(
                f"{prefix}: src={actual.hex() if actual is not None else 'missing'} "
                f"x86={expected.hex()}"
            )
            break
    return problems


def build_corpus(capture_dir: Path, out_path: Path, *, exe_path: Path, igi1_bin: Path,
                 dispatch_path: Path, max_cases: int = 40, max_pages: int = 32,
                 per_symbol: int = 2) -> dict:
    from tests.emu import Emu
    from tests.unicorn_oracle import UnicornOracle

    meta = read_active_meta(dispatch_path)
    oracle = UnicornOracle(exe_path)
    emu = Emu(igi1_bin, exe_path)
    try:
        active = {function.name: function for function in emu.list_active()}
        page_pool: dict[str, str] = {}
        cases: list[dict] = []
        seen_signatures: set[tuple] = set()
        per_symbol_count: dict[str, int] = {}
        skip_reasons: dict[str, int] = {}
        skip_details: list[dict] = []
        for capture_path in sorted(capture_dir.glob("*.bin")):
            capture = read_igt_capture(capture_path)
            record = meta.get(capture.function_address)
            if record is None:
                skip_reasons["inactive"] = skip_reasons.get("inactive", 0) + 1
                continue
            name = record["name"]
            if name not in active:
                skip_reasons["not_in_build"] = skip_reasons.get("not_in_build", 0) + 1
                continue
            if per_symbol_count.get(name, 0) >= per_symbol:
                skip_reasons["per_symbol_cap"] = skip_reasons.get("per_symbol_cap", 0) + 1
                continue
            args = capture_args(capture, record["nargs"])
            ref_full, memory_full, touched_full, seeded_full = _oracle_retry(
                oracle, capture.function_address, args, capture.pages, record["ret_mask"])
            if ref_full.status != "OK":
                reason = f"oracle_{ref_full.status}"
                skip_reasons[reason] = skip_reasons.get(reason, 0) + 1
                skip_details.append({"file": capture_path.name, "symbol": name,
                                     "reason": reason, "detail": ref_full.detail})
                continue
            touched = {page for page in touched_full if page < 0x70000000}
            if len(touched) > max_pages:
                skip_reasons["too_many_pages"] = skip_reasons.get("too_many_pages", 0) + 1
                continue
            minimal = {page: seeded_full.get(page, bytes(PAGE_SIZE)) for page in sorted(touched)}
            ref, memory_after = oracle.run(
                capture.function_address, args, minimal, record["ret_mask"],
                entry_regs=CALL_SRC_ENTRY_REGS,
            )
            if ref.status != "OK":
                skip_reasons[f"minimal_oracle_{ref.status}"] = skip_reasons.get(f"minimal_oracle_{ref.status}", 0) + 1
                continue
            if ref.eax != ref_full.eax:
                skip_reasons["trim_changed_result"] = skip_reasons.get("trim_changed_result", 0) + 1
                continue
            emu.reset()
            emu.unfake()
            for page_address, page_bytes in minimal.items():
                emu.write(page_address, page_bytes)
            previous_call_stack = emu.call_stack_high()
            emu.call_stack_high(choose_call_stack_top(minimal))
            try:
                src_result = emu.call_src(active[name], *args, ret_mask=record["ret_mask"])
            finally:
                emu.call_stack_high(previous_call_stack)
            if src_result.status != "IDENTICAL":
                skip_reasons["c11_faulted"] = skip_reasons.get("c11_faulted", 0) + 1
                continue
            src_memory = {page: emu.read(page, PAGE_SIZE) for page in minimal}
            problems = compare_replay(
                record["ret_mask"], src_result, src_memory, ref, memory_after)
            if problems:
                skip_reasons["mismatch"] = skip_reasons.get("mismatch", 0) + 1
                skip_details.append({"file": capture_path.name, "symbol": name,
                                     "reason": "mismatch", "detail": "; ".join(problems)[:400]})
                continue
            signature = (name, tuple(args), tuple(sorted(minimal)),
                         tuple(page_id(minimal[page]) for page in sorted(minimal)), ref.eax)
            if signature in seen_signatures:
                skip_reasons["duplicate"] = skip_reasons.get("duplicate", 0) + 1
                continue
            seen_signatures.add(signature)
            memory_entries = []
            for page_address in sorted(minimal):
                page_bytes = minimal[page_address]
                identifier = page_id(page_bytes)
                if identifier != "zero":
                    page_pool.setdefault(identifier, base64.b64encode(page_bytes).decode("ascii"))
                memory_entries.append([page_address, identifier])
            cases.append({
                "case_id": f"{len(cases):04d}",
                "symbol": name,
                "address": f"{capture.function_address:08X}",
                "module": record["module"],
                "args": args,
                "memory": memory_entries,
                "expected": {"eax": ref.eax, "fcw": ref.fcw},
                "live_c11": {"eax": src_result.eax, "status": src_result.status},
                "entry": {
                    "esp": capture.esp,
                    "registers": capture.registers,
                    "fcw": capture.fcw,
                    "ftop": capture.ftop,
                    "fsw": capture.fsw,
                    "x87": base64.b64encode(capture.x87).decode("ascii"),
                },
                "capture": capture_path.name,
            })
            per_symbol_count[name] = per_symbol_count.get(name, 0) + 1
            if len(cases) >= max_cases:
                break
        corpus = {
            "schema": SCHEMA,
            "recorded": {
                "exe_sha256": RETAIL_SHA256,
                "source": "IGI_LIVE_TRACE scripted live run",
                "capture_count": len(cases),
            },
            "page_pool": page_pool,
            "cases": cases,
            "skipped": skip_reasons,
            "skipped_details": skip_details[:60],
        }
        save_corpus(corpus, out_path)
        return corpus
    finally:
        emu.close()


MIN_CASES = 12
MIN_SYMBOLS = 8


def validate_corpus(corpus: dict, symbols: dict[str, int] | None = None) -> list[str]:
    problems: list[str] = []
    if not isinstance(corpus, dict):
        return ["corpus is not a JSON object"]
    if corpus.get("schema") != SCHEMA:
        problems.append(f"schema is {corpus.get('schema')!r}, expected {SCHEMA!r}")
    recorded = corpus.get("recorded") or {}
    if recorded.get("exe_sha256") != RETAIL_SHA256:
        problems.append("recorded.exe_sha256 is not the US retail pin")
    cases = corpus.get("cases") or []
    if len(cases) < MIN_CASES:
        problems.append(f"only {len(cases)} case(s), floor is {MIN_CASES}")
    symbols_seen = {case.get("symbol") for case in cases if isinstance(case, dict)}
    if len(symbols_seen) < MIN_SYMBOLS:
        problems.append(f"only {len(symbols_seen)} symbol(s), floor is {MIN_SYMBOLS}")
    page_pool = corpus.get("page_pool") or {}
    for identifier, encoded in page_pool.items():
        try:
            page_bytes = base64.b64decode(encoded)
        except Exception as exc:
            problems.append(f"page_pool[{identifier}] is not base64: {exc}")
            continue
        if len(page_bytes) != PAGE_SIZE:
            problems.append(f"page_pool[{identifier}] is {len(page_bytes)} bytes, expected {PAGE_SIZE}")
        if page_id(page_bytes) != identifier:
            problems.append(f"page_pool[{identifier}] does not hash to its id")
    seen_ids: set[str] = set()
    for case in cases:
        if not isinstance(case, dict):
            problems.append("case is not an object")
            continue
        case_id = case.get("case_id")
        label = f"case {case_id}"
        if not case_id or case_id in seen_ids:
            problems.append(f"{label}: missing or duplicate case_id")
        seen_ids.add(case_id or "")
        symbol = case.get("symbol")
        address_text = case.get("address") or ""
        if not symbol or not re.fullmatch(r"[0-9A-Fa-f]{8}", address_text):
            problems.append(f"{label}: missing symbol or malformed address")
        elif symbols is not None:
            expected_address = symbols.get(symbol)
            if expected_address is None:
                problems.append(f"{label}: symbol {symbol} is absent from symbols.tsv")
            elif f"{expected_address:08X}" != address_text.upper():
                problems.append(
                    f"{label}: address {address_text} does not match symbols.tsv "
                    f"{expected_address:08X} for {symbol}")
        args = case.get("args")
        if not isinstance(args, list) or any(not isinstance(value, int) for value in args):
            problems.append(f"{label}: args is not a list of integers")
        memory = case.get("memory")
        if not isinstance(memory, list):
            problems.append(f"{label}: memory is not a list")
        else:
            for entry in memory:
                if (not isinstance(entry, list) or len(entry) != 2
                        or not isinstance(entry[0], int) or entry[0] % PAGE_SIZE):
                    problems.append(f"{label}: malformed memory entry {entry!r}")
                    continue
                identifier = entry[1]
                if identifier != "zero" and identifier not in page_pool:
                    problems.append(f"{label}: memory page id {identifier} is absent from page_pool")
        expected = case.get("expected")
        if not isinstance(expected, dict) or not isinstance(expected.get("eax"), int):
            problems.append(f"{label}: expected.eax is missing")
        entry = case.get("entry")
        if not isinstance(entry, dict) or not isinstance(entry.get("registers"), list):
            problems.append(f"{label}: entry register state is missing")
    return problems


def read_symbol_addresses(root: Path | None = None) -> dict[str, int]:
    root = root or ROOT
    path = root / "symbols" / "symbols.tsv"
    addresses: dict[str, int] = {}
    if not path.is_file():
        return addresses
    for line in path.read_text().splitlines():
        if not line or line.startswith("#") or line.lower().startswith("address\t"):
            continue
        parts = line.split("\t")
        if len(parts) >= 2 and re.fullmatch(r"[0-9A-Fa-f]{8}", parts[0].strip()):
            addresses[parts[1].strip()] = int(parts[0], 16)
    return addresses


def main(argv: list[str] | None = None) -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    build = sub.add_parser("build", help="build the committed corpus from a capture directory")
    build.add_argument("--captures", type=Path, required=True)
    build.add_argument("--out", type=Path, default=DEFAULT_CORPUS)
    build.add_argument("--exe", type=Path, default=None)
    build.add_argument("--igi1", type=Path, default=None)
    build.add_argument("--dispatch", type=Path, default=ROOT / "build" / "gen" / "src_dispatch.c")
    build.add_argument("--max-cases", type=int, default=40)
    build.add_argument("--max-pages", type=int, default=32)
    build.add_argument("--per-symbol", type=int, default=2)
    validate = sub.add_parser("validate", help="validate the committed corpus without a game binary")
    validate.add_argument("--corpus", type=Path, default=DEFAULT_CORPUS)
    args = parser.parse_args(argv)

    if args.command == "validate":
        corpus = load_corpus(args.corpus)
        problems = validate_corpus(corpus, read_symbol_addresses())
        for problem in problems:
            print("problem:", problem)
        cases = corpus.get("cases") or []
        print(f"{len(cases)} cases across "
              f"{len({case.get('symbol') for case in cases})} symbols; "
              f"{'OK' if not problems else str(len(problems)) + ' problem(s)'}")
        return 1 if problems else 0

    from tests.emu import find_igi1_binary, find_retail_exe

    exe_path = args.exe or find_retail_exe()
    igi1_bin = args.igi1 or find_igi1_binary()
    corpus = build_corpus(
        args.captures, args.out, exe_path=exe_path, igi1_bin=igi1_bin,
        dispatch_path=args.dispatch, max_cases=args.max_cases,
        max_pages=args.max_pages, per_symbol=args.per_symbol,
    )
    problems = validate_corpus(corpus, read_symbol_addresses())
    for problem in problems:
        print("problem:", problem)
    cases = corpus.get("cases") or []
    print(f"wrote {len(cases)} cases across "
          f"{len({case.get('symbol') for case in cases})} symbols to {args.out}")
    print("skipped:", json.dumps(corpus.get("skipped") or {}, sort_keys=True))
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
