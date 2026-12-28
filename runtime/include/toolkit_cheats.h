/* Reversed toolkit: hybrid-mode cheats.
 *
 * Every cheat writes a field the recovered game code already reads:
 *   - god mode clears the accumulated damage float at Human + 0x254 (the value
 *     HumanPlayer_CheckDeath compares against the threshold at Human + 0x258);
 *   - unlimited ammo sets 0x0056E214, the flag HumanPlayer_SetUnlimitedAmmo
 *     writes and the weapon state machines read.
 *
 * The per-frame effects run from toolkit_cheats_note_player, called from the
 * HumanPlayer_Update diagnostic hook, so nothing happens while the individual
 * cheat is off.
 */
#ifndef IGI_TOOLKIT_CHEATS_H
#define IGI_TOOLKIT_CHEATS_H

#include <stdint.h>

#define TOOLKIT_CHEAT_DAMAGE_OFFSET 0x254u
#define TOOLKIT_CHEAT_AMMO_FLAG_ADDRESS 0x0056E214u

/* Forget every cheat state (console reset). */
void toolkit_cheats_reset(void);
/* Per-frame effect application for the observed player entity. */
void toolkit_cheats_note_player(uint32_t human);

int toolkit_cheat_god(int enabled);
int toolkit_cheat_god_enabled(void);
int toolkit_cheat_ammo(int enabled);
int toolkit_cheat_ammo_enabled(void);

#endif
