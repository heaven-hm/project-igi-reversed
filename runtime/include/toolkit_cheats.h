/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats.
 *
 * Every cheat's behaviour lives in the recovered C body that owns the state;
 * the runtime only owns the flags:
 *   - health mode sets the engine invulnerability byte at Game+0xe1 read by
 *     PlayerXPHit (src/human/PlayerXPHit.c) in every damage handler;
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

/* Weather selection: the default leaves the recovered rain path unchanged, and
 * the two active modes drive the recovered RainEffect natives through the
 * igi_weather_mode() gate in src/igi.h. */
#define TOOLKIT_WEATHER_OFF 0
#define TOOLKIT_WEATHER_RAIN 1
#define TOOLKIT_WEATHER_SNOW 2

/* Forget every cheat state (console reset). */
void toolkit_cheats_reset(void);
/* Per-frame effect application for the observed player entity. */
void toolkit_cheats_note_player(uint32_t human);

int toolkit_cheat_health(int enabled);
int toolkit_cheat_health_enabled(void);
int toolkit_cheat_ammo(int enabled);
int toolkit_cheat_ammo_enabled(void);
int toolkit_cheat_magz(int enabled);
int toolkit_cheat_magz_enabled(void);
int toolkit_cheat_anaconda(int enabled);
int toolkit_cheat_anaconda_enabled(void);
/* Arms a teleport; applied to the player on the next observed frame. */
int toolkit_cheat_teleport(double x, double y, double z);
int toolkit_cheat_teleport_pending(void);
/* Weather mode (TOOLKIT_WEATHER_*).  The runtime owns the RainEffect task
 * lifecycle; the falling flag, the effect defaults and the draw enable stay in
 * the recovered bodies through igi_weather_mode(). */
int toolkit_cheat_weather(int mode);
int toolkit_cheat_weather_mode(void);
const char *toolkit_cheat_weather_name(void);
/* Per-frame: keep the level's RainEffect task in step with the weather mode. */
void toolkit_weather_tick(void);
/* Drop the cached RainEffect task when the level tears its tasks down; the
 * engine owns the task and the next tick creates one for the new level. */
void toolkit_weather_level_reset(void);
/* Consume an armed target (world units); 1 when one was pending. */
int toolkit_cheat_teleport_take(double *x, double *y, double *z);
/* Report a teleport the player body applied (world units). */
void toolkit_cheat_note_teleport(double x, double y, double z);
/* Percent of real time the game runs at: 100 = normal, 50 = half speed. */
int toolkit_cheat_slow(int percent);
int toolkit_cheat_slow_percent(void);
/* Jump and speed write a literal value into the HumanPlayer parameter globals
 * that HumanPlayer_LoadParameters fills (no scaling); off restores the stock
 * value captured when the script loaded. */
void toolkit_cheat_capture_human_parameters(void);
int toolkit_cheat_human_parameters_apply(float *speed, float *jump, float *forward);
int toolkit_cheat_jump(double value);
void toolkit_cheat_jump_off(void);
double toolkit_cheat_jump_value(void);
int toolkit_cheat_jump_enabled(void);
int toolkit_cheat_speed(double value);
void toolkit_cheat_speed_off(void);
double toolkit_cheat_speed_value(void);
int toolkit_cheat_speed_enabled(void);
/* Arms a weapon/ammo grant for the player; applied on the next observed frame. */
int toolkit_cheat_weapon(int weapon_id, int amount);
int toolkit_cheat_weapon_pending(void);
/* Consume an armed weapon grant; 1 when one was pending. */
int toolkit_cheat_weapon_take(int *weapon_id, int *amount);
/* Report a weapon the player body added and whether it was equipped. */
void toolkit_cheat_note_weapon(int weapon_id, int amount, int equipped);
/* Report the live magazine and reserve values read back after a weapon grant. */
void toolkit_cheat_note_weapon_ammo(int weapon_id, int loaded, int reserve);
/* Log the active player's loaded/reserve ammo whenever it changes. */
void toolkit_cheat_note_ammo_state(int loaded, int reserve);

/* Scale a game millisecond value by the slow-motion percentage (identity at
 * 100).  Used by the GetTickCount shim. */
uint32_t toolkit_cheat_scale_ms(uint32_t milliseconds);

/* ---- built-in game cheats (the recovered C11 natives) --------------------- *
 * The retail command-line switches and the in-game cheat keys run the same
 * recovered C11 natives:
 *   - Main_ParseGermanyCB (0x0048F930): AppContext_SetCountry("Germany") and
 *     AppContext_SetGerman(1);
 *   - Main_ParseUSACB (0x0048F950): AppContext_SetCountry("USA");
 *   - Main_ParseHardcoreGermanCB (0x0048F960): AppContext_SetGerman(0);
 *   - Main_ParseWinInputCB (0x0048F920): AppContext_SetWinInput(1).
 * Every switch calls its native by symbol; turning one back off calls the
 * game's own AppContext_Set* setter with the stock value read through the
 * matching getter when the toolkit first needs it.  The Ctrl+Shift+R cheat key
 * effect is Flow_SetRequest(5) (Game_UpdateCheats calls it for the key), which
 * is an active native too. */
#define TOOLKIT_CHEAT_COUNTRY_STOCK 0
#define TOOLKIT_CHEAT_COUNTRY_GERMANY 1
#define TOOLKIT_CHEAT_COUNTRY_USA 2

int toolkit_cheat_country(int mode);
int toolkit_cheat_country_mode(void);
const char *toolkit_cheat_country_name(void);
/* The country string and German flag read back after the last native call. */
const char *toolkit_cheat_country_value(void);
int toolkit_cheat_country_german(void);
int toolkit_cheat_hardcore(int enabled);
int toolkit_cheat_hardcore_enabled(void);
int toolkit_cheat_win_input(int enabled);
int toolkit_cheat_win_input_enabled(void);
/* The WinInput flag read back after the last native call. */
int toolkit_cheat_win_input_value(void);

#endif
