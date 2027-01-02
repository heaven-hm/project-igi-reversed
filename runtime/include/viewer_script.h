/*
 * project-igi-reversed — the Game Runtime's script step.
 *
 * A viewer section can name a compiled script (`script = <path>.qvm`): the
 * viewer runs it in the game's own script VM after `Modules_Open` and the
 * display mode, before its frame loop, so a script that asks the game to load
 * a level or start a mission is refused and logged instead of run.
 *
 * The Game Runtime is a visual runtime: it shows the section's asset (a model,
 * a sound, a status message) and never boots a level or opens the menu flow.
 * A script is the one place that could try, so the image's identifier table is
 * checked for the flow commands before the VM ever sees it.
 *
 * The file is read through the game's own file layer, so with a shadow
 * directory configured (runtime_shadow.h) the edited copy of the script wins
 * over the install's.
 */
#ifndef IGI_VIEWER_SCRIPT_H
#define IGI_VIEWER_SCRIPT_H

#include "recomp.h"

#include <stddef.h>

/* Runs the compiled script at `path` (game-relative, e.g.
 * "scripts/demo.qvm", or the same with the game's "LOCAL:" prefix) in the
 * game's script VM.  Returns 0 when the script ran; -1 when it was refused
 * (a level/mission/menu-flow command) or could not be loaded.  The reason is
 * logged. */
int viewer_script_run(Ctx *c, const char *path);

/* The weapon type id resolved from the section's compiled weapon image (the
 * first argument of its DefineWeaponType call), or 0 when the section names no
 * weapon image. */
int viewer_script_weapon_id(void);

/* Reads the compiled image at `path` (game-relative or LOCAL:) and resolves the
 * weapon id its DefineWeaponType call defines without running the image.
 * Returns 1 and stores the id when the image defines a weapon. */
int viewer_script_resolve_weapon(const char *path, int *weapon_id);

/* The game-relative path (WEAPONS/<name>/WEAPON.QVM) of a compiled weapon image
 * the shadow directory overrides, or 0 when the shadow holds none. */
int viewer_script_shadow_weapon(char *relative, size_t size);

#endif
