# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html) under the rules in
[docs/VERSIONING.md](docs/VERSIONING.md).

The version itself is single-sourced from [VERSION](VERSION); this file never
restates it. Entries cite the pull request that landed the change. Verification
claims are not made here — see the release notes and the ledgers named below.

## [Unreleased] — planned as 0.4.1

### Fixed

- **The HUD scales with the display mode.** The game's HUD layout is its
  640x480 one, so on a 1280x1024 display the health bar, weapon icon, name and
  ammo text were drawn 1:1 and tiny. The `kind = hud` viewer now lays the HUD
  out in the game's own 640x480 design units scaled by min(width/640,
  height/480): the anchors keep the 640x480 layout's 10 px right and 50 px
  bottom margins and every sprite and glyph is drawn that much larger through
  the game's `QVertex_DrawQuadUV` (at 640x480 the game's own `Draw_Sprite` /
  `Text_DrawAlt` path is unchanged). A section names the display mode it runs
  at with `display = <width>x<height>` (left out, the active profile's
  resolution from the game's config). `tests/test_viewer_hud.py` captures
  640x480, 1280x1024 and the 16:9 1280x720 mode and asserts the HUD's drawn
  size and anchors in design units match across them.
- **The viewer says why a model it cannot draw is not drawn.** `005_01_1` is a
  bone-skeleton mesh (mesh header format 1): `Direct3DRender_DrawRigidMesh`
  handles formats 0 and 3 only, and format 1 is drawn by
  `Direct3DRender_DrawBoneMesh` from a `BoneDynCubeObj` carrying the model's
  skeleton, which the viewer does not build. `605_08_1` carries 0 face groups in
  the `location0` container. Both used to capture a cleared frame and say
  nothing; the viewer now logs the mesh format and face-group count of the model
  it loaded and a line naming the blocker. `tests/test_viewer_model.py` asserts
  both lines.
- **The viewer's `width`/`height` no longer resize the renderer.** A 1280x960
  section resized the window to 2560x1920 (the window is opened at twice the
  game mode) and a Retina drawable doubled that to 5120x3840, so the first
  model frame took tens of seconds. The section's size now sizes the capture:
  the game keeps its own display mode (640x480) and the last presented frame is
  resampled from the viewport onto the section's grid.
- **The viewer's golden frame is repinned to the auto-framed scene.** The scene
  camera (elevated 20 degrees, field of view widened to the model's bounding
  radius) and the scene's clear colour change the `mapcomputer` capture, so
  `tests/golden/viewer/mapcomputer.png` was regenerated from a run at this head;
  the type-3 `switch` capture is now a visible shaded surface, asserted by
  `tests/test_viewer_model.py`.

### Added

- **VM Runtime: the runtime is named the VM Runtime and runs in two modes.**
  The runtime formerly called the Game Runtime is the **VM Runtime** in code,
  docs and CLI text (`igi1vm`). It has two modes: `console` (the default — the
  same run with no UI window, logs only: headless, no SDL video and no GL
  context, the same log lines as the game mode) and `game` (the real game
  running with the edited files from the shadow directory in the runtime's
  window). `igi1vm start runtime <section> --mode console|game` is the one
  command (`runtime-game` / `runtime-console` remain as aliases for the command
  word, and `--game` / `--console` alias `--mode`); instance records and `ps`
  report the mode. A section can name its own mode with `mode = console` or
  `mode = game` (the command line's `--mode` wins; `runtime list` prints
  `mode=`). `kind = game` stays the game mode. A capture requested in
  `console` mode is skipped and logged as skipped. Tests cover the CLI mode
  plumbing, the section mode key and the headless playable run.
- **Viewer: the game's own human / player model for a `kind = human` section.**
  The section names a skeleton (bone) model in its container (`asset`,
  `model_dir`, `model_file`), the view (`view = third | first`) and the
  animation item (`anim`, default 2 — the standing pose `HumanPlayer_CreateHandler`
  plays). The viewer loads the model with the game's own loader
  (`Model_SetDir`, `Model_SetAnimDir`, `VirModel_Add`, `ModelFile_Load`,
  `VirModel_Find`), builds the `BoneDynCubeObj` a Human task is built on
  (`BoneDynCubeObj_GetType`, `BoneDynCubeObj_Init_004D9620`,
  `BoneDynCubeObj_SetModel`), poses it with `Human_PlayAnim` +
  `BoneObj_Update` and puts it in the world's dynamic list (`DynCube_ListAdd`),
  so the viewport draws it through the engine's own `Direct3DRender_DrawBoneMesh`.
  `view = third` shows the game's human body (the object
  `HumanPlayer_CreateHandler` builds, bone skeleton type 0) from behind at the
  game's third-person distance (`HumanCamera_ThirdPersonEnter`: 1024, widened to
  fit a larger model's bound); `view = first` shows the game's first-person view
  object (`HumanView_AddToWorld`: model `005_01_1`, bone skeleton type 5)
  attached to the camera at the human's eyes, the position `Human_GetEyePos`
  computes. The character models come from the mission's own container
  (`LEVEL1`) with the animations from the mission's `COMMON/location0`
  container, loaded first. Nothing boots a level; `tests/test_viewer_human.py`
  captures both views and `tests/test_viewer_human_section.py` pins the
  section's keys and the wiring.

