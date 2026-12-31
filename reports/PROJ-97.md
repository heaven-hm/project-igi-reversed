# PROJ-97 — Reversed Mods v0.5.0 release (macOS arm64 + Windows x86_64)

## Release

**https://github.com/heaven-hm/project-igi-reversed/releases/tag/v0.5.0-mods**

- Tag `v0.5.0-mods` → `f3d7f5a98ee9f4694c8d6ca6b1244bc4349dee84` (`reversed-mods`,
  the `7cff78411` release head plus the Windows portability fixes, the
  `VERSION` 0.5.0 bump, the binary save-state format `900bcff0e` and the overlay
  dialogue draw fix `f3d7f5a98`).
- Title: **v0.5.0 — Reversed Mods**, published (not draft). No images on the page.
- Assets:

| Asset | Size | sha256 |
| --- | --- | --- |
| `igi1-mods-macos-arm64.zip` | 4,669,293 B | `c4d0dba1f4f2f19435ad7124dd9a18418288c3ec6401ab91856516519ac2945a` |
| `igi1-mods-windows-x86_64.zip` | 7,738,704 B | `0a397a1fc925f2c08bac4e0c3a9f58f3bc7a5a05a8d9359020c1da177077ef72` |

Inside the zips: `igi1-mods.app/Contents/MacOS/igi1-bin` sha256
`2606593117b42fd96a6b2b7bc015802bea0a3ecb95faa32f749fda283da38f58`
(13,889,512 B, Mach-O arm64, reports `igi1 0.5.0`; byte-identical to the
pkg6-tested binary) and `igi1.exe` sha256
`c15c0fa9c8dd1f9ba543915eadfc2db5b848e1beea20fb17497625f98b306785`
(19,513,845 B, PE32+ x86-64, imports `SDL2.dll` and `libwinpthread-1.dll`),
both built from `f3d7f5a98` and verified against the build outputs before
upload.

## Windows portability fixes (this cut)

- `runtime/src/main.c` (`eecdc6843`): `is_directory()` calls `stat()` with
  `struct stat` instead of the `_stat` macro, which is `_stat64i32` on MinGW and
  rejected the pointer type.
- `runtime/src/toolkit_menu.c` (`ce12f4c5c`): replaced `strcasestr` (absent on
  MinGW) with a local `strncasecmp` substring helper used by
  `toolkit_menu_find_weapon_id`.

## Release notes (what ships at this head)

- **Reversed Mods page on F8** (MenuManager model, mouse and keyboard): Health,
  Ammo (engine's own unlimited-ammo cheat), Magz, Anaconda Ammo, Slow Motion,
  FPS Limit (30/60/120/240), Weather (Off/Rain/Snow; exclusive, converts the
  level's own `RainEffect`), Jump (metres, stock 27), Speed (metres, stock 1.75),
  Teleport X/Y/Z + Teleport, Weapon / Ammo Amount / Add Weapon, Reset All,
  Debug Overlay, Console, Save Game, Load Game, Resume.
- **Save Game page** (renamed from Experimental): Save State (F5), Load State
  (F6); Load Game restarts the mission through the game's own restart native
  then applies the snapshot so a dead player comes back alive; enemies restore
  their saved AI state; F8 readouts repopulate after a load. Off by default
  (`state = true` under `[toolkit]`).
- **Console on `~`**: help list including `level start <n>`, `level restart`
  alias, `restart`, `level exit`, `exit`, `status`, `reset`, `overlay
  status|dialogue`.
- **Fullscreen by default** with retail CLI tokens (`igi1 level5`,
  `igi1 window level10`); F9 overlay (toggle + Style strip), F12 screenshot.
- Built-in cheats page is not in this head (removed in `62b19ea3a`).
- Save State is a versioned little-endian binary file: magic `IGISTAT2`, format
  version, header text `Reversed Mods Save State`, payload length and checksum;
  default file `savedstate.dat`; legacy text saves fail cleanly.
- Debug Overlay Dialogue style draws only from the HUD draw pass, fixing the
  fatal null dispatch (`00000000` at `00497849`).

## Verification

- Clean configure and build of `ce12f4c5c` for macOS arm64 (AppleClang) and
  Windows x86_64 (MinGW-w64 GCC 16.2.0, SDL2 2.32.10 mingw prefix,
  `-Wl,--allow-multiple-definition` for the existing `Sleep` shim collision).
- `scripts/package-mods.sh` produced both zips; extracted payload hashes match
  the built binaries.
- Clean build of `f3d7f5a98` on macOS arm64 matches the pkg6 binary byte for
  byte; Captain's pkg6 evidence: toolkit pytest 17 passed (one pre-existing
  `test_toolkit_overlay.py` failure also on the branch) and headless level-9
  menu smoke PASS (70 s).
- Windows zip not launch-tested (no Windows host); imports verified with
  `x86_64-w64-mingw32-objdump -p`.

## Notes

- `VERSION` is `0.5.0` (bumped in `8dd6ec981`, CHANGELOG `[0.5.0]` added;
  `release_check.py tree` reports agreement), so the app reports `0.5.0` and
  the bundle `0.5.0-mods`.
- Nothing was changed on `develop`.
