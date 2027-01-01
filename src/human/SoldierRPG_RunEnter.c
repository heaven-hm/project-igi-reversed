/*
 * Project I.G.I. (2000) - decompiled function 00455D10
 *
 * Name      : SoldierRPG_RunEnter
 * Module    : human
 * Signature : void SoldierRPG_RunEnter(SoldierSM * soldierStateMachine, Soldier * soldier)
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

void SoldierRPG_RunEnter(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;
  long double phase;
  long double length;

  intValue1 = human + 0x68;
  humanView->human.crouch = 0;
  humanView->human.unk696 = 0;
  phase = (long double)Anim_GetPhase((BoneObj *)(uintptr_t)(intValue1), (int)(0));
  Human_PlayAnimSlot((Human *)(uintptr_t)(human), (int)(stateMachineView->state), (float)(0));
  if (stateMachineView->prev == 1) {
    length = (long double)Anim_GetLength((BoneObj *)(uintptr_t)(intValue1), (int)(0));
    Anim_SetTime((BoneObj *)(uintptr_t)(intValue1), (int)(0), (float)((float)(length * (long double)(float)phase)));
  }
  *(CodePointer **)(stateMachine + 0x14) = SoldierRPG_RunUpdate;
  return;

}
