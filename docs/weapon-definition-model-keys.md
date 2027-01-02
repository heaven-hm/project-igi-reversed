# Weapon definition model keys

Each weapon the game ships has one `DefineWeaponType(...)` call in
`WEAPONS/<name>/WEAPON.qsc` (compiled to `WEAPON.QVM`). The recovered
`DefineWeaponType` (`0x00413F90`, `src/script/DefineWeaponType.c`) copies its
arguments into the `WeaponType` record (`0x6E8` bytes; typed view
`GuestWeaponType` in `src/us_guest_types.h`). Two of those arguments are
**model keys** — NUL-terminated names of VirModels in the game's `.mtp` packs:

| Argument | `WeaponType` field | Offset | What it names |
| --- | --- | --- | --- |
| `0x1D` | `modelKey` | `+0x61C` | the weapon's own model |
| `0x1E` | `casing` | `+0x62C` | the ejected cartridge case model (empty when the weapon ejects none) |

Both are 16-byte string slots (`src/us_guest_types.h:2696`).

## What reads each key

Only `modelKey` is the weapon drawn in the hand; `casing` is the spent case
thrown when the player fires.

`modelKey` (`+0x61C`, argument `0x1D`):

- `Gun_ParamChangedHandler` (`src/weapon/Gun_ParamChangedHandler.c:41`) calls
  `VirModel_Find(weapon_type->modelKey)` and applies the result to the Gun task
  with `RigidDynCubeObj_SetModel`. This is the held weapon's model — the Gun
  task the human's hand carries.
- `GunPickup_Changed` (`src/weapon/GunPickup_Changed.c:42`) loads the same key
  for a weapon lying on the ground; the pickup task is `find + 0x61C`.
- `Grenade_Throw` (`src/weapon/Grenade_Throw.c:48,65`) loads it with
  `VirModel_Find` and `PhysicsObjType_Find` for a thrown grenade.
- `HumanPlayer_WeaponThrowEnter` (`src/human/HumanPlayer_WeaponThrowEnter.c:32`)
  looks up its `PhysicsObjType` for the throw timing.
- `ProxMine_Use` (`src/proxmine/ProxMine_Use.c:157`) passes it to
  `Level_GetDynamic` for the deployed mine.
- `WeaponType_FindByKey` (`src/weapon/WeaponType_FindByKey.c:34`) compares
  against it: this is the key a `weapon = 108_01_1` HUD/viewer lookup resolves.

`casing` (`+0x62C`, argument `0x1E`):

- `Gun_FireHandler` (`src/weapon/Gun_FireHandler.c:309,335`) is its only
  reader. When the field is non-empty and the shooting gun belongs to the
  player (`Game_GetPlayer(0) == gun->task.parent`) it calls
  `Level_GetDynamic(name)` and `GunCasing_New`, which loads the model with
  `VirModel_Find` (`src/weapon/GunCasing_New.c:29`). NPC guns never spawn a
  case.

The first-person arms object (`005_01_1`, bone type 5) is not one of these
keys: `HumanView_AddToWorld` loads it directly. Changing a weapon definition's
`modelKey` changes the weapon held in the hands; the arms stay `005_01_1`.

## Retail values

All 24 US retail weapon definitions, parsed from `WEAPONS/*/WEAPON.qsc`
(argument `0x1D` and `0x1E`) and verified against the model packs. `load` is
the game's own loader result for the model: LOD count / face groups / mesh
format (`0` and `3` are the rigid mesh formats the renderer draws; `1` is a
bone-skeleton mesh).

