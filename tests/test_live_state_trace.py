"""Replay committed live-play states through the retail Unicorn differential.

Every case is a real state captured from a scripted live game run: the call's
arguments and memory pages came out of `IGI_LIVE_TRACE`, and the expectation is
US retail x86 executing that same state in Unicorn. The C11 body executes from
the identical state in the difftest server and must agree on eax, x87 control
word and every recorded memory page. No game launch is needed at test time.
"""
from __future__ import annotations

from pathlib import Path

import pytest

from tools.live_state_trace import (
    DEFAULT_CORPUS,
    compare_replay,
    load_corpus,
    replay_case,
)

pytestmark = pytest.mark.retail

ROOT = Path(__file__).resolve().parent.parent
CORPUS_PATH = ROOT / "tests" / "data" / "live_play_states.json.gz"


def _load_cases() -> list[dict]:
    if not CORPUS_PATH.is_file():
        return []
    return load_corpus(CORPUS_PATH).get("cases") or []


CASES = _load_cases()
CASE_IDS = [f"{case['symbol']}:{case['case_id']}" for case in CASES]


def test_live_state_corpus_is_present() -> None:
    assert CORPUS_PATH == DEFAULT_CORPUS
    assert CASES, f"{CORPUS_PATH} has no cases; capture and build the live-state corpus"


@pytest.mark.parametrize("case", CASES, ids=CASE_IDS)
def test_live_state_case_matches_retail(h, case: dict) -> None:
    corpus = load_corpus(CORPUS_PATH)
    page_pool = corpus.get("page_pool") or {}
    try:
        function = h.emu.by_name(case["symbol"])
    except KeyError:
        raise AssertionError(
            f"{case['symbol']} @ {case['address']} is not in the built active dispatch table; "
            "the live-state corpus cannot replay a native the bridge no longer activates")
    src_result, src_memory, ref, ref_memory = replay_case(
        h.emu, h.oracle, case, page_pool, ret_mask=function.ret_mask)
    assert ref.status == "OK", (
        f"retail oracle could not replay live state {case['case_id']} for "
        f"{case['symbol']}: {ref.status} {ref.detail}")
    expected = case["expected"]
    assert ref.eax == expected.get("eax"), (
        f"retail replay of live state {case['case_id']} for {case['symbol']} returned "
        f"{ref.eax:08X}, corpus recorded {expected.get('eax')}")
    problems = compare_replay(function.ret_mask, src_result, src_memory, ref, ref_memory)
    assert not problems, (
        f"live state {case['case_id']} for {case['symbol']} @ {case['address']} "
        f"(args={case['args']}): " + "; ".join(problems))
