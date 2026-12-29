# PROJ-98 — Reversed Mods: level-change and jump/fall crash fixes

## Outcome

Fixed the menu manager handover and guarded the airborne teleport path, pushed directly to public `reversed-mods` at `cf54e7c18`.

### 1. Level-change menu FATAL

Root cause in `runtime/src/toolkit_menu_game.c`:
- `toolkit_menu_pick_screen_ids` / `toolkit_menu_pick_widget_ids` used process-static `chosen` flags, so after a level load the new MenuManager was handed the old screen/widget ids that were still held by the old tasks.
- A manager change in the pending-open path only set `script_ready = 0`; it did not free the old screens or select fresh ids. The stale `Task_FindById(root)` resolved to the old screen task, and `MenuManager_ArrangeWindow` dispatched null (`FATAL: dispatch to unknown address 00000000`, return `00418A51`).

Fixes:
- Manager change is detected at the top of `toolkit_menu_tick` and again at `toolkit_menu_ensure_script`, even when `script_ready` is already clear.
- The old manager's screens are cleaned up and the screen/widget id selection is reset so the new manager scans fresh free ids.
- `toolkit_menu_cleanup` only touches manager fields and frees resource nodes while the manager is still the live manager; a destroyed old manager's memory is not written.
- `toolkit_menu_owns_screen` confirms `Task_FindById(screen_id)` resolves to the task we built and that its `+0x44` manager pointer matches before `toolkit_menu_request` / `toolkit_menu_switch_screen` request a page.
- Added a manager-handover case to `tests/test_toolkit_menu.py`: a new MenuManager replaces the old one while an unrelated task holds the old root id, and the new page is built and opened with freshly chosen ids on the new manager (no stale request).

### 2. Jump/fall crash

The live log shows the 68.2s crash in `StatusMessageScreen_GetMessage` during the `jump/fall` state (`state=0000001C`). The old head also published toolkit HUD status messages through `StatusMessageShow` and cleared the status screen on every publish; that churn was removed upstream in `31d0826d8`. On top of that, `HumanPlayer_Update` now keeps an armed teleport target pending while the human is in the jump/fall state (`0x1c`) and applies it only once grounded, so the fall body is never handed an inconsistent position.

## PR

No PR. Direct push to public `reversed-mods`:

- `cf54e7c18` — `reversed-mods: rebind menu screens on manager change and guard airborne teleport`

Files changed: `runtime/src/toolkit_menu_game.c`, `src/human/HumanPlayer_Update.c`, `tests/test_toolkit_menu.py`.

## Needs

- Live level-change verification (`exit level -> new level -> F8`) was not scriptable through this session's UI harness: a `call LevelLoad` attempt from the toolkit console is an out-of-context call and the game reported its own fatal symbol-table error. The manager handover path is covered by the deterministic `test_toolkit_menu.py` case and by live F8 open/close/free cycles; a real UI level switch should still be confirmed on the device when next available.
- A full from-scratch rebuild of the final head was not repeated after the last incremental guard edit; the clean configure/build at the menu fix plus incremental builds were used for the live runs.

## Cost

$0.00 model cost. Device time: one from-scratch build (~3.5 min) plus incremental rebuilds, and several live Level6/Level9 runs.

## Lesson

Screen and widget ids are allocated against the live task table, so they must be re-chosen after any MenuManager replacement; a "freed" flag that only stops script reuse is not enough. Never write through a stale manager pointer once the task may have been destroyed by a level load, and validate task ownership (id -> built task -> manager pointer) before any MenuManager request.
