# PROJ-94 — remove raw guest-memory access from the mod toolkit

## Summary

The Reversed Mods runtime no longer reads or writes the guest image directly.
Direct `g_mem`, `RD32`/`WR32`, hard-coded guest addresses and the old
`*_guest_u32` / `*_guest_ok` helpers were removed from the toolkit and from the
game-specific runtime paths. Runtime code now calls the recovered C natives in
`src/` (or the bounded accessor symbols in `src/toolkit_guest.c` for fields that
have no recovered native).

The change was pushed to `public/reversed-mods` directly (no PR, `develop`
untouched).

## Sites removed

### `runtime/src/toolkit_menu_game.c`

- Removed the hard-coded menu macros `TOOLKIT_MENU_FONT`,
  `TOOLKIT_MENU_LIST_FONT`, `TOOLKIT_MENU_GUEST_BLOCK_SIZE`,
  `TOOLKIT_MENU_GUEST_STRING_SIZE`, `TOOLKIT_MENU_REFRESH_MS`,
  `TOOLKIT_MENU_GAME_POINTER_SLOT` (0x0057BABC) and
  `TOOLKIT_MENU_GAME_ROOT_OFFSET` (0x44).
- Removed every `g_mem`, `RD32`, `WR32` and `memcpy(g_mem + ...)` in this file.
- Removed hard-coded `guest_call` addresses for menu widgets and menu-manager
  commands.
- Replaced them with recovered natives: `Game_Get`, `Game_IsPaused`,
  `Game_SetPaused`, `MenuManager_Run`, `MenuManager_RequestScreen`,
  `MenuManager_LeaveMenus`, `MenuManager_GetType`,
  `MenuManager_DisableInput`, `MenuManager_EnableInput`, `InputBox_Activate`,
  `VarString_Bind`, `Task_NewHead`, `Mem_Alloc`, `Task_Broadcast`,
  `ListBox_AddItem`, `ListBox_Layout`, `Script_RegisterFunction`,
  `Script_RegisterIntFunction`, `Script_GetArgInt`, `Script_GetArgString`,
  `Task_FindById`, `Task_FindChild`, `TaskType_Find`,
  `Param_GetChangedEvent`, and the widget `*_GetParams` functions.
- Font names now come from the game's recovered strings
  (`string_font3_fnt_0053b55c`, `string_font1_fnt_0053b574`) through
  `Guest_MenuFontName`; no fixed guest scratch block size or 250 ms refresh
  macro remains. Allocations are exact-size through `scratch_alloc_permanent`
  and `Mem_Alloc`.

### `runtime/src/toolkit.c`

- Replaced `TOOLKIT_TASK_COUNT_ADDRESS` reads with `Task_GetCount()`.
- Replaced the human state read with `Human_GetState()`.
- Replaced the human crouch/body byte read with `Human_IsCrouching()`.
- Removed the `TOOLKIT_HUMAN_*` address and offset macros from
  `runtime/include/toolkit.h`.
- Position reads go through `Guest_HumanPosition` until a recovered position
  accessor exists.

### `runtime/src/toolkit_cheats.c`

- Removed the hard-coded damage/ammo/position address and offset macros from
  `runtime/include/toolkit_cheats.h`.
- Damage observation now uses `Guest_HumanDamage` (see “still needs a native”
  below).

### `runtime/src/toolkit_console.c`

- `mem.read` and `mem.write` go through `Guest_MemoryRangeValid`,
  `Guest_MemoryReadBytes` and `Guest_MemoryWriteBytes` instead of `g_mem`
  indexing.
- `call` still dispatches by user-supplied symbol or address through
  `guest_call`; that is the command's contract, not a fixed game address.

### `runtime/src/toolkit_menu.c`

- Removed the unused hard-coded font macros. The file holds only the host-side
  menu model and actions; no guest access remains.

### `runtime/src/toolkit_png.c`

- Audited: pure host PNG writer, no guest access. No changes.

### `runtime/src/toolkit_message.c`

- Audited: only uses `guest_call` for the test-only `IGI_MESSAGE_TEST` trigger
  to invoke `Error_Show` / `Warning_Show` by symbol name. No raw memory access.

### `runtime/src/diag.c`

- Replaced player state/body raw reads with `Human_GetState()` and
  `Human_IsCrouching()`.
- Replaced the move-scale read with `HumanPlayer_GetMoveScale()`.
- Other diagnostic field samples now go through `Guest_MemoryRead*` helpers
  (see remaining list).

### `runtime/src/igi_fixes.c`

- Removed direct `g_mem` accesses and the `GAME_SAVE_CONFIG` /
  `GAME_CONFIG_PATH` hard-coded definitions.
- Uses `Guest_Memory*`, `Flow_Get()` and `Config_Write()` instead.

### `runtime/src/src_win32_bridge.c`

- The recovered host-bridge bounce copies now use the `Guest_Memory*`
  accessors rather than `g_mem` indexing.

### New accessor layer

- Added `src/toolkit_guest.c` and `src/toolkit_guest.h`, wired into
  `CMakeLists.txt`. The layer bounds-checks guest reads/writes and owns the
  remaining field offsets so runtime code does not poke guest memory directly.

### Tests

- `tests/test_toolkit_capture.py`, `test_toolkit_cheats.py`,
  `test_toolkit_console.py`, `test_toolkit_menu.py`, `test_toolkit_mods.py`
  and `test_toolkit_overlay.py` were updated to stub the recovered symbols the
  runtime now calls and to use local seed constants instead of removed
  address macros. No assertion was weakened.