- **VM Runtime playable mode (`kind = game`).** A section with `kind = game`
  and `level = 3` boots the real game: the mission goes onto the guest command
  line as the retail `level3` token that `Game_Init` (0x00415B10) parses into
  the mission id with the intro off, so `Game_Start` requests the level and the
  game's own 30 fps loop runs it with its own input (the `config.qvm` bindings)
  and its own HUD. The run requires a shadow directory (`--shadow <dir>` or the
  section's `shadow` key) and refuses before the guest starts without one: the
  game loads the person's edited files from there and its own writes land
  there, never in the install folder. `frames`/`seconds` bound the run, which
  saves the last presented frame, clears the game's loop flag (0x005C8DE8) and
  exits 0; `--level N` overrides the section's mission and `runtime list`
  prints `level=`.
- **VM Runtime: the section `kind` selects the presentation in one place.**
  `runtime/src/viewer_presentation.c` maps the kind to what the run shows:
  `model` is the 3D view with the free camera and no HUD, `human`/`player` the
  3PP/1PP player view, `hud` the HUD view, `sound` the sound alone, `script`
  the section's asset with its script run first, `status`/`message` the status
  message, and `game` the playable mode (the viewer returns to the game's own
  `Game_Start`). `viewer_config()` fills the configuration and every run gate
  reads the selected presentation's flags, so a section cannot draw a HUD it
  did not select; an unknown kind keeps the model view. Tests cover every kind
  (`tests/test_viewer_section_kinds.py`).

- **Runtime native policy: no fakes, mocks or raw guest pokes in the VM Runtime.**
  `tools/check_runtime_natives.py` scans `runtime/`, `shim/` and any viewer/HUD/sound/model
  path for fake/mock/stub/dummy stand-ins, hand-written game functions that already have a
  recovered native in `src/`, hard-coded game layout values and resource paths, raw
  guest-memory pokes, and bare retail addresses where the recovered symbol has a name. Each
  finding names its file, line and rule; `tests/test_runtime_native_policy.py` runs the check
  in the portable pytest suite. Legitimate host plumbing is listed one entry at a time with a
  required reason in `tools/runtime_native_allowlist.json`, and pre-existing violations are
  pinned per file and rule in `tools/runtime_native_debt.txt` (counts may only fall). A lane
  can run the check before pushing with `python3 tools/check_runtime_natives.py --base-ref
  origin/develop`.
- **Viewer: the game's own HUD for a `kind = hud` section.** The section names
  the weapon the way the game does (`weapon = 4`, looked up with
  `WeaponType_Find`, or a model key with `WeaponType_FindByKey` after
  `WeaponType_LoadAll`) plus `ammo`, `mag` and `health`. The weapon's name, icon
  and magazine size come from its own `WeaponType` definition — the
  `weapons_strings_s<id>` language resource when present, else the display name
  `Gun_HudHandler` falls back to, and the STATUSSCREEN sprite it selects by
  weapon id. `StatusScreen_New` creates the game's HUD task (its
  `StatusScreen_Create` loads the STATUSSCREEN sprites and the HUD text grid);
  each frame draws the health bar with `Draw_Sprite` + `QVertex_DrawQuadUV` and
  the weapon name, icon and count with `Text_SetString` + `Text_DrawAlt`, at the
  anchors the game's own HUD handlers compute. The viewer loads the resources a
  level would have loaded (`Config_Apply` for the LANGUAGE alias,
  `ComputerRes_Load` for the HUD font, `WeaponType_LoadAll` for the weapon
  definitions). Editing the section changes the picture;
  `tests/test_viewer_hud.py` captures two value sets and asserts both HUD
  corners draw and both change, and `tests/test_viewer_hud_section.py` pins the
  section's keys and the wiring.
