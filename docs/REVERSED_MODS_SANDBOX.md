# Reversed Mods — minimal-runtime sandbox

A **sandbox** run boots a real level — the level's own data, its own task tree,
its own scripts — with only the game modules the ini switches on. Nothing is
removed from the level: the tasks are still created, and the script VM still
runs unless you switch it off; a module that is off simply returns from its own
recovered natives before doing its work. That is what lets you run a level with
only the human alive, then only the weapons, then only the AI, and watch what
the script VM does in each case.

Every switch is a gate the recovered C11 body reads (`igi_sandbox_module()` /
`igi_sandbox_scene()` in `src/igi.h`, answered by
`runtime/src/toolkit_sandbox.c`). With the sandbox off — the default — every
gate reads 1 and the game takes the stock path, so an ordinary run is
unchanged and nothing here costs a branch it did not already take.

The sandbox needs the toolkit master switch: `[toolkit] enabled = true`.

## `[sandbox]`

| Key | Default | What it does |
| --- | --- | --- |
| `enabled` | `false` | Master switch. Off: every gate reads 1 (stock run). |
| `level` | `0` (none) | Mission to load, passed to the game as the retail `level<N>` command-line token, so the level loads exactly as it does from the menu. |
| `render` | `false` | Draw the 3D scene — `Scene_DrawAll`. |
| `models` | `false` | Load model, building and geometry meshes — `ModelFile_LoadMeshes`. |
| `input` | `false` | Deliver the player's input to the game — `HumanPlayer_InputHandler`. |
| `time` | `false` | Advance the game clock — `Timer_GetMs` returns 0, so task timers stand still. |
| `status` | `true` | Show the sandbox status line (`L3 SCRIPT HUD | RENDER- MODELS- INPUT- TIME-`) on the game's HUD status box. |
| `player` | — | Alias of `[modules] human`: the same toggle, so the last line of the file wins. |

The defaults are the minimal scene: nothing is drawn, no geometry loads, no
input reaches the game and the clock does not advance. Turn a knob on to bring
that part of the runtime back.

## `[modules]`

A module is on only when its line is `1`/`true`; anything not written takes the
sandbox default. The default set is the minimal one: **`script` and `hud` on,
everything else off**.

| Module | Default | Recovered natives the gate disables |
| --- | --- | --- |
| `human` | off | `HumanPlayer_Update` — the human player's per-frame update |
| `weapons` | off | `HumanPlayer_UpdateWeaponInput`, `Gun_RunHandler`, `Gun_FireHandler`, `Gun_ReloadHandler`, `Weapon_Fire` |
| `ammo` | off | `AmmoPickup_Run`, `AmmoPickup_Update`, `AmmoList_Find` (the ammo pool lookup) |
| `ai` | off | `Soldier_RunHandler`, `Soldier_Update`, `HumanAI_Update` |
| `vehicles` | off | `Vehicle_RunHandler`, `Car_Run`, `Heli_Run`, `Plane_Run`, `Train_Run`, `Rotor_Run`, `Wheel_Run`, `CarAI_Run` |
| `world` | off | `SectorObject_Run`, `MagicObj_RunHandler`, `Door_RunHandler`, `Switch_RunHandler`, `Cabinet_Run`, `Fence_Run`, `Elevator_RunHandler` |
| `script` | **on** | `LevelScript_Run`, `Script_Run` — the level script task and the script VM |
| `camera` | off | `HumanCamera_RunHandler`, `CameraControl_Run`, `SCamera_Run` |
| `hud` | **on** | `StatusMessageScreen_Run`, `StatusMessageScreen_Draw` — the status message screen |

An unknown name in `[modules]` is a configuration error (the run stops with the
list of valid modules), so a typo cannot silently switch a module off.

## One file, a block per subsystem

The switches can live in `[modules]`, or as named `[<name>]` blocks in the same
`igi-mods.ini`, with `[sandbox] active` choosing which block to apply:

```ini
[sandbox]
enabled = true
level = 3
active = human          ; the block below that is applied

[minimal]               ; the script VM and the HUD only
script = 1
hud = 1

[human]                 ; the human player, the scene and the HUD
human = 1
render = 1

[weapon]                ; weapons and ammo
weapons = 1
ammo = 1

[ui]                    ; the HUD and the camera
hud = 1
camera = 1
```

A block writes any module, any scene switch, and `level`/`status`; whatever it
does not write keeps the default (`script` and `hud` on, everything else off).
Only the block `active` names is applied — the others stay dormant, so the file
can hold every environment at once and the test switches between them by
changing one line. An `active` name with no matching block, or an unknown key
inside a block, is a configuration error.

## Example

Run level 3 with only the script VM and the HUD — the minimal sandbox:

```ini
[toolkit]
enabled = true

[sandbox]
enabled = true
level = 3

[modules]
script = 1
hud = 1
```

Then turn one subsystem on at a time, for example the human alone:

```ini
[modules]
human = 1
script = 1
hud = 1
render = true
```

or the AI alone:

```ini
[modules]
ai = 1
script = 1
hud = 1
time = true
```

## Environment overrides

The same switches are reachable without editing the file, for scripted runs:

| Variable | Equivalent |
| --- | --- |
| `IGI_SANDBOX` | `[sandbox] enabled` |
| `IGI_SANDBOX_LEVEL` | `[sandbox] level` |
| `IGI_SANDBOX_STATUS` | `[sandbox] status` |
| `IGI_SANDBOX_MODULES` | the module list to run instead of the default set, e.g. `human,script` |

## What a run reports

The log names the resolved table at startup and on the first blocked call:

```
toolkit-sandbox: L3 SCRIPT HUD | RENDER- MODELS- INPUT- TIME- (level 3, status 1)
toolkit-sandbox: modules.human off -> HumanPlayer_Update
toolkit-sandbox: sandbox.render off -> Scene_DrawAll
toolkit-sandbox: module 'ai' off - gate blocks Soldier_RunHandler, Soldier_Update, HumanAI_Update
toolkit-sandbox: level 3 loaded with L3 SCRIPT HUD | RENDER- MODELS- INPUT- TIME-
```

The status line is also shown on the game's own HUD status box when
`[sandbox] status = true`, so an open level shows which modules are alive.
