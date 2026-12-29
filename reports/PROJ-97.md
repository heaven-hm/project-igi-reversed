# PROJ-97 — Windows gate link fix and Reversed Mods v0.5.0 release

## Release

**https://github.com/heaven-hm/project-igi-reversed/releases/tag/v0.5.0-mods**

- Tag `v0.5.0-mods` → `87f4abe24538b54657a8117d873cae0bb4e868e4` (`reversed-mods`).
- Title: **v0.5.0 — Reversed Mods**.
- Assets:

| Asset | Size | sha256 |
| --- | --- | --- |
| `igi1-mods-macos-arm64.zip` | 4,625,587 B | `e31789c3edcd71bcbf4174e676e31c7f6c9bf4c1ab2dbd07743b9d4a3d56dcf0` |
| `igi1-mods-windows-x86_64.zip` | 7,689,430 B | `afc506ebe0015336aa018f03804812994b24e4e78b6449b91c20fc0b37842803` |
| `root-page-240f49a9e.png` | 667,948 B | live F8 Reversed Mods page |
| `overlay-page-240f49a9e.png` | 423,037 B | live Debug Overlay page |

The release notes list the in-game mods (god mode, unlimited ammo, slow motion,
teleport, weapon spawner), the MenuManager page on F8, the `~` console, the
debug overlay, message boxes, and the live screenshots, and state that the mods
are built in the recovered C11 natives, tested on macOS arm64, and that the
Windows zip is built but not launch-tested.

## Windows link fix

At the pre-fix head `92b73a092`, `cmake --build build-windows --target igi1`
failed with:

```
toolkit_console.c.obj: relocation truncated to fit: IMAGE_REL_AMD64_REL32 against undefined symbol `toolkit_cheat_god_enabled'
toolkit_menu.c.obj:    relocation truncated to fit: IMAGE_REL_AMD64_REL32 against undefined symbol `toolkit_cheat_god_enabled'
```

Cause: `src/igi.h` declared the `toolkit_cheat_*` gates `__attribute__((weak))`
so a harness without the runtime reads them as absent; MinGW's PE linker cannot
bind a weak-undefined call to the runtime's strong definition in
`runtime/src/toolkit_cheats.c`.

Fix (commit `6933e9d28`, `src/igi.h`): on `_WIN32` the gates are declared
strong (`IGI_GATE_WEAK` empty) and the presence test collapses
(`IGI_GATE_PRESENT(gate)` expands to `1`, so no `-Waddress` warnings); the
ELF/Mach-O weak fallback is unchanged, so a body-only harness still sees the
gate as off. Every `igi1` link carries `runtime/src/toolkit_cheats.c`.

Also landed on the branch: `87f4abe24` documents the `warn` / `error` message
box commands in the README written by `scripts/package-mods.sh`.

## Builds at the release head (`87f4abe24`)

Clean configure per target (bridge rewrote `src/` per target, restored after):

- Windows x86_64: MinGW-w64 GCC 16.2.0, `cmake/x86_64-mingw.cmake`, SDL2 2.32.10
  mingw prefix, `-DCMAKE_EXE_LINKER_FLAGS=-Wl,--allow-multiple-definition`
  (the pre-existing `Sleep` shim collision), **no weak-symbol workaround**.
  `build-windows/igi1.exe`: PE32+ GUI x86-64, 19,398,978 B, sha256
  `3b8da794f6b4982bf74e4378564d4aacf674d4cd76e0268927ef60c8579afeef`;
  imports `SDL2.dll`, `libwinpthread-1.dll` (plus CRT/OpenGL/kernel32).
- macOS arm64: AppleClang, `build/igi1`, 13,772,984 B, sha256
  `8dd12daa096df60e703950e67e6021a0402ead1282971581f6f736cef1076b2e`,
  reports `igi1 0.4.0`.

Packaging: `scripts/package-mods.sh --macos-binary build/igi1 --windows-binary
build-windows/igi1.exe --sdl2-dll <SDL2 2.32.10 mingw>/bin/SDL2.dll
--pthread-dll <mingw-w64 14.0.0_3 x86_64>/bin/libwinpthread-1.dll --out
~/Downloads/IGI`.

## Verification

- `cmake --build build-windows --target igi1` → links, exit 0.
- `x86_64-w64-mingw32-objdump -p build-windows/igi1.exe` → PE32+ x86-64 GUI,
  imports `SDL2.dll` and `libwinpthread-1.dll`.
- `python3 -m pytest tests/test_toolkit_cheats.py tests/test_toolkit_mods.py
  tests/test_toolkit_message.py tests/test_toolkit_menu.py
  tests/test_mods_feature_coverage.py -q` → **12 passed** (ELF weak path
  intact).
- The Windows zip was not launch-tested (no Windows host); the macOS app was
  not re-launched in this thread — the live menu/overlay evidence is the
  `240f49a9e` run attached to the release.

## Notes

- `VERSION` still reads `0.4.0`, so the packaged app/bundle version is
  `0.4.0-mods` while the release tag is `v0.5.0-mods` (same as the earlier
  PROJ-89 cut). Bumping `VERSION` was not in this brief.
- The `reversed-mods` branch was moving during this work; the tag pins
  `87f4abe24` and a rebuild is needed for any later commit.
- The earlier PROJ-89 cut (tag on `92b73a092`, Windows exe linked with a
  `-Wl,--defsym` bridge) was replaced by this build.
