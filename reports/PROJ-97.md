# PROJ-97 — Reversed Mods v0.5.0 release (macOS arm64 + Windows x86_64)

## Release

**https://github.com/heaven-hm/project-igi-reversed/releases/tag/v0.5.0-mods**

- Tag `v0.5.0-mods` → `ce12f4c5c432eafa7130d9c078ebd9928b9e4369` (`reversed-mods`,
  the `7cff78411` release head plus the MinGW `strcasestr` portability fix).
- Title: **v0.5.0 — Reversed Mods**, published (not draft). No images on the page.
- Assets:

| Asset | Size | sha256 |
| --- | --- | --- |
| `igi1-mods-macos-arm64.zip` | 4,667,013 B | `16609bf788e0627dac3b1092af827fdcf547905eea3b146cdbbe3a8a2c6e694d` |
| `igi1-mods-windows-x86_64.zip` | 7,739,085 B | `ed3696b92adc53cf7d3fc20c3c98f4c41308ee3e7ed85a59411a1c438fa4d500` |

Inside the zips: `igi1-mods.app/Contents/MacOS/igi1-bin` sha256
`51ff52c0d6f1846e42c0bebc8858b011b0f9f8d5a3c77eb8432898aa835f0c4d`
(13,872,968 B, Mach-O arm64) and `igi1.exe` sha256
`967e6c83d2b157abdeefeefa89436c4da62ce160cce4c18d8e6570a2d842075b`
(19,516,429 B, PE32+ x86-64, imports `SDL2.dll` and `libwinpthread-1.dll`),
both built from `ce12f4c5c` and verified against the build outputs before upload.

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

## Verification

- Clean configure and build of `ce12f4c5c` for macOS arm64 (AppleClang) and
  Windows x86_64 (MinGW-w64 GCC 16.2.0, SDL2 2.32.10 mingw prefix,
  `-Wl,--allow-multiple-definition` for the existing `Sleep` shim collision).
- `scripts/package-mods.sh` produced both zips; extracted payload hashes match
  the built binaries.
- Captain's clean-build evidence at `7cff78411`: toolkit pytest 9 passed and a
  headless level-9 menu smoke PASS (70 s). The only delta to `ce12f4c5c` is the
  `strcasestr` portability fix in `runtime/src/toolkit_menu.c`.
- Windows zip not launch-tested (no Windows host); imports verified with
  `x86_64-w64-mingw32-objdump -p`.

## Notes

- `VERSION` still reads `0.4.0`, so the app reports `0.4.0-mods` under the
  `v0.5.0-mods` tag.
- Nothing was changed on `develop`.
