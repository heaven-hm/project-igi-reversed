/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats.
 *
 * Every cheat's behaviour lives in the recovered C body that owns the state;
 * the runtime only owns the flags:
 *   - god mode is the branch in HumanPlayer_CheckDeath (src/human);
 *   - unlimited ammo is the branch in HumanPlayer_WeaponPlaceRun/ReleaseRun;
 *   - the Anaconda ammo pool fix is the branch in Gun_ParamChangedHandler
 *     (src/weapon);
 *   - teleport and the weapon spawner are branches in HumanPlayer_Update;
 *   - slow motion is the scaling in Timer_GetMs (src/qtask).
 *
 * The per-frame effects run from toolkit_cheats_note_player, called from the
 * HumanPlayer_Update diagnostic hook, so nothing happens while the individual
 * cheat is off.
 */
#ifndef IGI_TOOLKIT_CHEATS_H
#define IGI_TOOLKIT_CHEATS_H

#include <stdint.h>

/* Slow motion below 25% rounds the 1 ms tick away and freezes the game clock. */
#define TOOLKIT_CHEAT_SLOW_MIN 1

/* Forget every cheat state (console reset). */
void toolkit_cheats_reset(void);
/* Per-frame effect application for the observed player entity. */
void toolkit_cheats_note_player(uint32_t human);

int toolkit_cheat_god(int enabled);
int toolkit_cheat_god_enabled(void);
int toolkit_cheat_ammo(int enabled);
int toolkit_cheat_ammo_enabled(void);
int toolkit_cheat_magz(int enabled);
int toolkit_cheat_magz_enabled(void);
int toolkit_cheat_anaconda(int enabled);
int toolkit_cheat_anaconda_enabled(void);
/* Arms a teleport; applied to the player on the next observed frame. */
int toolkit_cheat_teleport(double x, double y, double z);
int toolkit_cheat_teleport_pending(void);
/* Consume an armed target (world units); 1 when one was pending. */
int toolkit_cheat_teleport_take(double *x, double *y, double *z);
/* Report a teleport the player body applied (world units). */
void toolkit_cheat_note_teleport(double x, double y, double z);
/* Percent of real time the game runs at: 100 = normal, 50 = half speed. */
int toolkit_cheat_slow(int percent);
int toolkit_cheat_slow_percent(void);
/* Arms a weapon/ammo grant for the player; applied on the next observed frame. */
int toolkit_cheat_weapon(int weapon_id, int amount);
/* Arms a grant by the real weapon name (case-insensitive) or a numeric id.
 * Returns 1 when armed; a valid name whose WEAPON_ID constant is not loaded
 * yet stays pending and resolves when the player body takes it. */
int toolkit_cheat_weapon_by_name(const char *weapon_name, int amount);
int toolkit_cheat_weapon_pending(void);
/* Consume an armed weapon grant; 1 when one was pending. */
int toolkit_cheat_weapon_take(int *weapon_id, int *amount);
/* Report a weapon the player body added and whether it was equipped. */
void toolkit_cheat_note_weapon(int weapon_id, int amount, int equipped);

/* The game's loaded weapon types, shared by the menu weapon list and the
 * console's add weapon/weapon commands.  The live runtime bridge fills this
 * from the recovered WeaponType_GetCount/WeaponType_Get natives so the list
 * always shows the real weapon names and ids. */
typedef struct ToolkitWeaponCatalog {
    int (*count)(void);
    int (*entry)(int index, int *weapon_id, char *name, int name_size);
} ToolkitWeaponCatalog;

void toolkit_weapon_set_catalog(const ToolkitWeaponCatalog *catalog);
int toolkit_weapon_count(void);
int toolkit_weapon_entry(int index, int *weapon_id, char *name, int name_size);
/* Resolve a case-insensitive real weapon name, or a numeric id as a fallback.
 * Returns 1 when the name/id resolves to a weapon id. */
int toolkit_weapon_lookup(const char *text, int *weapon_id);

/* Scale a game millisecond value by the slow-motion percentage (identity at
 * 100).  Used by the GetTickCount shim. */
uint32_t toolkit_cheat_scale_ms(uint32_t milliseconds);

#endif