| Weapon | Id | `modelKey` | `casing` | Model pack | Model load (LODs / faces / format) |
| --- | --- | --- | --- | --- | --- |
| GLOCK | 1 | `117_01_1` | `113_01_1` | `location0` | 5 / 1 / 0 |
| DESERTEAGLE | 3 | `106_01_1` | `113_01_1` | `location0` | 5 / 3 / 0 |
| M16A2 | 4 | `108_01_1` | `113_01_1` | `location0` | 5 / 11 / 0 |
| AK47 | 5 | `100_01_1` | `113_01_1` | `location0` | 5 / 7 / 0 |
| UZI | 6 | `111_01_1` | `113_01_1` | `location0` | 5 / 12 / 0 |
| MP5SD | 7 | `103_01_1` | `113_01_1` | `location0` | 5 / 11 / 0 |
| SPAS12 | 8 | `109_01_1` | `109_03_1` | `location0` | 5 / 5 / 0 |
| JACKHAMMER | 9 | `125_01_1` | — | `location0` | 5 / 9 / 0 |
| MINIMI | 10 | `107_01_1` | `113_01_1` | `location0` | 5 / 12 / 0 |
| DRAGUNOV | 11 | `105_01_1` | `113_01_1` | `location0` | 5 / 14 / 0 |
| RPG18 | 12 | `110_01_1` | — | `location0` | 5 / 11 / 0 |
| UZIX2 | 13 | `111_04_1` | `113_01_1` | `location0` | 1 / 15 / 0 |
| GRENADE | 14 | `135_01_1` | — | `location0` | 4 / 4 / 0 |
| FLASHBANG | 15 | `137_01_1` | — | `location0` | 5 / 2 / 0 |
| PROXIMITYMINE | 16 | `136_01_1` | — | `location0` | 5 / 9 / 0 |
| BINOCULARS | 18 | `102_01_1` | `113_01_1` | `location0` | 1 / 6 / 0 |
| MEDIPACK | 19 | `121_01_1` | — | `location0` | 1 / 5 / 0 |
| KNIFE | 20 | `133_01_1` | — | `location0` | 5 / 4 / 0 |
| COLTANACONDA | 21 | `101_01_1` | `113_01_1` | `location0` | 1 / 4 / 0 |
| APC | 40 | `601_05_1` | — | `location0` | 2 / 2 / 0 |
| MIL | 41 | `700_12_1` | `113_01_1` | `location0` | 3 / 3 / 0 |
| M2HB | 42 | `123_01_1` | `113_01_1` | `location0` | 5 / 11 / 0 |
| T80 | 43 | `614_03_1` | — | `LEVEL10` | 3 / 2 / 0 |
| SENTRYGUN | 44 | `456_13_1` | `138_01_1` | `LEVEL14` | 1 / 3 / 3 |

`location0` is `MISSIONS/location0/COMMON/location0.mtp`; the casing key
`113_01_1` (the shared brass case) is in the same pack.

## Verification (2027-01-02, US retail v1.0)

- **Name and exists.** Every `modelKey` and non-empty `casing` from the 24
  retail scripts was compared, case-sensitively, with the `MODS` name list of
  all 17 `.mtp` packs in the install. 27 of 28 distinct keys exist; the
  weapons and casings the mission loads resolve from
  `MISSIONS/location0/COMMON/location0.mtp`. Two weapon keys sit only in level
  packs — `456_13_1` in `LEVEL14.MTP` and `614_03_1` in
  `LEVEL7/8/10/11/12.MTP` — so a viewer/hand section that shows those weapons
  must load the level container that carries them.
- **Loads.** Each existing key was loaded through the game's own loader
  (`Model_SetDir`, `VirModel_Add`, `ModelFile_Load`, `VirModel_Find`,
  `ModelLod_Find`) in a bounded `kind = model` viewer run
  (`--viewer <section> --frames 1 --logs`) against the pack that carries it.
  All 27 returned a non-zero `VirModel`, at least one LOD and at least one
  face group. `456_13_1` is mesh format 3; the rest are format 0.
- **Dangling key.** `138_01_1` (SENTRYGUN's `casing`) exists in no pack. It is
  never read: `casing` is only used for the player's own gun and the sentry
  gun is not the player's weapon.
- **Hand view.** `kind = human` today does not show a weapon;
  the first and third person weapon-in-hand view is the sibling work
  (`PROJ-219`). When it lands, the acceptance check is: change argument `0x1D`
  in a shadow copy of a weapon definition and the drawn held model must change;
  change argument `0x1E` and the held model must not change (only the ejected
  case does).
