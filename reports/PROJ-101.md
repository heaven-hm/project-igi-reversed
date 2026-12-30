# PROJ-101 — Reversed Mods: multi-level end-to-end verification and screenshots

## Follow-up — arrow-key vs mouse input paths at head 75cf2c64d

Command: 

```
python3 scripts/mods_menu_smoke.py --binary build/igi1 --game-dir ~/Downloads/IGI --levels 9 --input-path both --out-dir scratch/reports/PROJ-101-input3
```

- Arrow-key path: all toggle/focus checks PASS — Right turns Ammo on, Left turns it off, Right back on; Down moves to Ammo; Up returns to Teleport. Overall key-session result FAIL only on two checks outside the input-path scope: `teleport_applied` missing and a post-close `CRASH sig=10` in `StatusMessageScreen_Draw` (stack symbols `StatusMessageScreen_Draw`/`StatusScreen_Draw`) at t≈122s after the final F9 overlay sequence.
- Mouse path: PASS 10/10. Clicking the row frames at `(300,42)`, `(300,68)`, `(300,94)`, `(300,120)` produced `toolkit-cheat: health on`, `ammo on`, `magz on`, `anaconda on` and the matching `toolkit-menu` row lines.
- **Which path fails: neither on this head.** The owner's report was against the earlier head before `48e39991e` added the toolkit direct-pointer row hit-test dispatch; with that head merged (current `75cf2c64d`) mouse row clicks work.

Logs: `scratch/reports/PROJ-101-input3/level-9-keys/20261230-112226-direct-L9.log`, `scratch/reports/PROJ-101-input3/level-9-mouse/20261230-112430-direct-L9.log`, summary `scratch/reports/PROJ-101-input3/mods-menu-smoke.json`.

## Previous verification (head 84d5c16dd)

## Outcome

Automated end-to-end walk of the Reversed Mods menu passed on levels 4, 8 and 9 at head `84d5c16dd` (current `public/reversed-mods`): **29/29 checks per level**, no `CRASH` or `FATAL` log markers, and both F12 screenshots captured and validated per level.

Command:

```
python3 scripts/mods_menu_smoke.py --binary build/igi1 --game-dir ~/Downloads/IGI --levels 4,8,9 --out-dir scratch/reports/PROJ-101-final2
```

| Level | Result | Checks | CRASH/FATAL | Reversed Mods screenshot (F12) | Console page screenshot (F12) | Log |
| --- | --- | --- | --- | --- | --- | --- |
| 4 | PASS | 29/29 | none | `scratch/reports/PROJ-101-final2/level-4/captures/toolkit_000665.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-4/captures/toolkit_001140.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-4/20261229-232536-direct-L4.log` |
| 8 | PASS | 29/29 | none | `scratch/reports/PROJ-101-final2/level-8/captures/toolkit_000595.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-8/captures/toolkit_001077.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-8/20261229-232703-direct-L8.log` |
| 9 | PASS | 29/29 | none | `scratch/reports/PROJ-101-final2/level-9/captures/toolkit_000648.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-9/captures/toolkit_001124.png` (5120x1842, 37,728,945 B) | `scratch/reports/PROJ-101-final2/level-9/20261229-232831-direct-L9.log` |

Each check set covers: screen ids, menu open, Health toggle, god mode, Ammo toggle, unlimited ammo, Magz toggle + magz state, Slow Motion row + 50%, Teleport X/Y/Z inputs, teleport armed, Weapon list selection, Ammo Amount input, Give Weapon, Reset All row + reset state, Debug Overlay row + overlay shown + overlay live, Console row, console request, second console command, Resume row, closed twice, second console open, screenshots valid, and no CRASH/FATAL.

Screenshots are real F12 captures from the running game; downscaled copies are in `~/.capy/artifacts/captain-igi-captain/renders/PROJ-101/`, and the raw logs plus summary JSON are in `~/.capy/artifacts/captain-igi-captain/logs/proj-101/`.

### Smoke harness changes

- `scripts/mods_menu_smoke.py` now enables toolkit capture, sets an absolute `capture_dir` per level (the game runs with cwd = game dir), presses F12 on the Reversed Mods page and on the console page, validates both PNGs (PNG signature + non-zero size), and asserts one check per new menu row: Health, Ammo, Magz, Slow Motion, Teleport X/Y/Z, Weapon list + Ammo Amount, Give Weapon, Reset All, Debug Overlay, Console and Resume.
- `tests/test_mods_menu_smoke.py` covers the extended log markers and capture configuration.

## PR

No PR (direct push to `public/reversed-mods`). Commits: `dcb7d54d4` (smoke script + tests) and `d3a742965` (this report), both included in the verified head `84d5c16dd`. Never touched `develop`.

## Needs

Nothing blocking. All igi1 processes started by this run were killed by the smoke harness; no igi1 from this worktree remained.

## Cost

- ~4.5 min per full 4/8/9 walk, plus rebuilds after upstream merges.
- Local device runs only.

## Lesson

A capture path in the ini is interpreted relative to the game process cwd, not the repo — resolve `capture_dir` to an absolute path before writing the smoke ini, and validate the written PNG files rather than relying on render-category log lines (which the smoke ini suppresses).
