/*
 * Project I.G.I. (2000) - decompiled function 00411000
 *
 * Name      : HumanPlayer_SelectWeaponCategory
 * Module    : human
 * Signature : void HumanPlayer_SelectWeaponCategory(HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanPlayer_SelectWeaponCategory(HumanPlayer * humanPlayer)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;
  int32_t intValue2;
  GuestHumanPlayer *intValue2View = (GuestHumanPlayer *)igi_ptr((uintptr_t)(intValue2));
  int32_t weapon;
  int32_t intValue4;

  intValue2 = human;
  intValue4 = -1;
  if ((humanView->human.input[23] != 0.0) && (humanView->human.prevInput[23] == 0.0)) {
    intValue4 = 0;
  }
  if ((humanView->human.input[24] != 0.0) && (humanView->human.prevInput[24] == 0.0)) {
    intValue4 = 1;
  }
  if ((humanView->human.input[25] != 0.0) && (humanView->human.prevInput[25] == 0.0)) {
    intValue4 = 2;
  }
  if ((humanView->human.input[26] != 0.0) && (humanView->human.prevInput[26] == 0.0)) {
    intValue4 = 3;
  }
  if ((humanView->human.input[27] != 0.0) && (humanView->human.prevInput[27] == 0.0)) {
    intValue4 = 4;
  }
  if ((humanView->human.input[28] != 0.0) && (humanView->human.prevInput[28] == 0.0)) {
    intValue4 = 5;
  }
  if ((humanView->human.input[29] != 0.0) && (humanView->human.prevInput[29] == 0.0)) {
    intValue4 = 6;
  }
  if ((humanView->human.input[30] != 0.0) && (humanView->human.prevInput[30] == 0.0)) {
    intValue4 = 7;
  }
  if ((humanView->human.input[31] == 0.0) || (humanView->human.prevInput[31] != 0.0)) {
    if (intValue4 == -1) {
      return;
    }
  }
  else {
    intValue4 = 8;
  }
  if (intValue4 != humanView->weaponCategory) {
    humanView->weaponCycle = 0;
  }
  human = 0;
  if (0 < (int32_t)(&globalData_0056e0a0)[intValue4 * 9]) {
    while( true ) {
      weapon = intValue2View->weaponCycle + 1;
      intValue1 = (&globalData_0056e0a4)[intValue2View->weaponCycle + intValue4 * 9];
      intValue2View->weaponCycle = weapon;
      if ((int32_t)(&globalData_0056e0a0)[intValue4 * 9] <= weapon) {
        intValue2View->weaponCycle = 0;
      }
      weapon = Task_FindWeapon((void *)(uintptr_t)(intValue2), (int)(intValue1));
      if (weapon != 0) break;
      human = human + 1;
      if ((int32_t)(&globalData_0056e0a0)[intValue4 * 9] <= human) {
        intValue2View->weaponCategory = intValue4;
        return;
      }
    }
    intValue2View->human.input[13] = (float)intValue1;
  }
  intValue2View->weaponCategory = intValue4;
  return;

}
