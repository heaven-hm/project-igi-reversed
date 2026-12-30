/* Reversed Mods - experimental save/load.
 *
 * A heuristic player snapshot, not a full game serializer: it stores the
 * player position read from the recovered Human fields and the active toolkit
 * cheats, and restores them through the recovered natives (the teleport branch
 * in Human_SendPosition owns the position write).  Health, ammo/magazine and
 * the weapon-slot task graph have no recovered setters today, so they are
 * named as unsupported in the Experimental menu and the save file carries only
 * what can be restored.
 *
 * The feature is off by default ([toolkit] state = false); the F5 (save) and
 * F6 (load) keys and the Experimental page rows only act when it is enabled.
 */
#ifndef IGI_TOOLKIT_STATE_H
#define IGI_TOOLKIT_STATE_H

#include <stdint.h>

/* Save file used when [toolkit] state_file is empty. */
#define TOOLKIT_STATE_DEFAULT_FILE "savedstate.txt"

/* 1 when [toolkit] state is enabled on a toolkit run. */
int toolkit_state_enabled(void);

/* DirectInput codes of the save / load hotkeys ([toolkit] save_key / load_key,
 * F5 / F6 by default). */
uint8_t toolkit_state_save_key_dik(void);
uint8_t toolkit_state_load_key_dik(void);

/* Snapshot path ([toolkit] state_file, else "savedstate.txt"). */
const char *toolkit_state_path(void);

/* Record a save/load request; the frame boundary (toolkit_state_tick) runs it. */
void toolkit_state_request_save(void);
void toolkit_state_request_load(void);
int toolkit_state_save_requested(void);
int toolkit_state_load_requested(void);

/* Run a pending request at the frame boundary.  Returns 1 when one ran. */
int toolkit_state_tick(void);

/* Write/read the save file directly.  Return 1 on success. */
int toolkit_state_save_now(void);
int toolkit_state_load_now(void);

/* 1 once a save completed in this run. */
int toolkit_state_saved(void);

/* Weapon restore queue between the driver and the active weapon-input body:
 * the body pulls one saved slot per frame through the src gate and reports
 * each result so the driver finishes the restore when the queue drains. */
int toolkit_state_weapon_restore_take(int *slot, int *weapon_id, int *loaded);
void toolkit_state_note_weapon_restored(int slot, int weapon_id, int equipped);

#endif
