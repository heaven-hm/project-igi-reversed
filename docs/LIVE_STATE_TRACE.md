# Live-play state trace: offline Unicorn differential for real gameplay states

The existing differential suite proves a C11 body against US retail x86 on
hand-written fixtures. Those fixtures only exercise the branches their authors
thought of, and the scripted live game run asserts almost nothing about the
natives' outputs. This corpus closes that gap: states are captured from a real
scripted level run, committed as a compact trace, and replayed offline against
the retail Unicorn oracle by a required pytest test and a deterministic gate
check. No game launch is needed at gate time.

## What is in the gate

| Piece | Role |
| --- | --- |
| `runtime/src/capture.c` (`IGI_LIVE_TRACE`) | records sampled active-native entry states during a live run |
| `scripts/capture_live_states.py` | drives one headless hybrid level with the scripted input plan and captures states |
| `tools/live_state_trace.py` | builds the committed corpus, validates it, and replays one case on both sides |
| `tests/data/live_play_states.json.gz` | the committed corpus: page pool + cases with args, memory pages, expected retail eax/fcw |
| `tests/test_live_state_trace.py` | replays every case: C11 body in the `igi1` difftest server vs retail x86 in Unicorn |
| `tools/igi_verify.py: check_live_state_trace` | deterministic static check: corpus present, valid, pinned, symbols still exist, replay runner present |

The replay test is marked `retail`, so it runs in the exe-gated pytest suite and
in `tools/igi_verify.py --scope live` (both already require the retail
executable and a built `igi1`). The static strict-gate check does not need
either and fails if the corpus is deleted, corrupted, emptied, or names a
symbol that has left `symbols.tsv`. Nothing in the replay launches the game:
`igi1` runs only as the line-oriented `IGI_DIFFTEST=stdio` server.

## Capture format

`IGI_LIVE_TRACE=<prefix>[:<max_total>[:<per_fn>[:<stride>[:<after_ms>]]]]`
installs a hook at the generated `rt_src_*` entry adapter. For a sampled call
it writes an IGTD file (version 2) with the guest registers, x87 control/status
state and these pages:

- non-zero pages of the image's static data window (`0x00530000..0x00C40000`);
- the call's stack window (`esp - 0x400 .. esp + 0x400`);
- the first two pages at every pointer argument (pointer-typed from the active
  metadata, plus anything that looks like a heap pointer).

A full-memory capture during gameplay is about 64 MiB per call, which is why
the live writer is compact. A sample runs the native once inside the hook so
the live C11 result is logged beside the state in `<prefix>.meta`. The adapter
is told the call already ran.

`IGI_LIVE_TRACE_ONLY=<Name1,Name2>` restricts sampling to named natives, and
`--only` passes it from the capture script.

## Capture from a live run

```bash
# build igi1 first (needs IGI_EXE)
cmake -S . -B build -G Ninja -DIGI_EXE="$HOME/.capy/work/igi-game/IGI/IGI.EXE"
cmake --build build --target igi1 --parallel 4

# one headless hybrid level with the scripted plan in scripts/config.ini
python3 scripts/capture_live_states.py --level 1 --seconds 32 \
    --after-ms 7000 --max-total 120 --per-fn 2 --stride 800 \
    --out /tmp/live-trace-full

# optional targeted capture for a specific native class
python3 scripts/capture_live_states.py --level 1 --seconds 26 \
    --after-ms 4000 --max-total 40 --per-fn 8 --stride 5 \
    --only "Path_GetExtension,ModelLod_Find,SoundInst_Push,Explosion_New" \
    --out /tmp/live-trace-defects
```

The capture script is a single headless game process and terminates it at the
end of the window. Run only one game instance at a time on the shared device.

## Build and validate the committed corpus

```bash
python3 tools/live_state_trace.py build \
    --captures /tmp/live-trace-full \
    --out tests/data/live_play_states.json.gz \
    --max-cases 40 --max-pages 32 --per-symbol 2

python3 tools/live_state_trace.py validate
```

For several capture directories, hard-link or copy their `capture_*.bin` files
into one directory under distinct names and pass that directory.

The builder:

1. reads each capture's args from the live stack;
2. runs the retail oracle from the full captured state, adding zero pages for
   valid unmodelled reads the oracle names;
3. trims the page set to the pages the retail path actually touches (maximum
   `--max-pages`), and confirms the trimmed state gives the same eax;
4. executes the C11 body from the same state with the harness's replay stack
   frame moved below the captured stack pages (`STACK_HI` on the difftest
   server) so the frame cannot overwrite live bytes;
5. keeps only cases where eax, x87 control word and all recorded pages match
   retail, deduplicates by state, and stores a page pool keyed by SHA-256.

Cases rejected during the build are listed in the corpus `skipped` counts and
`skipped_details` (oracle FAULT for stubbed Win32 imports, page cap, or a
mismatch).

## Replay at gate time

```bash
IGI_EXE="$HOME/.capy/work/igi-game/IGI/IGI.EXE" \
python3 -m pytest tests/test_live_state_trace.py -q
```

Each case seeds the recorded pages into a fresh difftest server, calls the C11
native with the recorded arguments, runs the retail function in Unicorn from
the same state, and fails on any difference in eax (under the native's return
mask), x87 control word, or post-call bytes of any recorded page. The oracle
replay must also reproduce the `expected.eax` recorded in the corpus.

The deterministic gate check is part of `--scope static`:

```bash
python3 tools/igi_verify.py --strict --scope static --base-ref origin/develop
```

## Proving the corpus catches a regression

Revert one of the bodies fixed earlier this week, rebuild, and run the replay
test. For example, for `SoundInst_Push` the pre-fix body stored the host pointer
of the node instead of its guest address; restoring those two stores makes the
replay of the captured push state fail on the recorded pages, while the tree
without the revert stays green.

```bash
# 1. apply the body revert locally, build without reconfiguring
cmake --build build --target igi1 --parallel 4
# 2. confirm the mutant is the one compiled (the bridge rewrites src/ at configure only)
grep -n "<mutated expression>" src/<module>/<Name>.c
# 3. run the replay test: it must fail on the reverted case
IGI_EXE="$HOME/.capy/work/igi-game/IGI/IGI.EXE" \
python3 -m pytest tests/test_live_state_trace.py -q
# 4. restore the body and rebuild
```

## Limits and honest scope

- A case only proves the native for the recorded state: the entry args, the
  image data window, and the pages the retail path reads or writes. The replay
  call frame uses the harness's sentinel registers (eax/ecx/edx/ebx/ebp/esi/edi),
  matching the existing differential tests; it is not a register snapshot.
- Recorded entry registers and x87 state stay in the capture header for
  provenance; the comparison is eax, fcw and memory pages.
- The builder drops a case when retail imports are unresolved (`oracle_FAULT`)
  or when the state needs more than `--max-pages` pages. The `skipped` section
  of the corpus reports every drop so the coverage is never overstated.
- A new native is covered by a fresh capture+build run; the committed corpus is
  the evidence the gate replays, not a claim about every branch of the function.
