# Project I.G.I Reversed - Preserving old classic I.G.I for modern systems.

![Project I.G.I Reversed](docs/banner.jpg)

**An independent reverse-engineering project for Project I.G.I. — recovering readable C from machine code via Ghidra & Binary Ninja, with a portable runtime for macOS, Linux & Windows.**

[![License: GPL-2.0](https://img.shields.io/badge/License-GPL--2.0-blue.svg)](LICENSE) ![C](https://img.shields.io/badge/C-C-00599C.svg) ![Platform: macOS](https://img.shields.io/badge/macOS-supported-000000.svg) ![Platform: Linux](https://img.shields.io/badge/Linux-supported-2E7D32.svg) ![Platform: Windows](https://img.shields.io/badge/Windows-supported-0078D6.svg) ![Functions](https://img.shields.io/badge/functions-5%2C724-FF6F00.svg) ![Coverage](https://img.shields.io/badge/coverage-95.2%25-43A047.svg) ![Lines of C](https://img.shields.io/badge/C%20lines-305%2C402-6A1B9A.svg) ![Modules](https://img.shields.io/badge/modules-102-1565C0.svg)

---

> [!IMPORTANT]
> 🔐 **You need your own copy of the game.**
> This repository contains **no game assets, no original code, and no game binaries**. To build or run anything you need the US retail v1.0 `IGI.EXE` from your own copy of the game.

---

## Game running on MacOs - 30 FPS with Hybrid mode.

<img src="docs/media/igi-running.jpg" width="640" height="360" alt="Project I.G.I. running on macOS">

<br>

## 📦 Repository Structure

| Component                      | Path                                 | Description                                                              |
|:------------------------------ |:------------------------------------ |:------------------------------------------------------------------------ |
| 📄 **Reconstructed C Catalog** | `src/`                               | 5,724 C files — one per recovered function, fully named & verified     |
| ⚙️ **Portable Runtime**        | `runtime/`, `shim/`, `tools/recomp/` | Builds all C functions, recompiles `IGI.EXE` to C, runs on SDL2/OpenGL |

Both parts target the **US retail v1.0** `IGI.EXE`. ABI-verified functions (1,665 active hooks) execute directly in `build/igi1` on a 4 GiB-aligned guest memory image.

---

## 🎯 Target Binary

|                         |                                                                    |
|:----------------------- |:------------------------------------------------------------------ |
| **Target**              | `IGI.EXE`, US retail v1.0                                          |
| **Architecture**        | PE32, x86 (MSVC 6), image base `0x00400000`                        |
| **Size**                | 1,384,448 bytes                                                    |
| **SHA-256**             | `dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01` |
| **Link timestamp**      | 2000-11-23 19:49:26 UTC                                            |
| **Functions recovered** | **5,724**                                                          |
| **Named functions**     | **5,459** (95.2%)                                                  |
| **Verified names**      | **5,219** (95.6% of named)                                         |
| **Unresolved**          | **275** (4.8%)                                                     |
| **Modules**             | **102**                                                            |
| **Reconstructed C**     | **305,402 lines**                                                  |
| **Runnable build**      | `build/igi1` · `igi1.app` (macOS) · `igi1.exe` (Windows)           |

---

## 🧭 Where This Work Started

Independent research using **Ghidra 12.2** and **Binary Ninja**, started ~2 months before the IGI decomp/recomp projects. All recovered C comes from my own static analysis — not copied from another project.

> [!NOTE]
> **Hybrid approach** — This project runs both the original game code (recompiled x86) and custom C natives simultaneously, enabling future mods and development.

### Lineage

| Project                                                                                                                  | Role                                                             |
|:------------------------------------------------------------------------------------------------------------------------ |:---------------------------------------------------------------- |
| [project-igi-decomp](https://github.com/heaven-hm/project-igi-decomp)                                                    | C++ base — same US retail target, runtime scope                  |
| [project-igi-natives](https://github.com/heaven-hm/project-igi-natives/tree/feature/binaryninja-verified-natives/assets) | Per-address C exports, headers, evidence notes from Binary Ninja |

### Execution Modes

| Mode                 | Behaviour                                           |
|:-------------------- |:--------------------------------------------------- |
| `hybrid` _(default)_ | Native C hooks + guest x86 fallback               |
| `native`             | C hooks only — unregistered functions fail loudly |
| `original`           | Guest x86 only — native hooks bypassed              |

---

## 🧰 Reverse-Engineering Toolchain

Decompilers and disassemblers used while recovering and checking `IGI.EXE`:

| Tool                                                                | Kind                              | Role in this project                                                                          |
|:------------------------------------------------------------------- |:--------------------------------- |:--------------------------------------------------------------------------------------------- |
| **[Ghidra](https://github.com/NationalSecurityAgency/ghidra)** 12.2 | Decompiler / disassembler         | Primary headless decompilation of the 5,724 recovered functions                               |
| **[Binary Ninja](https://www.binary.ninja/)**                       | Decompiler / disassembler         | Second primary decompiler; per-address verified natives and evidence notes                    |
| **[Kuna](https://github.com/Noelo-Lab/kuna)** 1.1023                | Decompiler / disassembler         | Independent spot-check of recovered C against retail instructions (see `docs/EVIDENCE.md` §9) |
| **[Radare2](https://github.com/radareorg/radare2)**                 | Disassembler / binary analysis    | Instruction-level inspection and cross-checking of function boundaries                        |
| **[angr](https://github.com/angr/angr)**                            | Symbolic execution / CFG analysis | Control-flow and reachability analysis to validate recovered function structure               |
| **[Capstone](https://www.capstone-engine.org/)**                    | Disassembler library              | Disassembles x86 in the `tools/recomp/` recompiler at build time                              |

---

## 📊 Status

<!-- status-table:begin (generated by tools/gen_status_table.py; edit that, not this) -->

| Coverage | Functions | Share |
| :------- | --------: | ----: |
| Total recovered | **5,724** | 100% |
| ✅ Active direct-native C | **2,866** | 50.1% |
| 🔄 Recompiled x86 fallback | **2,858** | 49.9% |
| Trampolines generated | **220** | 186 natives exercised |

| Independent review | Records | Share of active |
| :----------------- | ------: | --------------: |
| VERIFIED | **1,253** | 43.7% |
| ENTRY_POINT_BLOCKED | **1** | 0.0% |
| INSUFFICIENT_EVIDENCE | **1,386** | 48.4% |
| BLOCKED | **0** | 0.0% |
| REVIEW_FAILED | **0** | 0.0% |
| NOT_REVIEWED | **0** | 0.0% |



<!-- status-table:end -->

## 🏆 Achievements

- 🏆 **50% of the game is our own C** — 2,866 of 5,724 functions run as recovered C in Hybrid mode; the rest of the original game still runs, recompiled.

---

## 🛠️ What You Need

| Dependency                             | Purpose                      |
|:-------------------------------------- |:---------------------------- |
| US retail v1.0 `IGI.EXE` + game folder | The binary to analyse/run    |
| CMake ≥ 3.20, Ninja, C compiler      | Build system                 |
| Python 3 + `capstone`                  | Recompiler at configure time |
| SDL2 + OpenGL                          | Runtime rendering/input      |
| FFmpeg _(optional)_                    | AVI cutscenes                |

<details>
<summary><b>macOS quick install</b></summary>

```sh
brew install cmake ninja sdl2 ffmpeg pkg-config
pip3 install capstone
```

</details>

---

## 🚀 Running the Game

```sh
cmake -S . -B build -G Ninja -DIGI_EXE=/path/to/IGI/IGI.EXE -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 8
./build/igi1 /path/to/IGI
```

> **Alternatives:** Set `IGI_PATH=/path/to/IGI` or place the game at `gamedata/pc/IGI.exe`.

| OS               | Output                                                                                    |
|:---------------- |:----------------------------------------------------------------------------------------- |
| macOS            | `build/igi1` + `build/igi1.app`                                                           |
| Linux            | `build/igi1`                                                                              |
| Windows (64-bit) | `build/igi1.exe` (or cross-compile via `-DCMAKE_TOOLCHAIN_FILE=cmake/x86_64-mingw.cmake`) |

---

## 🔬 How the Reconstruction Works

| Step | What Happens                                                                                            |
|:----:|:------------------------------------------------------------------------------------------------------- |
| 1    | **Recover functions** — Ghidra 12.2 + Binary Ninja analyse `IGI.EXE`; machine code → readable C         |
| 2    | **Recover names from binary** — Script registrar table at `0x004B8890` provides 120 `(name, ptr)` pairs |
| 3    | **Resolve remaining names** — Placeholder looked up in EU v1.1 reference symbol vocabulary              |
| 4    | **Verify against code** — Candidate adopted only if callee address sets agree (Jaccard ≥ 0.80)          |
| 5    | **Normalise** — Ghidra types → C fixed-width; byte helpers → inline calls; readable identifiers       |

---

## 🔍 Showcase the C Natives

One resident example each for Jones, a vehicle and the AI—the player's animation-done flag, a car's collision filter, and the AI graph's route table—recovered with real names, struct fields and signatures.

Reading the animation-done flag through human -> view -> anim state — `src/human/HumanPlayer_AnimDone.c`:

```c
char HumanPlayer_AnimDone(Human * human2)
{
  const int32_t *human = (const int32_t *)igi_ptr((uintptr_t)(human2));
  int32_t view = human[HUMAN_VIEW_OFFSET / 4];
  int32_t anim = *((const int32_t *)igi_ptr((uintptr_t)(view + ANIM_STATE_OFFSET)));
  uint32_t flags = *((const uint32_t *)igi_ptr((uintptr_t)(anim + ANIM_FLAGS_OFFSET)));

  return (char)((flags & ANIM_DONE_FLAG) != 0);
}
```

A car's collision filter, hiding detection messages that name this car — `src/vehicle/Car_CollFilter.c`:

```c
void Car_CollFilter(Task * task, char * msg)
{
  GuestDetectMsg *message = (GuestDetectMsg *)igi_ptr((uintptr_t)(msg));
  uint32_t taskAddress = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(task))));

  if (message->a == taskAddress || message->b == taskAddress) {
    message->visible = 0;
    return;
  }
  message->visible = 1;
  return;

}
```

Clearing every route in the AI graph to unset (`next = -1`, `dist = -1.0f`) — `src/ai/AIGraph_ClearRoutes.c`:

```c
void AIGraph_ClearRoutes(AIGraph * aiGraph)
{
  GuestAIGraph *self = (GuestAIGraph *)igi_ptr((uintptr_t)(aiGraph));
  int32_t capacity = self->graph.capacity;

  for (int32_t from = 0; from < capacity; from++) {
    for (int32_t to = 0; to < capacity; to++) {
      GuestGraphStep *step = ((GuestGraphStep *)igi_ptr((uintptr_t)(AIGraph_GetRoute(((AIGraph *)igi_ptr((uintptr_t)(self))), from, to))));
      step->next = -1;
      step->dist = -1.0f;
    }
  }
  return;

}
```

Whether an enemy soldier is down — `src/human/Human_IsDead.c`:

```c
uint8_t Human_IsDead(int32_t humanAddress)
{
  const GuestHuman *self = (const GuestHuman *)igi_ptr((uintptr_t)humanAddress);

  return self->dead;
}
```

---

## 🎮 Reversed Mods

Writing the game as C11 natives like this unlocks inbuilt mods, new features and bug fixes — this is the future of the repository.

![Reversed Mods page](docs/reversed-mods-page.png)

![Reversed Mods console](docs/reversed-mods-console.png)

- Health
- Ammo
- Magz
- Slow Motion
- Teleport
- Add Weapon
- Anaconda Ammo fix
- Alarm and Camera on/off
- FPS limit
- Debug Overlay
- Console
- Save Game / Load Game (F5/F6, off by default — set `state = true` under `[toolkit]` in `igi-mods.ini`)

**Mods release `v0.2.0-mods`** — the mods build carries its own version line, separate from the reverse-engineering app ([release notes](https://github.com/heaven-hm/project-igi-reversed/releases/tag/v0.2.0-mods)).

### What's new in 0.2.0

- **Game State submenu** — Save Game and Load Game on a page of their own.
- **Binary save state** — an `IGISTAT2` `.dat` with a "Reversed Mods Save State" header.
- **Alarm and Camera on/off** — menu toggles and console commands (`alarm on|off`, `camera on|off`) that drive the game's own expressions and light path.
- **Debug Overlay Dialogue fix** — the dialogue style draws from the HUD pass only, no more fatal crash.
- **Controls** — mouse and keyboard toggles, jump/speed clamps and out-of-world fall recovery.
- **Safer load** — save/load restores enemy animations without breaking live enemy state.

Try it out on the [`reversed-mods` branch](https://github.com/heaven-hm/project-igi-reversed/tree/reversed-mods) or pick a build from the [mods releases page](https://github.com/heaven-hm/project-igi-reversed/releases).

| Mod Name | Native Used | Functionality |
| --- | --- | --- |
| Health | [PlayerXPHit](src/human/PlayerXPHit.c#L18) | Sets the engine invulnerability flag the recovered damage handlers read |
| Ammo | [HumanPlayer_WeaponPlaceRun](src/human/HumanPlayer_WeaponPlaceRun.c#L18), [HumanPlayer_WeaponReleaseRun](src/human/HumanPlayer_WeaponReleaseRun.c#L18) | Unlimited ammo pool through the engine's own cheat branch |
| Magz | [Gun_FireHandler](src/weapon/Gun_FireHandler.c#L18), [Gun_Reload](src/weapon/Gun_Reload.c#L18) | Unlimited magazines |
| Anaconda Ammo | [WeaponType_Find](src/weapon/WeaponType_Find.c#L31), [Gun_ParamChangedHandler](src/weapon/Gun_ParamChangedHandler.c#L18) | Anaconda draws from the .44 magnum ammo pool |
| Slow Motion | [Timer_GetMs](src/qtask/Timer_GetMs.c#L18) | Scales the elapsed game clock |
| FPS Limit | [FramesSet](src/misc/FramesSet.c#L18) | Sets the frame rate (30 / 60 / 120 / 240) |
| Teleport | [Human_SendPosition](src/human/Human_SendPosition.c#L21) | Moves the player to the chosen X / Y / Z |
| Weapon / Add Weapon | [HumanPlayer_UpdateWeaponInput](src/human/HumanPlayer_UpdateWeaponInput.c#L18) | Grants and equips the selected weapon with its ammo |
| Jump | [HumanPlayer_LoadParameters](src/human/HumanPlayer_LoadParameters.c#L18), [HumanPlayer_UpdateBodyInput](src/human/HumanPlayer_UpdateBodyInput.c#L18) | Sets and clamps the jump height, with out-of-world fall recovery |
| Speed | [HumanPlayer_LoadParameters](src/human/HumanPlayer_LoadParameters.c#L18), [HumanPlayer_UpdateBodyInput](src/human/HumanPlayer_UpdateBodyInput.c#L18) | Sets and clamps the movement speed, with out-of-world fall recovery |
| Weather | [RainEffect_Create](src/fx/RainEffect_Create.c#L18), [Rain_Enable](src/fx/Rain_Enable.c#L18), [Rain_SetFalling](src/fx/Rain_SetFalling.c#L18) | Sets game weather to rain or snow |
| Debug Overlay | [StatusMessageScreen_GetMessage](src/menu/StatusMessageScreen_GetMessage.c#L18), [StatusMessage_Delete](src/menu/StatusMessage_Delete.c#L18) | Draws the live status and dialogue lines from the HUD pass |
| Alarm | [AlarmControl_Run](src/world/AlarmControl_Run.c#L18), [AlarmControl_IsAlarm](src/world/AlarmControl_IsAlarm.c#L19), [AlarmControl_IsLastAlarm](src/world/AlarmControl_IsLastAlarm.c#L19), [AlarmLight_Activate](src/world/AlarmLight_Activate.c#L21), [AlarmLight_Run](src/world/AlarmLight_Run.c#L18), [VarString_HasExpr](src/varstring/VarString_HasExpr.c#L44) | Alarm system on / off |
| Camera | [SCamera_GetDetectInfo](src/scamera/SCamera_GetDetectInfo.c#L18), [SCamera_GetDetectMask](src/scamera/SCamera_GetDetectMask.c#L18), [SCameraLens_Run](src/scameralens/SCameraLens_Run.c#L18), [VarString_HasExpr](src/varstring/VarString_HasExpr.c#L44) | Security cameras on / off |
| Save Game / Load Game | [Game_GetPlayer](src/core/Game_GetPlayer.c#L18), [Human_SetYaw](src/human/Human_SetYaw.c#L18), [Gun_New](src/weapon/Gun_New.c#L18), [AnimCam_SaveState](src/anim/AnimCam_SaveState.c#L18), [AnimCam_LoadState](src/anim/AnimCam_LoadState.c#L18) | Writes and restores the binary snapshot (F5 / F6) |
| Console | [Flow_SetRequest](src/core/Flow_SetRequest.c#L19), [Game_ParseLevelArg](src/core/Game_ParseLevelArg.c#L18) | Command prompt (`~`) whose commands call the natives above |
| Screenshots | — (runtime frame grab) | Saves a PNG of the frame to `screenshots/` (F12) |

These are internal mods: each one lives in the recovered C11 native source of the game itself, so the engine owns the behaviour — the toolkit only sets a flag or calls the recovered native. There are no external hooks and no memory pokes, which is why the enhancements are native to the game.

---

## ⚙️ How the Runtime Works

| Step | What Happens                                                                                              |
|:----:|:--------------------------------------------------------------------------------------------------------- |
| 1    | **Recompile** — `tools/recomp/gen.py` disassembles with Capstone → C against flat 32-bit guest memory     |
| 2    | **Run** — `runtime/` loads the image, executes generated code with x87 handling                           |
| 3    | **Windows boundary** — `shim/` provides kernel32/user32, DDRAW/D3D7→OpenGL, DirectSound, DirectInput, AVI |
| 4    | **Load data** — Reads the game folder from the command line. No data committed.                           |

---

## 🏷️ Naming Policy

| Evidence          | Count | Meaning                                        |
|:----------------- | -----:|:---------------------------------------------- |
| `callgraph`       | 4,458 | Confirmed by call-graph agreement ≥ 0.80       |
| `registrar`       | 120   | Read from the binary's own script registrar    |
| `name-agrees`     | 226   | Matches address-matched reference symbol       |
| `catalog-only`    | 252   | Project name kept, no independent confirmation |
| `callgraph-weak`  | 317   | Adopted with agreement < 0.80                  |
| `address-only`    | 33    | Replaced by address match alone                |
| `crt-export-only` | 1     | Named from the export table                    |
| `none`            | 327   | Unresolved → `unknown/Unresolved_<address>.c`  |

> Names are **never invented**. Weak evidence keeps an address-derived name.

---

## ⚙️ Runtime Configuration

<details>
<summary><b>Click to expand <code>igi.ini</code> reference</b></summary>

```ini
; Loaded from (first match wins):
;   1. --config=PATH or IGI_CONFIG=PATH
;   2. <game folder>/igi.ini
;   3. ./igi.ini
;   4. $IGI_PATH/igi.ini

[execution]
mode = hybrid
; original = guest x86 only
; hybrid   = native C + guest fallback (default)
; native   = native C only (fail loudly on unregistered)

[logging]
enabled = true
level = debug

native_calls = true
native_methods = false
guest_calls = false
dispatch = false
rendering = true
resources = true
memory = true
audio = true

player = false
movement = false
physics = false
collision = false
animation = false
sample_hz = 1
; sample_delay = 5
; log_delay = 10

filter =
```

</details>

---

## 🎬 Game Runtime viewer

A viewer run boots the game without its flow screen: the window, the Direct3D
device and the game's own renderer come up through the engine's own init, and a
bounded frame loop draws what the section names, then exits. No intro, no menu,
no level.

`build/igi1vm` (a copy of `build/igi1`) is the Game Runtime host: it manages
named runtime instances and runs the viewer.

```sh
build/igi1vm start runtime-cli human --frames 30          # open the runtime, 30 frames
build/igi1vm start runtime-cli human --frames 30 --logs   # same, log on stdout
build/igi1vm ps                                           # instances and their state
build/igi1vm pause runtime-cli human                      # SIGSTOP the instance
build/igi1vm resume runtime-cli human                     # SIGCONT
build/igi1vm restart runtime-cli human                    # stop + start again
build/igi1vm stop runtime-cli human                       # stop the instance
build/igi1vm runtime list                                 # what the ini offers (alias --list-viewer)
```

| Command / option | Meaning |
|:-----------------|:--------|
| `start runtime-cli <name>` | Start the named runtime in its own window (default mode) |
| `start runtime-game <name>` | Start it in the game's windowed mode |
| `--mode game\|console` | The runtime's mode: `game` opens its window; `console` is the same run headless (no UI window, logs only) |
| `--frames <n>` | Frame budget; the runtime exits on its own after `n` frames |
| `--logs` (`--logs--info`, `--info`) | Follow the runtime log on stdout until it exits |
| `--capture <file>` | Save the last presented frame (PNG unless the path ends in `.bmp`) |
| `--ini <path>`, `--game-dir <dir>` | The ini / game folder to use |
| `--shadow <dir>` | Script shadow directory: an edited copy of a game file at the same relative path wins over the install's |
| `ps` | List instances: mode, state (running / paused / stopped / exited), pid |
| `pause`, `resume`, `stop`, `restart` | Act on a running instance: `pause runtime-cli human` (SIGSTOP/SIGCONT on POSIX) |
| `runtime list`, `--list-viewer` | List the `igi1vm.ini` sections with their asset and state |
| `help`, `version`, `inspect <file.qvm>` | Usage, version, QVM image header/tables |

A single-process foreground run is also available:

```sh
build/igi1 /path/to/IGI --viewer human --frames 30 --capture out.png
```

### Runtime modes: `game` and `console`

The VM Runtime runs in one of two modes, selected with `--mode game|console`
(or the section's `mode` key; `--mode` wins; the default is `game`):

| Mode | What it does |
|:--|:--|
| `game` | The runtime opens its window (the viewer window for a viewer section, the real game window for `kind = game`) |
| `console` | The same run with no UI window and no GL: headless, printing the same log lines |

`--mode console` sets `IGI_HEADLESS` before SDL starts, so no window is
created; the model, HUD, sound, status, script and playable runs all go
through the same code and log the same `viewer:` and `runtime-game:` lines.
A capture needs a rendered frame, so console mode logs `capture ... skipped`
instead of writing a black image; use `mode = game` with a bounded `--frames`
for a capture run.

Instances are recorded under `$TMPDIR/igi1vm-runtime/<name>.json` with their log
in `<name>.log`, so `ps` and the stop family reach a runtime started from
another shell. `IGI1VM_STATE_DIR` overrides that directory. `--frames` bounds
the run: after the last presented frame the viewer hook returns to the guest's
`Game_Start`, the game tears its window down and the process exits 0.

The `[<name>]` block is read from `--ini`, `IGI1VM_INI`, `<game folder>/igi1vm.ini`
or `./igi1vm.ini`:

```ini
[runtime]
active = human

[human]
kind   = model      ; what the section presents: model | human | player |
                    ; hud | sound | script | status | game
mode   = game       ; game (a window) | console (headless, logs only); default game
asset  = human
capture = out.png
width  = 1280       ; capture size; the game keeps its own display mode and the
height = 960        ; capture is resampled from the viewport to this size
frames = 0          ; 0 = the viewer default (30) or the --frames value
seconds = 0
```

The section's `width`/`height` size the **capture**, not the renderer: resizing
the window to the section size doubled it again (the window opens at twice the
game mode) and on a Retina drawable doubled it once more, so a 1280x960 section
rendered a 5120x3840 drawable and the first frame cost seconds. The game keeps
its own display mode (640x480) and the last presented frame is resampled from
the viewport onto the section's grid.

`Modules_Open` is the only owner of `Display_Open` in the run: the viewer never
calls `Core_Init`/`Engine_Init` afterwards, so the game's own
`Display can only be opened once!` guard cannot fire.

### What `kind` selects

The section's `kind` alone picks the presentation; the keys a section happens
to carry never add a feature the kind did not select. The mapping lives in one
table (`runtime/src/viewer_presentation.c`):

| `kind` | Presentation |
|:--|:--|
| `model` | 3D view of `asset` with the free camera, no HUD |
| `human`, `player` | the player's 3PP/1PP view of `asset`, no HUD |
| `hud` | the HUD view (weapon, ammo, health), no 3D scene |
| `sound` | the section's sound alone, no HUD |
| `script` | the section's asset with its `script` run first, no HUD |
| `status`, `message` | the section's status message, no HUD |
| `game` | playable mode: the viewer steps aside and the game's own `Game_Start` runs |

An unknown or empty kind selects the model view. A `model` section that also
carries `health` or `weapon` keys does not draw a HUD, and a `sound` section
does not load a model: only the row the kind selects is presented. `game` is
the explicit playable mode and is never selected by default.

### Playable mode: `kind = game`

A `kind = game` section is the real game. The section's `level` goes onto the
guest command line as the retail `levelN` token, which `Game_Init`
(0x00415B10) parses into the mission id and turns the intro off, so
`Game_Start` requests the level and the game's own flow loads it: the game's
own 30 fps loop, its own input (the DirectInput bindings from `config.qvm`)
and its own HUD. The viewer's `Game_Start` hook returns 0 for this kind.

```ini
[level3]
kind    = game
level   = 3            ; the mission to play (--level N overrides)
mode    = console      ; game (window) | console (headless, logs only)
capture = play.png
```

```sh
build/igi1vm start runtime-game level3 --shadow ~/IGI-edits --mode console --frames 300 --logs
build/igi1 /path/to/IGI --viewer level3 --shadow ~/IGI-edits --frames 300 --capture play.png
```

The run **needs a shadow directory** (`--shadow <dir>` or the section's
`shadow` key) and refuses before the guest starts without one: the game reads
the person's edited files from there — an edited `WEAPONS/AK47/WEAPON.QVM` is
the one the level loads — and every game write lands there too (see the shadow
section below), so the install folder is never modified.

**A playable run never exits on its own.** The section's `frames`/`seconds`
keys are the viewer sections' budgets and do not bound `kind = game`; the run
ends when its window is closed. Only an explicit `--frames N` on the command
line bounds it (a capture run saves its picture on the last frame, or on the
first presented frame when `--capture` is given without `--frames`), and
`rt_game_frame_tick` (runtime/src/runtime_game.c) then clears the game's loop
flag (`gRunning`, 0x005C8DE8) and the process exits 0. In `console` mode there
is no window to close: bound the run with `--frames N` or stop the process.

### Script shadow directory: an edited file wins

A runtime can read a shadow directory that mirrors the game folder. When the
game asks for a file — a script image (`MISSION.QVM`, `config.qvm`), a model
container, any game resource — the copy at the same relative path in the shadow
directory is read instead of the install's copy:

```sh
mkdir -p ~/IGI-edits/MISSIONS/location0/LEVEL3
cp ~/Downloads/IGI/MISSIONS/location0/LEVEL3/MISSION.QVM ~/IGI-edits/MISSIONS/location0/LEVEL3/
# edit ~/IGI-edits/scripts/demo.qvm (e.g. decompile, edit, recompile)
build/igi1vm start runtime-cli demo --shadow ~/IGI-edits --logs
build/igi1 /path/to/IGI --viewer mapcomputer --shadow ~/IGI-edits --frames 2 --capture out.bmp
```

- The option is `--shadow <dir>`; in `igi1vm.ini` a section can carry
  `shadow = <dir>` (relative paths there resolve against the game folder), and
  `[runtime] shadow = <dir>` is the default for every section. The environment
  variable `IGI_SCRIPT_SHADOW` (alias `IGI_SHADOW`) is the fallback. `--shadow`
  wins over the ini.
- Every read is looked up case-insensitively per path segment, so a Windows-cased
  game path matches an edited copy on a case-sensitive file system.
- Writes go under the shadow directory too (parent folders created on demand,
  an update copies the install's file in first), and deletes only touch the
  shadow copy — a shadowed run never modifies the game folder.
- Each shadowed read is logged: `shadow: C:\IGI\MISSIONS\...\mission.qvm -> /path/to/shadow/MISSIONS/.../mission.qvm`.
- Directory scans (`FindFirstFileA`) list the shadow directory's entries first,
  so a shadowed file's size and modification time are the edited copy's (the
  game's own script timestamp check then sees the edit).
- The shadow directory must exist; a path that does not is a configuration error
  at start-up.

### Running a script in the viewer

A viewer section can name a compiled script. The viewer runs it in the game's
own script VM after `Modules_Open` and the display mode, before its frame loop,
then draws the rest of the section as usual (model, sound, status message):

```ini
[scripted]
kind       = model
asset      = mapcomputer
model_dir  = LOCAL:MISSIONS/location0/COMMON/
model_file = location0
script     = LOCAL:scripts/demo.qvm
frames     = 2
```

```sh
build/igi1vm start runtime-cli scripted --shadow ~/IGI-edits --logs
build/igi1 /path/to/IGI --viewer scripted --shadow ~/IGI-edits --frames 2 --capture out.bmp
```

`script` (or `--script <path>`) is the compiled `.qvm` image, written the way
the game writes its own resource names (`LOCAL:` + the path under the game
folder). It is read through the game's file layer, so with a shadow directory
the edited copy is the one that runs.

The Game Runtime is a visual runtime: it shows the changed thing and never
boots a level, starts a mission or opens the menu flow. A script that would is
refused before the VM runs it — the image's identifier table is checked for the
flow commands (`Flow_RequestEvent`, `Game_SetMission`, `MenuManager_*`,
`LevelFlow_LevelFailed`) and a match is logged as
`viewer: script '<path>' refused - it calls <command>, and the Game Runtime
never boots a level or the menu flow`. The viewer then proceeds with its asset.

### Drawing a model: the model asset fields

A model is loaded through the game's own loader: the name is registered with
`VirModel_Add`, its `.mtp` container is read by `ModelFile_Load`, and
`VirModel_Find` returns the record the renderer draws in a viewport of its own
(`World_New`, `Camera_Init`, `Viewport_New`, a `TerraDraw` task and a
`RigidDynCubeObj` holding the model). The container the name lives in is the
section's `model_dir` and `model_file` keys:

```ini
[mapcomputer]
kind       = model
asset      = mapcomputer
model_dir  = LOCAL:MISSIONS/location0/COMMON/
model_file = location0
capture    = out.bmp
```

```sh
build/igi1 /path/to/IGI --viewer mapcomputer --ini igi1vm.ini --frames 2 --capture out.bmp
```

The scene (world, camera, viewport, terra draw task, clear colour and the
directional light) is `runtime/src/viewer_scene.c`; its `camera_pos`,
`camera_target`, `auto_frame`, `camera_fov`, `clear_color`, `light_dir`,
`light_color` and `light` keys go in the same section. `mapcomputer` and the
lightmapped `switch` from the `location0` container both draw.

### Drawing the HUD: the hud section fields

A section with `kind = hud` shows the game's own HUD for the values a player
watches, so editing the section changes the picture:

```ini
[hud]
kind   = hud
weapon = 4            ; the game's weapon id (WeaponType_Find) or its model key
ammo   = 30           ; magazine count (0 = the weapon's own clip size)
mag    = 120          ; reserve rounds (0 = the count alone)
health = 55           ; health percent
capture =
width  = 640
height = 480
frames = 3
```

`weapon` names the weapon the way the game does: a numeric value is looked up
with `WeaponType_Find`, anything else with `WeaponType_FindByKey` (the model
key, e.g. `108_01_1`), after `WeaponType_LoadAll` has read the weapon
definitions. Everything the HUD shows about the weapon is that definition's own
data: the name (the `weapons_strings_s<id>` language resource when the
resource holds it, else the definition's display name — `Gun_HudHandler`'s
fallback, so id 4 reads "M16 A2"), the STATUSSCREEN icon `Gun_HudHandler`
selects from the weapon id, and the magazine size (`clipSize`).

The HUD is the game's own: `StatusScreen_New` creates the HUD task and its
`StatusScreen_Create` loads the STATUSSCREEN sprites (the power bar, every
weapon icon) and the HUD text grid. Each frame draws the health bar with
`Draw_Sprite` + `QVertex_DrawQuadUV` (the two calls `Human_RenderHandler` makes)
and the weapon name, icon and ammo count with `Text_SetString` + `Text_DrawAlt`
+ `Game_DataSymbolLoad` at the anchors `Gun_HudHandler` / `Gun_DrawAmmoCount`
compute. The resources a level would already have loaded are loaded by the
viewer first: `Config_Apply` (the LANGUAGE alias), `ComputerRes_Load` (the HUD
font) and `WeaponType_LoadAll` (the weapon definitions).

The game's own HUD entry points (`StatusScreen_Draw`, `Human_RenderHandler`,
`Gun_HudHandler`) need the level's Game object and a Gun task the world
creates, which a viewer run never makes, so the viewer drives the same HUD
object's drawing natives directly. No host overlay is involved.

### Showing a human / player model: the human section fields

A section with `kind = human` shows a character model the way the game draws a
human — in first person or third person:

```ini
[human]
kind       = human
asset      = 000_01_1               ; the skeleton model's name in its container
model_dir  = LOCAL:MISSIONS/location0/LEVEL1/
model_file = LEVEL1
view       = third                  ; third (default) | first
anim       = 2                      ; the animation item (2 = the standing pose)
capture    =
width      = 1280
height     = 960
frames     = 30
```

The model is loaded with the game's own loader (`Model_SetDir`,
`Model_SetAnimDir`, `VirModel_Add`, `ModelFile_Load`, `VirModel_Find`). A human
model is a skeleton (bone) mesh (mesh format 1), so the object that carries it
is the `BoneDynCubeObj` the game's Human task is built on:
`BoneDynCubeObj_Init` gives it the `BoneObj` (skeleton + animation tracks), the
model, an identity world matrix and the model's bound radius;
`BoneDynCubeObj_SetModel` sets the model; `Human_PlayAnim` plays the animation
item the game starts a human with (`HumanPlayer_CreateHandler` plays item 2);
`BoneObj_Update` poses the skeleton each frame; and `DynCube_ListAdd` puts the
object in the world's dynamic list, so the viewport's draw handler reaches the
BoneDynCubeObj type's draw function and the engine's own
`Direct3DRender_DrawBoneMesh`.

`view` picks the game's camera:

- `third` — the game's human body: the object `HumanPlayer_CreateHandler`
  builds (bone skeleton type 0) seen from behind, at the distance the game's
  own third-person camera keeps (`HumanCamera_ThirdPersonEnter` sets
  `dist = 1024`; a model whose bound is larger is framed at 1.15 radii)
- `first` — the game's first-person view object (`HumanView_AddToWorld`: model
  `005_01_1` on bone skeleton type 5) attached to the camera at the human's
  eyes — the eye position `Human_GetEyePos` computes, the model's origin plus
  its standing eye offset — looking along the facing

The character models of the mission data live in its own container (`LEVEL1`),
and the bone animations in the mission's `COMMON/location0` container, which
the viewer loads first: the level start loads it before the level's container,
and its BANM chunk names exactly the animation files this install carries (the
top-level `COMMON` container asks for every animation `000`..`021`, which the
install does not have). The models stand +Z up and face +Y. The section never
boots a level: the game's `Human` task would bring the HUD, the weapon slots, the
human camera and a `Game` object with it, so the viewer builds the same object
and drives the same loader, animation and draw natives directly.

---

## 🏗️ Building

### macOS (one-shot script)

```sh
./build_igi.sh /path/to/IGI
./build_igi.sh /path/to/IGI --build-only   # build without launching
```

> Requires US retail v1.0 `IGI.EXE`. Currently macOS only.

### All platforms (CMake)

```sh
cmake -S . -B build -G Ninja -DIGI_EXE=/path/to/IGI/IGI.EXE -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 8
```

### Checks & Tests

```sh
tools/check_compile.sh                        # C syntax check (all functions)
python3 tools/verify_sources.py               # Catalog consistency
python3 tools/release_check.py tree           # VERSION / CHANGELOG / CMake agree
cmake --build build --target check            # CMake consistency target
cmake --build build --target difftest         # Differential + live boot test (full suite; ~16 min on an 8 GB Apple-silicon Mac)
```

### Versioning & Releases

The port version is single-sourced from [VERSION](VERSION) and is reported by
`build/igi1 --version`. Changes are recorded in [CHANGELOG.md](CHANGELOG.md); the
version scheme, the release criterion and the release procedure are defined in
[docs/VERSIONING.md](docs/VERSIONING.md). A release is published only by the
fail-closed `release` workflow, after the full suite and the strict verification
gate pass on the release commit.

---

## 📁 Coverage by Module

| Module    | Files | Verified | Lines  |
|:--------- | -----:| --------:| ------:|
| `human`   | 666   | 526      | 35,911 |
| `menu`    | 505   | 439      | 23,422 |
| `core`    | 370   | 337      | 14,907 |
| `misc`    | 334   | 298      | 19,000 |
| `unknown` | 322   | 5        | 14,692 |
| `anim`    | 262   | 230      | 18,920 |
| `fx`      | 253   | 238      | 16,065 |
| `script`  | 247   | 235      | 11,424 |
| `render`  | 246   | 234      | 13,063 |
| `ai`      | 244   | 223      | 12,185 |

→ Full table: [docs/MODULES.md](docs/MODULES.md)

---

## 🪟 Platform Boundary

The executable **imports** (not contains): `KERNEL32`, `USER32`, `GDI32`, `DDRAW`, `DINPUT`, `DSOUND`, `OLE32`, `AVIFIL32`, `WINMM`.

- `src/win32.h` — C declarations for the boundary (no `windows.h` needed)
- `shim/` — portable implementations on C + SDL (no Microsoft code copied)

---

## 🇺🇸 Which Build This Is

| Evidence                      | Detail                                           |
|:----------------------------- |:------------------------------------------------ |
| `LANGUAGE/USA/README.TXT`     | `Version 1.0 / 02/11/2000`                       |
| `LANGUAGE/USA/menusystem.res` | Menu entry: **"Play I'm Going In"** (US wording) |
| Link date                     | 2000-11-23 (two days before EU v1.1)             |

> 95%+ of code addresses coincide with EU v1.1 → shared name vocabulary is possible.

### US v1.0 vs EU v1.1

| Property                            | US v1.0 _(this tree)_ | EU v1.1            |
|:----------------------------------- |:--------------------- |:------------------ |
| SHA-256                             | `dea34892…915a01`     | `ae93669a…6c3289`  |
| Build date                          | 2000-11-23            | 2000-11-24         |
| Menu wording                        | _Play I'm Going In_   | _Play Project IGI_ |
| Function entries                    | 5,734                 | 7,068              |
| Shared addressed functions          | 5,387                 | 5,387              |
| Identical names at shared addresses | 5,129                 | 5,129              |
| Script registrar pairs              | 120 (116 agree)       | 120                |

---

## ⚠️ Status & Limitations

| Area                      | Note                                                                      |
|:------------------------- |:------------------------------------------------------------------------- |
| 275 unnamed functions     | Mostly CRT internals → `unknown/Unresolved_<address>.c`                   |
| 240 weaker-evidence names | `callgraph-weak`, `catalog-only`, `address-only` in `symbols/symbols.tsv` |
| Approximate types         | Ghidra-inferred; structures as byte offsets; x87 as `long double`         |
| Mixed execution           | 1,665 native C + 4,059 recompiled x86, trampolining via `guest_call`    |
| Runtime is a port         | Follows igi-recomp; SDL2/OpenGL; no Win32 API implementation              |
| Verified                  | All 1,665 active functions + headless boot differentially tested          |

---

## ⚖️ Legal

|                       |                                                                           |
|:--------------------- |:------------------------------------------------------------------------- |
| 🔒 **No game assets** | Only reconstructed source, runtime, tools, docs                           |
| 🎮 **Your own copy**  | No game files provided or linked                                          |
| 🚫 **Not affiliated** | Not endorsed by Innerloop Studios, Eidos, or any current owner            |
| 📜 **Third-party**    | Runtime/shim/recompiler from igi-recomp (MIT); project source is GPL-2.0+ |

---

## 💜 Acknowledgements

| Project                                                                                                                                                                                                                                                                                                               | Contribution                                                               |
|:--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |:-------------------------------------------------------------------------- |
| [heaven-hm/project-igi-decomp](https://github.com/heaven-hm/project-igi-decomp)                                                                                                                                                                                                                                       | Base, natives, signatures, verified research                               |
| [HenryKun55/igi-recomp](https://github.com/HenryKun55/igi-recomp)                                                                                                                                                                                                                                                     | Portable runtime, SDL/OpenGL shims, x86→C recompiler                       |
| [neonixmoddingteam/IGI-RE](https://github.com/neonixmoddingteam/IGI-RE)                                                                                                                                                                                                                                               | Reference function names only                                              |
| [Ghidra](https://github.com/NationalSecurityAgency/ghidra), [Binary Ninja](https://www.binary.ninja/), [Kuna](https://github.com/Noelo-Lab/kuna), [Radare2](https://github.com/radareorg/radare2), [angr](https://github.com/angr/angr), [Capstone](https://www.capstone-engine.org/), [SDL](https://www.libsdl.org/) | Decompilers, disassemblers, analysis and runtime tools this work stands on |

---

## 📄 License

**GPL-2.0-or-later** — covers this project's source and tools only; grants no right in the game.

---

## 🤖 AI Disclosure

AI coding tools were used in developing, debugging, and testing. The evidence policy is in [docs/EVIDENCE.md](docs/EVIDENCE.md): _the binary decides names and structure; every runtime claim stays unverified until captured._

---
