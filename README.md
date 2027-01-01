# Project I.G.I Reversed - Preserving old classic I.G.I for modern systems.

![Project I.G.I Reversed](docs/banner.jpg)

**An independent reverse-engineering project for Project I.G.I. — recovering readable C from machine code via Ghidra & Binary Ninja, with a portable runtime for macOS, Linux & Windows.**

[![License: GPL-2.0](https://img.shields.io/badge/License-GPL--2.0-blue.svg)](LICENSE) ![C11](https://img.shields.io/badge/C-C11-00599C.svg) ![Platform: macOS](https://img.shields.io/badge/macOS-supported-000000.svg) ![Platform: Linux](https://img.shields.io/badge/Linux-supported-2E7D32.svg) ![Platform: Windows](https://img.shields.io/badge/Windows-supported-0078D6.svg) ![Functions](https://img.shields.io/badge/functions-5%2C724-FF6F00.svg) ![Coverage](https://img.shields.io/badge/coverage-95.2%25-43A047.svg) ![Lines of C](https://img.shields.io/badge/C%20lines-305%2C402-6A1B9A.svg) ![Modules](https://img.shields.io/badge/modules-102-1565C0.svg)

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
| 📄 **Reconstructed C Catalog** | `src/`                               | 5,724 C11 files — one per recovered function, fully named & verified     |
| ⚙️ **Portable Runtime**        | `runtime/`, `shim/`, `tools/recomp/` | Builds all C11 functions, recompiles `IGI.EXE` to C, runs on SDL2/OpenGL |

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
> **Hybrid approach** — This project runs both the original game code (recompiled x86) and custom C11 natives simultaneously, enabling future mods and development.

### Lineage

| Project                                                                                                                  | Role                                                             |
|:------------------------------------------------------------------------------------------------------------------------ |:---------------------------------------------------------------- |
| [project-igi-decomp](https://github.com/heaven-hm/project-igi-decomp)                                                    | C++ base — same US retail target, runtime scope                  |
| [project-igi-natives](https://github.com/heaven-hm/project-igi-natives/tree/feature/binaryninja-verified-natives/assets) | Per-address C exports, headers, evidence notes from Binary Ninja |

### Execution Modes

| Mode                 | Behaviour                                           |
|:-------------------- |:--------------------------------------------------- |
| `hybrid` _(default)_ | Native C11 hooks + guest x86 fallback               |
| `native`             | C11 hooks only — unregistered functions fail loudly |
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
| C11 source compiled | **5,724** | 100% |
| ✅ Active direct-native C11 | **2,866** | 50.1% |
| 🔄 Recompiled x86 fallback | **2,858** | 49.9% |
| Trampolines generated | **220** | 186 natives exercised |

| Independent review | Records | Share of active |
| :----------------- | ------: | --------------: |
| VERIFIED | **1,243** | 43.4% |
| ENTRY_POINT_BLOCKED | **1** | 0.0% |
| INSUFFICIENT_EVIDENCE | **1,391** | 48.5% |
| BLOCKED | **0** | 0.0% |
| REVIEW_FAILED | **0** | 0.0% |
| NOT_REVIEWED | **0** | 0.0% |

*Counts read from the dispatch totals re-measured at `develop 17ba657b9 + catalog-activation-batch1` and the review ledger's records; commit `1ada03a03`, 2026-12-30. Generated, not typed: a hand-maintained count is how this table said 1,665 while the build carried 1,710.*

<!-- status-table:end -->

> The active C11 count reflects direct-native execution, not merely file presence.

---

## 🛠️ What You Need

| Dependency                             | Purpose                      |
|:-------------------------------------- |:---------------------------- |
| US retail v1.0 `IGI.EXE` + game folder | The binary to analyse/run    |
| CMake ≥ 3.20, Ninja, C11 compiler      | Build system                 |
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
| 5    | **Normalise** — Ghidra types → C11 fixed-width; byte helpers → inline calls; readable identifiers       |

---

## 🔍 Showcase the C Natives

One resident example each for Jones, a vehicle and the AI—the player's animation-done flag, a car's collision filter, and the AI graph's route table—recovered with real names, struct fields and signatures.

Reading the animation-done flag through human -> view -> anim state — `src/human/HumanPlayer_AnimDone.c`:

```c
#define HUMAN_VIEW_OFFSET 0x4EC
#define ANIM_STATE_OFFSET 0x70
#define ANIM_FLAGS_OFFSET 4
#define ANIM_DONE_FLAG 0x100u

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
  rt_native_method_enter(0x00509340u, "AIGraph_ClearRoutes", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(aiGraph)));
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

Inbuilt mods written as C natives — open the Reversed Mods page with **F8**.

![Reversed Mods page](docs/reversed-mods-page.png)

![Reversed Mods console](docs/reversed-mods-console.png)

| Mod Name | Native Used | Functionality |
| --- | --- | --- |
| Health | [PlayerXPHit](src/human/PlayerXPHit.c#L18) | Sets the engine invulnerability flag so damage handlers skip damage |
| Ammo | [HumanPlayer_SetUnlimitedAmmo](src/human/HumanPlayer_SetUnlimitedAmmo.c#L18) | Turns on the retail unlimited-ammo cheat flag |
| Magz | [HumanPlayer_UpdateWeaponInput](src/human/HumanPlayer_UpdateWeaponInput.c#L18), [Gun_Reload](src/weapon/Gun_Reload.c#L18) | Keeps the loaded magazine full and refills it without reserve |
| Anaconda Ammo | [WeaponType_Find](src/weapon/WeaponType_Find.c#L31) | Points the Colt Anaconda at the .44 magnum ammo pool |
| Slow Motion | [Timer_GetMs](src/qtask/Timer_GetMs.c#L18) | Scales the elapsed tick time through the toolkit clamp |
| FPS Limit | [FramesSet](src/misc/FramesSet.c#L18) | Sets the game's frame rate (30/60/120/240) |
| Teleport | [Human_SendPosition](src/human/Human_SendPosition.c#L21) | Writes the armed target position into the player |
| Weapon/Add Weapon | [HumanPlayer_UpdateWeaponInput](src/human/HumanPlayer_UpdateWeaponInput.c#L18) | Grants a weapon and ammo through the game's own pickup path |
| Jump | [HumanPlayer_UpdateBodyInput](src/human/HumanPlayer_UpdateBodyInput.c#L18) | Applies the jump override captured when the player parameters load |
| Speed | [HumanPlayer_UpdateBodyInput](src/human/HumanPlayer_UpdateBodyInput.c#L18) | Applies the move-speed override captured when the player parameters load |
| Weather | [RainEffect_Create](src/fx/RainEffect_Create.c#L18) | Sets game weather to rain or snow |
| Debug Overlay | [StatusMessageScreen_GetMessage](src/menu/StatusMessageScreen_GetMessage.c#L18) | Paints the overlay lines in the HUD draw pass |
| Alarm | [AlarmControl_IsAlarm](src/world/AlarmControl_IsAlarm.c#L19), [AlarmControl_IsLastAlarm](src/world/AlarmControl_IsLastAlarm.c#L19), [AlarmLight_Activate](src/world/AlarmLight_Activate.c#L21) | Clears the alarm state and forces alarm lights and sirens off |
| Camera | [SCamera_GetDetectInfo](src/scamera/SCamera_GetDetectInfo.c#L18), [SCamera_GetDetectMask](src/scamera/SCamera_GetDetectMask.c#L18), [VarString_HasExpr](src/varstring/VarString_HasExpr.c#L44) | Parks the security cameras so they stop detecting the player |
| Save Game/Load Game | [Game_GetPlayer](src/core/Game_GetPlayer.c#L18), [Flow_SetRequest](src/core/Flow_SetRequest.c#L19) | Writes and restores a binary snapshot of the mission state (F5/F6) |
| Console | [Flow_SetRequest](src/core/Flow_SetRequest.c#L19), [Game_ParseLevelArg](src/core/Game_ParseLevelArg.c#L18) | Runs level commands and any recovered native by name |
| Screenshots | Host frame capture (no game native) | Saves the presented frame as a PNG (F12) |

| Key | Action                   |
|:--- |:------------------------ |
| F5  | Save                     |
| F6  | Load                     |
| F8  | Mods menu                |
| F9  | Debug Overlay settings   |
| F12 | Screenshot               |

### 🧪 Minimal-runtime sandbox (`[sandbox]` / `[modules]`)

A sandbox run loads a real level — its own data, its task tree and its scripts —
with only the game modules you switch on. A module that is off returns from its
own recovered natives before doing its work, so you can boot a level with only
the human player alive, or only the AI, and watch what the script VM does.
Every switch is a gate in the recovered C11 bodies (answered by
`runtime/src/toolkit_sandbox.c`) and defaults to off, so a stock run is
unchanged. Full reference: [docs/REVERSED_MODS_SANDBOX.md](docs/REVERSED_MODS_SANDBOX.md).

```ini
[toolkit]
enabled = true          ; the sandbox rides on the toolkit master switch

[sandbox]
enabled = true          ; master switch (default false)
level = 3               ; mission to load through the retail "level3" cmdline token
render = false          ; draw the 3D scene                      (Scene_DrawAll)
models = false          ; load model/building/geometry meshes     (ModelFile_LoadMeshes)
input = false           ; deliver the player's input           (HumanPlayer_InputHandler)
time = false            ; advance the game clock                (Timer_GetMs)
status = true           ; show the sandbox status line on the HUD
player = false          ; alias of [modules] human

[modules]               ; only what is written runs; script and hud are on by default
human = 0               ; HumanPlayer_Update
weapons = 0             ; HumanPlayer_UpdateWeaponInput, Gun_RunHandler, Gun_FireHandler,
                        ; Gun_ReloadHandler, Weapon_Fire
ammo = 0                ; AmmoPickup_Run, AmmoPickup_Update, AmmoList_Find
ai = 0                  ; Soldier_RunHandler, Soldier_Update, HumanAI_Update
vehicles = 0            ; Vehicle_RunHandler, Car_Run, Heli_Run, Plane_Run, Train_Run,
                        ; Rotor_Run, Wheel_Run, CarAI_Run
world = 0               ; SectorObject_Run, MagicObj_RunHandler, Door_RunHandler,
                        ; Switch_RunHandler, Cabinet_Run, Fence_Run, Elevator_RunHandler
script = 1              ; LevelScript_Run, Script_Run
camera = 0              ; HumanCamera_RunHandler, CameraControl_Run, SCamera_Run
hud = 1                 ; StatusMessageScreen_Run, StatusMessageScreen_Draw
```

The switches can also live as named blocks inside the same `igi-mods.ini`, with
`[sandbox] active` choosing which one runs — the file holds every environment at
once and a test switches by changing that one line:

```ini
[sandbox]
enabled = true
level = 3
active = human          ; the block that is applied

[minimal]
script = 1
hud = 1

[human]
human = 1
render = 1

[weapon]
weapons = 1
ammo = 1
```

A block writes any module, any scene switch, and `level`/`status`; anything it
omits keeps the default. An unknown block name or key is a configuration error.

The same switches are available without the file as `IGI_SANDBOX`,
`IGI_SANDBOX_LEVEL`, `IGI_SANDBOX_STATUS` and `IGI_SANDBOX_MODULES` (for
example `IGI_SANDBOX_MODULES=human,script`).

All of these are internal mods: every mod lives inside the recovered C11 native source of the game itself, gated behind toolkit flags, so the game engine owns the behaviour. Nothing here relies on external hooks, DLL injection or memory pokes, which is why the enhancements feel native and stay stable.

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
; hybrid   = native C11 + guest fallback (default)
; native   = native C11 only (fail loudly on unregistered)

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
tools/check_compile.sh                        # C11 syntax check (all functions)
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
| Mixed execution           | 1,665 native C11 + 4,059 recompiled x86, trampolining via `guest_call`    |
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