- **Viewer: draw a named model with the game's own loader.** A section with
  `kind = model` and `asset = <name>` draws that model: its `model_dir` /
  `model_file` keys name the resource directory and the `.mtp` container it lives
  in. The viewer loads it through `VirModel_Add` → `ModelFile_Load` →
  `VirModel_Find`, builds a scene of its own (`World_New`, `Camera_Init`,
  `Viewport_New`, a `TerraDraw` task and a `RigidDynCubeObj` holding the model),
  runs `Direct3DRender_InitModels` so the sub-mesh vertex buffers exist, and draws
  it every frame. The scene is `viewer_scene` (auto-framed camera, clear colour,
  directional light, fog off); the display mode comes from the game's own config
  (see below). Verified with
  `mapcomputer` (plain) and `switch` (lightmapped) from
  `LOCAL:MISSIONS/location0/COMMON/location0`: `tests/test_viewer_model.py`
  asserts the loader log lines and that the captured frame carries more than one
  colour. The object keeps its own model-view projection (`object+0xec = 0`) —
  the shared viewport view leaves a small prop such as `108_04_1` empty at any
  eye distance — and the auto-frame clamps its eye distance to 5000, the
  renderer's own draw distance (the level mesh `210_01_1` draws at 6000 and is
  gone at 8000).
- **VM Runtime CLI (`igi1vm`)**: `igi1vm start game <name> [--frames N] [--logs]
  [--capture out.png]` starts the VM Runtime as a detached process recorded under
  `$TMPDIR/igi1vm-runtime/<name>.json`; `ps`, `pause`, `resume`, `stop`, `restart` act on that
  instance from another shell (SIGSTOP/SIGCONT/SIGTERM on POSIX), `--logs` follows the runtime log
  on stdout, and `runtime list` / `--list-viewer` prints the `igi1vm.ini` sections with their
  asset and state. A run names its section (`start game <name>`, `--viewer <name>`) or
  falls back to the `[runtime] active` key; without either the loader reports `no runtime named`.
  `--frames N` bounds the loop so the run exits by itself; `--capture` writes
  PNG (8-bit RGB, resampled to the section's display size so the image is the same on a Retina
  and a 1x display); `help`, `version` and `inspect <file.qvm>` complete the surface, with the
  viewer options also available in the single-process `igi1 <game> --viewer <name>` form.
- **VM Runtime viewer: run a compiled script before the frame loop.** A
  viewer section can name a compiled QVM (`script = LOCAL:scripts/demo.qvm` or
  `--script <file>`): the viewer runs it in the game's script VM after
  `Modules_Open` and the display mode and before its frame loop, then draws the
  section's model/sound/status as usual. The image is read through the game's
  file layer, so a copy in the script shadow directory is the one that runs. A
  script that names a command that would boot a level, start a mission or drive
  the menu flow (`Flow_RequestEvent`, `Game_SetMission`, `MenuManager_*`,
  `LevelFlow_LevelFailed`) is refused and logged before the VM sees it — the
  VM Runtime is a visual runtime and never starts the game.
