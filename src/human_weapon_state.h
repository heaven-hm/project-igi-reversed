/* Reversed Mods - first-party accessors for the player weapon state machine.
 *
 * These are NOT recovered US-retail functions and carry no retail address:
 * they are the first-party accessor layer the save/load snapshot uses to read
 * and restore the player's weapon state machine without touching guest memory
 * from runtime code.
 *
 * The state machine lives at HumanPlayer + 0xCF8 (HumanPlayerSM weapon):
 *   +0x00 update function (HumanPlayer_UpdateWeaponInput)
 *   +0x04 states table (guest pointer to the 13 handler entries at 0x00538678)
 *   +0x08 input bits (the mask HumanPlayer_UpdateWeaponInput rebuilds each frame)
 *   +0x0C previous state id
 *   +0x10 current state id (0 disabled, 1 idle, 2 ?, 3 reload, 4 switch, ...)
 *   +0x14 current run handler (guest code pointer)
 * The weapon animation fields sit right after it:
 *   +0xD58 weapon animation frame (weaponAnim)
 *   +0xD5C requested weapon animation (weaponAnimReq)
 *   +0xD60 action timer total (actionFrames, the progress bar denominator)
 *   +0xD64 action frame (actionFrame, the progress bar numerator)
 */
#ifndef IGI_HUMAN_WEAPON_STATE_H
#define IGI_HUMAN_WEAPON_STATE_H

#include "recovered_types.h"

#include <stdint.h>

int Human_GetWeaponState(const HumanPlayer *humanPlayer);
int Human_SetWeaponState(HumanPlayer *humanPlayer, int state);
uint32_t Human_GetWeaponInput(const HumanPlayer *humanPlayer);
int Human_SetWeaponInput(HumanPlayer *humanPlayer, uint32_t input);
int Human_GetWeaponTimer(const HumanPlayer *humanPlayer);
int Human_SetWeaponTimer(HumanPlayer *humanPlayer, int frames);
int Human_GetWeaponTimerFrame(const HumanPlayer *humanPlayer);
int Human_SetWeaponTimerFrame(HumanPlayer *humanPlayer, int frame);
int Human_GetWeaponAnimFrame(const HumanPlayer *humanPlayer);
int Human_SetWeaponAnimFrame(HumanPlayer *humanPlayer, int frame);
int Human_GetWeaponAnimRequest(const HumanPlayer *humanPlayer);
int Human_SetWeaponAnimRequest(HumanPlayer *humanPlayer, int request);

#endif
