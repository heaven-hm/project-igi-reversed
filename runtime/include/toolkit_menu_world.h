/* Reversed Mods advanced edition: World and System pages.
 *
 * Compiled into the advanced binary only (CMake option IGI_MODS_ADVANCED,
 * which defines IGI_MODS_ADVANCED=1).  The base binary keeps the current row
 * set untouched.  Every page here is a thin UI over the game's own recovered
 * natives: the LevelFlow mission clock is updated through the active
 * HumanPlayer_UpdateFenceTimer gate helper (src/igi.h), a level change uses
 * the game's Flow_SetRequest / Game_SetMission path, and pause/display/exit go
 * through Game_SetPaused, Game_SetDisplayMode and the window-close message.
 */
#ifndef IGI_TOOLKIT_MENU_WORLD_H
#define IGI_TOOLKIT_MENU_WORLD_H

#ifdef IGI_MODS_ADVANCED

#include <stddef.h>
#include <stdint.h>

/* Actions of the World and System pages, placed after the base and
 * Experimental action ids so they never collide. */
#define TOOLKIT_MENU_ACTION_OPEN_WORLD (TOOLKIT_MENU_ACTION_LOAD_STATE + 1)
#define TOOLKIT_MENU_ACTION_OPEN_SYSTEM (TOOLKIT_MENU_ACTION_OPEN_WORLD + 1)
#define TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION (TOOLKIT_MENU_ACTION_OPEN_SYSTEM + 1)
#define TOOLKIT_MENU_ACTION_WORLD_SET_HOUR (TOOLKIT_MENU_ACTION_WORLD_LOAD_MISSION + 1)
#define TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME (TOOLKIT_MENU_ACTION_WORLD_SET_HOUR + 1)
#define TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME (TOOLKIT_MENU_ACTION_WORLD_SET_MISSION_TIME + 1)
#define TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT (TOOLKIT_MENU_ACTION_WORLD_RESET_MISSION_TIME + 1)
#define TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION (TOOLKIT_MENU_ACTION_WORLD_SET_TIME_LIMIT + 1)
#define TOOLKIT_MENU_ACTION_WORLD_REFRESH_DISPLAY (TOOLKIT_MENU_ACTION_WORLD_RESTART_MISSION + 1)
#define TOOLKIT_MENU_ACTION_SYSTEM_EXIT (TOOLKIT_MENU_ACTION_WORLD_REFRESH_DISPLAY + 1)

/* Default screen ids; the live bridge picks free MenuScreen ids from the
 * toolkit range when the game starts, exactly like the base pages. */
#define TOOLKIT_MENU_WORLD_SCREEN_ID (TOOLKIT_MENU_SCREEN_ID_MIN + 4)
#define TOOLKIT_MENU_SYSTEM_SCREEN_ID (TOOLKIT_MENU_SCREEN_ID_MIN + 5)

int toolkit_menu_world_screen_id(void);
int toolkit_menu_system_screen_id(void);
void toolkit_menu_set_world_screen_ids(int world_screen, int system_screen);

/* Create the World and System pages on the menu model. */
void toolkit_menu_world_define_pages(void);

/* Row behaviour dispatched from the base model (toolkit_menu.c). */
int toolkit_menu_world_handles_action(int action_id);
int toolkit_menu_world_run_action(int action_id);
int toolkit_menu_world_toggle_value(int toggle_id);
int toolkit_menu_world_set_toggle(int toggle_id, int enabled);
int toolkit_menu_world_pause_hold(void);
void toolkit_menu_world_reset_state(void);

/* Per-frame service called from the live bridge after the page manager tick
 * (runs a queued level change once the Mods page has closed). */
void toolkit_menu_world_tick(void);

/* Console command dispatch for the advanced rows.  tokens[0] is the command
 * name; returns 1 when the command belongs to the World or System pages and
 * stores the command result in *result. */
int toolkit_menu_world_console(int token_count, char **tokens, int *result);

/* World clock gate called from the active recovered native (src/igi.h).  The
 * live LevelFlow fields are passed in and the updated values are written back
 * through the output pointers; the helper lives on the C11 side so the
 * recovered body never spells a float or double. */
void toolkit_menu_world_clock_step(int32_t n_tick, uint32_t start_hour_bits,
                                   uint32_t time_limit_bits, int32_t *out_n_tick,
                                   uint32_t *out_start_hour_bits,
                                   uint32_t *out_time_limit_bits);
/* Live mission id reported by the same active-native gate. */
void toolkit_menu_world_note_mission(int mission_id);

/* Live values for the World page InputBox prefill and console status. */
int toolkit_menu_world_prefill_text(int input_id, char *out, size_t size);
int toolkit_menu_world_submit_input(int input_id, const char *text);
void toolkit_menu_world_status(char *out, size_t size);

#endif /* IGI_MODS_ADVANCED */

#endif /* IGI_TOOLKIT_MENU_WORLD_H */
