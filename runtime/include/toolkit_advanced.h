/* Reversed Mods - advanced edition (IGI_MODS_ADVANCED) helpers.
 *
 * Player Controls page: the six DefineHumanPlayerGeneral parameters authored
 * by LOCAL:humanplayer/humanplayer.qsc (project-igi-mod-base's Player
 * section): move scale, jump speed, jump height, air speed, damage scale and
 * fence damage.  Reading and writing goes through the HumanPlayer parameter
 * globals that HumanPlayer_LoadParameters fills, with the same x100 / km/h x10
 * display units the reference menu uses.
 *
 * Weapons page: the recovered weapon natives (stop animation, cycle weapon,
 * replay draw animation, select weapon category) called through the guest
 * dispatcher for the live player.
 */
#ifndef IGI_TOOLKIT_ADVANCED_H
#define IGI_TOOLKIT_ADVANCED_H

#if defined(IGI_MODS_ADVANCED)

#include <stdint.h>

/* HumanPlayer_LoadParameters parameter slots, in Player Controls page order. */
#define TOOLKIT_ADVANCED_PARAM_MOVE_SCALE 0
#define TOOLKIT_ADVANCED_PARAM_JUMP_SPEED 1
#define TOOLKIT_ADVANCED_PARAM_JUMP_HEIGHT 2
#define TOOLKIT_ADVANCED_PARAM_AIR_SPEED 3
#define TOOLKIT_ADVANCED_PARAM_DAMAGE_SCALE 4
#define TOOLKIT_ADVANCED_PARAM_FENCE_DAMAGE 5
#define TOOLKIT_ADVANCED_PARAM_COUNT 6

/* Remember the live HumanPlayer parameter globals as the stock baseline. */
void toolkit_advanced_player_capture(void);
/* Write one displayed value (x100 scale, or km/h x10 for the speeds) into its
 * live global; returns 0 for an unknown slot or a negative value. */
int toolkit_advanced_player_set(int param, double displayed);
/* Current displayed value: the entered one, else the live global. */
double toolkit_advanced_player_display(int param);
/* Re-apply every entered value to the live globals. */
int toolkit_advanced_player_apply(void);
/* Run HumanPlayer_LoadParameters again (the humanplayer.qvm values) and
 * re-capture the stock baseline. */
int toolkit_advanced_player_reload(void);
/* Put the stock baseline back into the live globals. */
void toolkit_advanced_player_reset(void);
/* True once the owner entered at least one Player Controls value. */
int toolkit_advanced_player_entered(void);
/* Run one of the Weapons page actions (TOOLKIT_MENU_ACTION_WEAPON_*). */
int toolkit_advanced_weapon_action(int action_id);
/* Reset All: back to the stock player controls. */
void toolkit_advanced_reset(void);

#endif

#endif
