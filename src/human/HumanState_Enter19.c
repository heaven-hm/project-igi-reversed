/*
 * Project I.G.I. (2000) - decompiled function 0040AB20
 *
 * Name      : HumanState_Enter19
 * Module    : human
 * Signature : void HumanState_Enter19(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanState_Enter19(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t param = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *paramView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(param));
  paramView->human.crouch = 1;
  Human_PlayAnimSlot((Human *)(uintptr_t)(param), (int)(stateMachineView->state), (float)(0x3e4ccccd));
  HumanPlayer_RequestWeaponAnim((HumanPlayer *)(uintptr_t)(param), (int)(4));
  *(CodePointer **)(stateMachine + 0x14) = HumanState_Update19;
  return;

}