- **VM Runtime script shadow directory** (`--shadow DIR`, ini `shadow = DIR`, or
  `IGI_SCRIPT_SHADOW`): the shadow folder mirrors the game folder, and when the runtime reads a
  game file — a script image, a model container, any game resource — the copy at the same
  relative path in the shadow directory wins over the install's own copy, so an edited file is
  the one the runtime loads. Writes and deletes go under the shadow directory too, so a
  shadowed run never modifies the game folder. File lookups (`CreateFileA`, `FindFirstFileA`)
  are case-insensitive per path segment and never leave the shadow directory. Each shadowed
  read is logged as `shadow: <game path> -> <shadow path>`.
- **VM Runtime viewer bring-up (`--viewer`)**: a viewer run boots the game but replaces
  `Game_Start` (0x00401000) so the flow screen never starts — `Flow_New`/`Flow_SetRequest`
  are not reached, so there is no intro, menu or level. The bring-up runs the engine's own
  init (`Modules_Open`, which owns the single `Display_Open`), reads the profile
  configuration (as the flow's create handler would), sets the display mode
  (`Game_SetDisplayMode`, which creates the Direct3D device) and then runs a bounded frame
  loop (clear, feature draws, `Display_SwapBuffers`). A `[viewer]` section (or `--runtime
  <section>`) selects what is shown (`model`, `sound`, `message`, `frames`), `--frames`
  bounds the loop and `--capture <file>.png` saves the last frame. No mod gates, no
  recovered-body changes.

### Changed

- **The viewer runs the game's own boot path for its profile and model bound.**
  The viewer now calls `Game_Start`'s own preamble (`AppContext_SetName`,
  `AppContext_SetQvmOnly`) and the game's config loader `Config_Read` on
  `LOCAL:config.qsc` — the first call `Flow_CreateHandler` makes — instead of
  seeding 640x480x16 and a zero DirectDraw driver GUID, so the display mode and
  the language alias come from the game's own config. `viewer_scene` calls the
  recovered `VirModel_GetRadius` instead of re-reading the model header, and the
  sound paths use the game's own `LOCAL:common/sounds` strings from its data
  segment.

## [0.4.0] - 2026-12-27

### Fixed

- **Enemies animate again in live play.** `BoneObj_AnimPositionCB` derived the smooth-key span
  from an unassigned value, so the hermite tangents were scaled by stale data and animated bones
  produced NaN; the span now subtracts the previous key's time, matching retail (#471).
