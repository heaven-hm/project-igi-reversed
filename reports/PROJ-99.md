# PROJ-99 — Reversed Mods: Magz Unlimited (Clips)

## Outcome

Magz Unlimited is live on `reversed-mods` with the recovered-body gate,
the right-aligned **Magz** toggle on the Reversed Mods page, and the
`cheat mags on|off` console command (with `magz` and `clips` aliases).

The branch already carried another lane's Magz UI/console/gate work when this
lane pushed (`f2ec8a67c`, `d4faf5ee4`, merged at `d13822d5f`), so this lane's
commit adds the two missing magazine behaviors on top of it:

- `src/weapon/Gun_Reload.c` refills the loaded magazine to the weapon capacity
  (`weaponType + 0x648`) without drawing reserve ammo and even when the reserve
  is empty; behind `igi_magz_unlimited()`.
- `src/core/Game_GetPlayer.c` (an active native at the head under test) tops
  the player's current weapon magazine (`weapon + 0x144`) back to capacity on
  each read, because the guest fire handler still spends the magazine in
  hybrid mode.
- `scripts/package-mods.sh` help text lists the current Reversed Mods rows.

The existing gate (`src/igi.h`: `igi_magz_unlimited()`, weak
`toolkit_cheat_magz_enabled`), `Gun_FireHandler.c` decrement skip, menu
`TOOLKIT_MENU_TOGGLE_MAGZ` row, console status (`mags=%d`) and the
`mags`/`magz`/`clips` console aliases remain as merged from the branch.

## PR

None — direct push to `public/reversed-mods` (branch `reversed-mods`), `develop`
untouched.

## Needs

- The live Level 9 mission in this copy starts with an empty player weapon slot,
  so the hybrid run cannot show a magazine decrement until a weapon is picked up.
  Earlier level-9 hybrid runs with `cheat mags on` completed with no faults, and
  a Level-1 diagnostic (with the game's `Soldier_EnsureWeapon` equip) logged
  `toolkit-cheat: magz unlimited keeps magazine at 17` while firing.
- The machine was shared with another lane's active `igi1` process; the final
  merged head was verified by the from-scratch build and the toolkit tests, not
  by a second simultaneous live game run.

## Cost

One from-scratch configure/build at the merged head, the toolkit/mod gate and
style tests, and the earlier Level-9/Level-1 live runs.

## Lesson

The recovered weapon bodies (`Gun_FireHandler`, `Gun_Reload`) are not all active
in the current hybrid dispatch table, so the gate also has to be read from an
active native (`Game_GetPlayer`) for the live magazine to stay full. The bridge
rejects a body containing `&&` followed by a local variable name as
`takes-host-stack-addr` (`& player_handle`), so the local check must stay on the
left of the `&&`; and an ordinary merge with the branch's existing Magz work
must deduplicate on the branch's `magz` naming rather than add a parallel
`mags` gate.
