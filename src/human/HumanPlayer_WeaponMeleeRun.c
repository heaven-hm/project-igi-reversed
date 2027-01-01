/*
 * Project I.G.I. (2000) - decompiled function 0040FA80
 *
 * Name      : HumanPlayer_WeaponMeleeRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponMeleeRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_WeaponMeleeRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  uint32_t uintValue1;
  CodePointer * charPtr2;
  uint32_t get;
  uint8_t stackBytes_8 [8];

  get = WeaponSlots_Get((Task **)(uintptr_t)(human + 0x4c4), (int)(0));
  Weapon_GetType((void *)(uintptr_t)(get));
  Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(stackBytes_8));
  if ((humanView->human.input[6] != 0.0) && (humanView->human.meleeCount < 3)) {
    humanView->human.fire = 1;
  }
  uintValue1 = stateMachineView->input;
  if (humanView->human.fired != '\0') {
    HumanPlayer_SetWeaponAnim((HumanPlayer *)(uintptr_t)(human), (int)(8));
    humanView->human.meleeCount = humanView->human.meleeCount + 1;
  }
  if ((uintValue1 & 1) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 1;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 4);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
  }
  return;

}
