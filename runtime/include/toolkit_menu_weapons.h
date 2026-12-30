/* Reversed Mods - advanced edition (IGI_MODS_ADVANCED): Weapons and Player
 * Controls pages, ported from project-igi-mod-base's Heaven Mod Menu.
 *
 * The page rows, action handlers and console commands live here so the shared
 * menu bridge (toolkit_menu_game.c / toolkit_menu.c) only needs the thin
 * registration hooks.  Weapons: Selected Weapon Info, Reset Weapon Animation,
 * Cycle Weapon, Draw Weapon Animation, Equip All Weapons, Weapon Events.
 * Player Controls: the six HumanPlayer_LoadParameters physics fields from the
 * qvm, Reset Player Damage, Snap Player To Ground, Player Status, Player
 * Collision on/off, Save Player Physics / Read Humanplayer.
 */
#ifndef IGI_TOOLKIT_MENU_WEAPONS_H
#define IGI_TOOLKIT_MENU_WEAPONS_H

#if defined(IGI_MODS_ADVANCED)

#include <stdint.h>

/* HumanPlayer_LoadParameters parameter slots, in Player Controls page order. */
#define TOOLKIT_WEAPONS_PARAM_MOVE_SCALE 0
#define TOOLKIT_WEAPONS_PARAM_JUMP_SPEED 1
#define TOOLKIT_WEAPONS_PARAM_JUMP_HEIGHT 2
#define TOOLKIT_WEAPONS_PARAM_AIR_SPEED 3
#define TOOLKIT_WEAPONS_PARAM_DAMAGE_SCALE 4
#define TOOLKIT_WEAPONS_PARAM_FENCE_DAMAGE 5
#define TOOLKIT_WEAPONS_PARAM_COUNT 6

/* Create the Weapons and Player Controls screens and the two root rows. */
void toolkit_menu_weapons_define_pages(void);
/* Run a Weapons / Player Controls action id; 1 when the id belongs to these
 * pages and was handled. */
int toolkit_menu_weapons_run_action(int action_id);
/* Run the `player` / `weapons` console commands; returns the console result
 * code and 1 via `handled` when the command word is ours. */
int toolkit_menu_weapons_console_command(const char *command, int token_count, char **tokens,
                                         int *handled);
/* Per-frame service for the Equip All Weapons queue. */
void toolkit_menu_weapons_tick(void);
/* Reset All / console reset: drop queued grants and restore stock physics. */
void toolkit_menu_weapons_reset(void);

/* Player Controls inputs (TOOLKIT_MENU_INPUT_MOVE_SPEED .. _FENCE_DAMAGE). */
int toolkit_menu_weapons_input_text(int input_id, const char *text);
/* Capture the live HumanPlayer globals as the stock baseline unless the owner
 * already entered a value. */
void toolkit_menu_weapons_capture(void);
void toolkit_menu_weapons_player_reset(void);
int toolkit_menu_weapons_player_apply(void);
int toolkit_menu_weapons_player_reload(void);
int toolkit_menu_weapons_player_entered(void);
double toolkit_menu_weapons_player_display(int param);

/* Physics persistence file (player-physics.ini in the game directory). */
const char *toolkit_menu_weapons_physics_path(void);
int toolkit_menu_weapons_save_physics(void);
int toolkit_menu_weapons_read_physics(void);

#endif

#endif
