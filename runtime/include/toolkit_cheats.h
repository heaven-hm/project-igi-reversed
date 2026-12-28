/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats.
 *
 * Every cheat writes a field the recovered game code already reads:
 *   - god mode clears the accumulated damage float at Human + 0x254 (the value
 *     HumanPlayer_CheckDeath compares against the threshold at Human + 0x258);
 *   - unlimited ammo sets 0x0056E214, the flag HumanPlayer_SetUnlimitedAmmo
 *     writes and the weapon state machines read;
 *   - teleport writes the player position vector (HumanPlayer.pos at +0x20, the
 *     three doubles HumanPlayer_Update prints, stored in 1/4096 world units);
 *   - slow motion scales the millisecond clock GetTickCount returns, which is
 *     Timer_GetMs and the scheduler's time base;
 *   - the weapon spawner calls the game's own AmmoList_Add (0x0047CE00) on the
 *     player's ammo list at HumanPlayer + 0x340.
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
#define TOOLKIT_CHEAT_POSITION_OFFSET 0x20u
#define TOOLKIT_CHEAT_POSITION_SCALE 4096.0
#define TOOLKIT_CHEAT_AMMO_LIST_OFFSET 0x340u
#define TOOLKIT_CHEAT_AMMO_ADD_FUNCTION 0x0047CE00u
/* Slow motion below 25% rounds the 1 ms tick away and freezes the game clock. */
#define TOOLKIT_CHEAT_SLOW_MIN 25

/* Forget every cheat state (console reset). */
void toolkit_cheats_reset(void);
/* Per-frame effect application for the observed player entity. */
void toolkit_cheats_note_player(uint32_t human);

int toolkit_cheat_god(int enabled);
int toolkit_cheat_god_enabled(void);
int toolkit_cheat_ammo(int enabled);
int toolkit_cheat_ammo_enabled(void);
/* Arms a teleport; applied to the player on the next observed frame. */
int toolkit_cheat_teleport(double x, double y, double z);
int toolkit_cheat_teleport_pending(void);
/* Consume an armed target (world units); 1 when one was pending. */
int toolkit_cheat_teleport_take(double *x, double *y, double *z);
/* Percent of real time the game runs at: 100 = normal, 50 = half speed. */
int toolkit_cheat_slow(int percent);
int toolkit_cheat_slow_percent(void);
/* Arms a weapon/ammo grant for the player; applied on the next observed frame. */
int toolkit_cheat_weapon(int weapon_id, int amount);
int toolkit_cheat_weapon_pending(void);
/* Consume an armed weapon grant; 1 when one was pending. */
int toolkit_cheat_weapon_take(int *weapon_id, int *amount);

/* Scale a game millisecond value by the slow-motion percentage (identity at
 * 100).  Used by the GetTickCount shim. */
uint32_t toolkit_cheat_scale_ms(uint32_t milliseconds);

#endif