## Access that still needs a recovered native

No new retail native was invented. The following operations have no recovered
getter/setter in `src/`, so they remain behind `src/toolkit_guest.c` or the
existing diagnostic helpers and are listed here for follow-up:

- Human position `+0x20/+0x28/+0x30` (`Guest_HumanPosition`).
- Human damage total `+0x254` (`Guest_HumanDamage`).
- Game root task-manager pointer `Game + 0x44` (`Guest_GameRoot`; `Game_Get()`
  is recovered, the root field is not).
- Menu manager screen/state `+0x20` / `+0x28`
  (`Guest_MenuManagerScreenState`, `Guest_MenuManagerSetScreenState`).
- Task text slot `+0x54` (`Guest_TaskNameRead` / `Guest_TaskNameClear`;
  `Task_GetName` is a different formatted-name API).
- InputBox caret byte `+0x195` and cursor index `+0x1A0`
  (`toolkit_menu_game.c`).
- MenuText frame coordinates `+0x20/+0x24` and VarString binding at `+0x11C`
  (`toolkit_menu_game.c`).
- Task-manager linkage at `Task + 0x44` (`TOOLKIT_MENU_TASK_MANAGER_OFFSET` in
  `toolkit_menu_game.c`).
- MenuString registration fields `Manager + 0x260` and node `+0x84`
  (`toolkit_menu_game.c`).
- ListBox task-type read at `+0x1C` and tree dump fields
  (`toolkit_menu_game.c`).
- Diagnostic samples in `runtime/src/diag.c` for human/physics/animation
  offsets (for example `0x2FC`/`0x33D` were converted to recovered natives;
  other offsets still use `diag_u32`/`diag_u8`/`diag_f32`/`diag_f64`).
- Diagnostic/hook field reads in `runtime/src/igi_fixes.c` for window state,
  clock counters, widget rectangles and focus data; these are debug/behavior
  fix paths with no recovered accessor.

## Boundary / intentional guest-memory users

- `shim/src/` Win32 API implementations necessarily translate guest pointers
  and write output structures to guest memory (`user32.c`, `kernel32.c`,
  `d3d7.c`, `dsound.c`, `dinput.c`, `com.c`, `avifil32.c`, render/audio
  backends, etc.). Those are emulator API boundaries, not mod code.
- `shim/src/bench.c` (`unlock_all_missions`) and `shim/src/tick_test.c`
  (`CLOCK_OBJ`, memory watch/snapshot) still read the game's task/profile and
  clock globals directly. They are developer harnesses; converting them would
  need recovered accessors (or removal).
- `runtime/src/main.c`, `capture.c`, `difftest.c`, `native_*.c`, `tick_rate.c`
  and `src_win32_bridge.c`'s host pointer translation (`(uintptr_t)g_mem`) are
  emulator/bridge infrastructure rather than mod logic.

## Verification

- `python3 -m pytest tests/test_toolkit*.py -q -m "not retail"` → 8 passed.
- Full `tests/test_toolkit*.py` retail cases require a built `build/igi1`; the
  five failures in the earlier run were missing-binary `FileNotFoundError`s,
  not assertion failures.
- `python3 tools/igi_verify.py --strict --scope static --base-ref origin/develop`
  was run at the pushed head. The remaining failures are pre-existing branch
  evidence debt (missing golden vectors for `App_MessageBox`,
  `HumanPlayer_Update`, `HumanPlayer_WeaponPlaceRun`,
  `HumanPlayer_WeaponReleaseRun`, and native-evidence gaps from prior
  reversed-mods commits), not raw-memory regressions from this work.

## Full accessor-layer removal (follow-up)

Converted in follow-up commits:

- runtime/src/toolkit.c: overlay position now comes from Human_GetEyePos (recovered native; the first three output doubles are the human world position), while state/body use Human_GetState/Human_IsCrouching.
- runtime/src/toolkit_cheats.c: god-mode reporting now uses Human_GetState/Human_IsDead instead of reading the damage float.
- runtime/src/toolkit_console.c: removed the raw mem.read/mem.write commands and the accessor include.
- runtime/src/igi_fixes.c: save_config() reads the recovered string_LOCAL_config_qsc_005362f4 symbol directly and passes its guest address to the recovered Config_Write symbol.
- Removed the now-unused Guest_HumanPosition, Guest_HumanDamage, Guest_ConfigScriptPath and Guest_ConfigScriptAddress accessors from src/toolkit_guest.[ch].

Verification after the batches:

- python3 -m pytest tests/test_toolkit*.py -q -m 'not retail' -> 8 passed.
- Rebuilt build/igi1 and ran a headless level start: no crash.

Still needing recovered natives / ownership:

- src/toolkit_guest.c cannot be deleted yet because runtime/src/toolkit_menu_game.c (owned by PROJ-84/88) still calls its Guest_Memory and menu-state accessors. The file will be removed once that lane converts its calls.
- runtime/src/diag.c uses Guest_MemoryRead for diagnostic stack and object fields.
- runtime/src/igi_fixes.c uses fix_read_u32/fix_write_u32 for hook state (cutscene window, clock object, mission dump, menu transition).
- runtime/src/src_win32_bridge.c uses guest accessors for import-slot patching and bounce copies.
