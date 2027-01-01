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

/* Bounds for the console and menu human-parameter overrides. */
#define TOOLKIT_CHEAT_JUMP_MIN 1.0
#define TOOLKIT_CHEAT_JUMP_MAX 100.0
#define TOOLKIT_CHEAT_SPEED_MIN 0.1
#define TOOLKIT_CHEAT_SPEED_MAX 100.0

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
/* Alarm and security-camera switches.  Both default to 1 (retail: alarms
 * sound and cameras detect); 0 stops the alarm state/siren and parks the
 * camera lenses through the igi_alarm_mode()/igi_scamera_mode() gates. */
int toolkit_cheat_alarm(int enabled);
int toolkit_cheat_alarm_enabled(void);
int toolkit_cheat_scamera(int enabled);
int toolkit_cheat_scamera_enabled(void);
/* Report a camera lens mask the gate changed and an alarm flag the off switch
 * cleared, so a live run shows the toggle taking effect. */
void toolkit_cheat_note_camera_mask(uint32_t lens, uint32_t previous_mask, uint32_t new_mask);
void toolkit_cheat_note_alarm_state(uint32_t control, uint32_t cleared_alarm);
/* Report a camera task entering the engine's own inactive path. */
void toolkit_cheat_note_camera_active(uint32_t camera, uint32_t previous_active,
                                      uint32_t new_active);
/* Remember a live AlarmControl task so the alarm switch can hide its Trigger
 * and Alarm Expression VarStrings while the alarm is off. */
void toolkit_cheat_note_alarm_control(uint32_t control);
/* 1 when the alarm is off and this VarString is a live AlarmControl's Trigger
 * or Alarm Expression, so VarString_HasExpr reports no expression. */
int toolkit_cheat_alarm_expr_hidden(uint32_t varstring);
/* Drop the remembered AlarmControl tasks when the level tears down. */
void toolkit_alarm_level_reset(void);
/* Remember a live AlarmLight task so the alarm switch can force it off. */
void toolkit_cheat_note_alarm_light(uint32_t light);
/* Per-frame: while the alarm is off force every live AlarmLight off (sound
 * stopped, off model, AlarmLight_Deactivate); back on reactivates them. */
void toolkit_alarm_tick(void);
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

#endif