- **The cheat-key sequence no longer crashes on a null dispatch.** Scratch blocks that must
  outlive a recovered call (COM vtables, driver strings, the command line, environment block and
  TIB) now sit above a `scratch_alloc_permanent` floor the scoped release never reclaims, so the
  next scratch temporary no longer zeroes the clipper vtable and the following store dispatches
  through a null slot (#467).
- **Pointers stored into the guest are guest addresses.** Host pointers written into guest slots
  are converted with `igi_guest_addr` across the audited bodies, and five guest-address bodies
  rejected by the bridge were restored while the remaining three were proven (#462, #464, #466).
- **`SoundInst_Push` and `SoundSysMicrophone_Run` handle guest scratch correctly**: the pushed
  node pointer is converted before the guest stores, and the microphone scratch record is scoped
  to the recovered call (#465).
- **`Soldier_EnsureWeapon` dispatches through the guest** for `Task_FindWeapon` and
  `WeaponSlots_Set`, and its source note sits inside the body so the bridge parses the file and
  the native stays active (#469, #474).
- **The five global-link initialisers are guarded** against bridge safety rejection (#468).
- **Float and double arguments to guest trampolines** are forwarded as IEEE bit patterns, so
  live callbacks with floating-point arguments receive the right values (#472).
- **Strict-native boot advances past the command-line parser.** `AppMain_ParseCmdLineArgs`
  (0x0048F360) was refused by the bridge at `safety`/`indirect-call`; its `call dword ptr
  [esp+0x224]` now goes through `igi_call_guest`, the tokenized copy uses
  `src_guest_stack_alloc(512)` at retail's `entry_esp-0x200` address, the seven call sites pass
  guest code addresses, and the dedicated differential test and golden vector cover the six
  matching cases. The strict-native frontier is now `Crt_StringToken` (0x004A5A0C), a CRT
  function outside the C11 native range (#475).

### Changed

- **The live-hybrid 14-level sweep is a required, fail-closed gate leg**: the gate no longer
  passes without a live hybrid run, and a missing result blocks instead of skipping (#496).
- **The portable pytest suite now runs on Windows** as a CI job, alongside the existing Linux
  run (#473).

### Added

- **Human-like live input harness.** Each level is played for up to 90 seconds with WASD
  movement, strafing, right-mouse aim bursts, fire and weapon switches, and crash logs are
  scanned after the run (#461, #463).
- **Automated Unicorn replay of live-state captures** so a recorded live trace can be replayed
  into a deterministic comparison (#470).
- **Catalog activation batch 1**: `Viewport_SetDrawWorld`, `Viewport_SetList` and
  `Graph_ParamsChanged` gain dedicated differential tests, golden vectors and `VERIFIED`
  records, bringing active direct-native C11 functions from 2,862 to 2,866 of 5,724 (#477).

## [0.3.0] - 2026-12-27

The swarm release: **2,862 active direct-native C11 functions** (1,713 at 0.2.0) — 50.0% of the
recovered set — each carrying its own retail record, golden vector and test. Measured counts
for the tagged tree are quoted in the release notes.

### Fixed

- **Live hybrid boot reaches gameplay on every level** (14/14 on the release sweep): the
  trampoline call ABI, guest pointer conversions, `Path_GetExtension`, `ModelLod_Find`,
  `SoundSysMicrophone_Run` and the guest scratch-arena scope were fixed on the way there.
- **Pointer-returning bridge wrappers** convert explicitly and are guarded by a static check,
  with differential tests for the newly activated bodies.

### Notes

- macOS arm64 only, hybrid execution mode. Strict native boot remains **not achieved**
  (`AppMain_ParseCmdLineArgs @ 0x0048F360`, refused at `safety`/`indirect-call`); the gate
  verdict and the measured counts for this tag are quoted in the release notes, not here.

## [0.2.0] - 2026-12-23

Everything below landed on `develop` after `0.0.2-alpha` and is released for the
first time here. Two `MINOR` waves are covered by this one tag: the verification
subsystem (which would have been `0.1.0`) and the gate-hardening, coverage and
native-activation wave (this release). No release was ever cut for the first
wave, so `0.1.0` is skipped rather than reused; see `docs/VERSIONING.md` §4.

**Release scope.** macOS arm64 only. Built on macOS from this commit and
live-tested on macOS (hybrid execution mode, first levels). Cross-platform
support is future work: the Windows/MinGW path builds and runs its suite but is
not live-tested, and native-mode completeness is not claimed by this release.

**Live run (macOS, hybrid).** Levels 1 and 2 were run on this commit with the
harness's generated ini and a scripted `IGI_INPUT` plan. Both reached the loading
screen, created the player and ran physics; level 1 finished with
`src C11 execution summary: 289408018 calls across 1707 active functions
(5724 total compiled)`. The lldb front-end of `scripts/igi_live_run_testing.py`
could not be used on this host — under lldb the runtime logs its config line and
then produces nothing for 30 s with no crash and no lldb error, while the same
binary, ini and level argument run directly — so that step is recorded as
BLOCKED, never as passed.

### Added

- **Strict verification gate** (`tools/igi_verify.py`) with a deterministic
  static scope required in CI and an advisory live differential scope: manifest
  and test-registration validation, committed retail-evidence coverage for every
  verified-manifest entry, a diff-scoped native guard, and the gate's own positive
  and negative self-tests (#40), enforced deterministically in CI/CD (#52) and
  made to see natives activated without a source change (#63).
- **Independent C11 native review ledger** (`docs/c11_native_independent_review.json`)
  with per-function `VERIFIED` / `INSUFFICIENT_EVIDENCE` / `BLOCKED` records,
  findings and fault categories (#42); `fully_verified` is computed from it (#44)
  and the audit is regenerated on every merged tree (#43).
- **Retail executable identity** single-sourced as `RETAIL_US_SHA256` in
  `tools/retail_identity.py` and written into the generated headers, with a guard
  test (#45).
- **Expanded US retail differential coverage**: real-fixture tests for the IGI-RE
  target set, Qvm opcode differentials, and menu/anim/script natives (#43),
  computer-menu natives (#52), script natives with their blocked list (#53), and
  three anim natives (#55).
- **Memory-effect comparison beyond the registered buffers** (#69), and generated
  pointer buffers sized to cover the callee's footprint (#71).
- **Declared non-terminating registry** with one vocabulary and one marker (#80,
  #83), checked against the executable rather than against another document (#84).
- **Ret-mask holds** for bodies that legitimately return nothing (#86), with the
  ABI-void argument made from the call sites rather than from the value (#87).
- **Native activations**: `StatusScreen_GetPortraitNames` (#72), `List_Count`
  (#73), `Human_SetGround` (#74), `TaskNote_Free` (#77), `Human_SetAttached` (#78),
  `PolyList_Delete` (#82), the AppMain/WinMain chain (#23), the `QTaskList` family
  (#57), and the Human/Task wave. The runtime inventory is 1,700 registered natives
  in `docs/C11_NATIVE_TEST_COVERAGE.md` (1,691 at `0.0.2-alpha`).
- **Pointer-rewind sweep**: mechanical `A + -V` → `A - V` rewrite across 117 source
  files with a guard that keeps it from regressing (#75, ad351f644).
- **Activation queue** listing the bridge reason for each remaining blocker (#58),
  and the fixture-mutation rules measured during the sweep (#94).
- **Versioning and release discipline**: `VERSION` as the single source, CMake
  importing it instead of a hardcoded number, `igi1 --version`, this changelog,
  `docs/VERSIONING.md`, `tools/release_check.py` with unit tests, and the
  fail-closed `release` and `version` workflows.

### Changed

- `strict-gate` now runs from the base branch's rules, never from the change under
  review (#66), with one diff base per change set so push and pull-request runs
  cannot disagree (#76).
- A change can no longer excuse the native it activates (#64), and a touched
  activation audit counts as the measurement (#68).
- The committed `src/` must be the generator's own output (#70), backed by a static
  marker check for the generated-source hole plus a documented three-step mutation
  protocol (#92).
- The inactive-native rule now proves a native is inactive instead of demanding
  evidence that cannot exist (#79); a composed stage prefix is accepted as
  emittable so correct stamps are not rejected (#81).
- The live differential checker's rollback region now covers the heap it has to
  undo (#62).
- `QTaskList_Remove` is recovered in the guest-struct idiom (#57), and the
  `List_Count` chain walk it exposed is fixed (#73).
- The two script argument accessors return the callee value, unblocking eight
  natives (#54).
- One non-termination vocabulary replaces the per-document declarations (#83).

### Fixed

- **Return values** that bodies dropped are restored: the five handler setters
  (#85), ret-mask group 1 (#88), group 2 (#90), group 3 part 1 (#95), group 3
  part 2 (#97) and group 4 (#101), where three of five were stubs.
- The bridge rejects a store through a pointer-to-pointer cast into guest memory
  (#67).
- An artifact may not decide its own sufficiency (#86); the mutation activation
  check is recorded on the ten certified records (#98), and the four measured ways
  a second mutation fails to mean anything are documented (#94).
- 116 sweep tests that neither ran a comparison nor named the body they covered
  were rewritten or dropped instead of staying green (#75); six faulting fixtures
  were modelled and each proved with two mutations (#89), with three more (#91),
  three store-style fixtures with sentinel fields (#93), two with readback
  assertions (#96), `Sprite_SetFixed` converted from a byte-level probe (#99), and
  two more modelled (#100).
- Stale evidence corrected: the `Str_ToUpper` activation status and the missing
  `Alias_Clear` record (#47).

### Removed

- The duplicated per-document non-termination declarations, replaced by the single
  declared registry (#83).
- The two non-differential placeholder tests that were counting as evidence for
  the AppMain chain (#23).

## [0.0.2-alpha] - 2026-12-20

Tag `0.0.2-alpha` → d43a120c8; published as a pre-release on 2026-12-20.

### Added

- 1,691 registered active C11 native hooks (was 1,665), each promoted through the
  source-safety/ABI gate with a dedicated Unicorn differential test.

### Changed

- `AGENTS.md` defines the mandatory verification workflow (US retail oracle,
  differential execution, no skip counted as a pass, independent review).
- Project source consistently stated as GPL-2.0-only, matching `LICENSE`;
  igi-recomp's MIT notice and the IGI-RE attribution are preserved.
- Bridge generator: signature parsing fixed after readable rewrites so functions
  stay addressable after regeneration; six catalog-only tests use the honest skip
  guard instead of failing at lookup.

### Fixed

- VirModel model-table record stride corrected from `0x12` to retail's `0x48`
  bytes in `src/virmodel/VirModel_Get.c` and `src/virmodel/VirModel_Add.c`,
  which fixes the hybrid level-load `EXC_BAD_ACCESS` crash (`docs/FIXES.md`).
- Real retail mismatches found and fixed by the differential loop:
  `Profile_GetKeys` and `Config_GetGraphicOptions` profile stride `0x159` →
  `0x564`; missing `NULL` guard in `ComputerLimit_Get`;
  `TextureModifier_Delete` registry list/slot strides;
  `QscGen_WriteOpcode` opcode stride `0x14`; `HumanMonitor_FindTargetNode`
  spare-node check.

## [0.0.1-alpha] - 2026-12-19

Tag `0.0.1-alpha` (annotated) → df832bf45; published as a pre-release on
2026-12-19.

### Added

- First macOS arm64 alpha package: ad-hoc signed `igi1.app` plus the CLI binary,
  on the SDL2/OpenGL/Win32/DirectDraw/DirectSound/COM shim runtime.
- Hybrid C11 + guest-x86 boot, render, input and audio loop with 1,665 active
  natives, 4,059 catalog-only functions and 213 inactive trampolines.
- Strict-native CRT/process anchor host service, so the strict diagnostic reports
  the WinMain game-entry wall rather than CRT init.
- Differential harness: Unicorn retail oracle, `IGI_DIFFTEST` mode, faked-call /
  memory / EAX comparison, coverage ledger and per-function fixtures.
- Throttle-independent native execution inventory with a JSON runtime report.

## Notes on historical tags and unreleased versions

- **`0.0.0`** was the stated starting point, but it was never tagged and never
  released, so it has no section here. History before `0.0.1-alpha` is not
  reconstructed.
- **`v0.1.0-beta.1`** exists only as a local tag on the maintainer's machine,
  pointing at 79869393e (2026-10-16), an upstream `open-igi` commit that is not an
  ancestor of this project's `develop`. It was never pushed to `origin`, has no
  release, and is not part of this project's history. It stays unreleased; the tag
  is not deleted, moved or renamed. Changes are therefore recorded since the last
  released tag, `0.0.2-alpha`.
- **`0.6.0`** was the value hardcoded in `CMakeLists.txt` before the version was
  single-sourced. Nothing consumed it, no tag or release ever carried it, and no
  changelog section substantiated it, so it is retired rather than reconciled; see
  [docs/VERSIONING.md](docs/VERSIONING.md).
- The two historical tags carry no `v` prefix and are left exactly as published.
  New release tags use `vX.Y.Z`.

[Unreleased]: https://github.com/heaven-hm/project-igi-reversed/compare/v0.2.0...develop
[0.2.0]: https://github.com/heaven-hm/project-igi-reversed/compare/0.0.2-alpha...v0.2.0
[0.0.2-alpha]: https://github.com/heaven-hm/project-igi-reversed/compare/0.0.1-alpha...0.0.2-alpha
[0.0.1-alpha]: https://github.com/heaven-hm/project-igi-reversed/releases/tag/0.0.1-alpha
