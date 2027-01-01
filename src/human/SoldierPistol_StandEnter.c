/*
 * Project I.G.I. (2000) - decompiled function 00457950
 *
 * Name      : SoldierPistol_StandEnter
 * Module    : human
 * Signature : void SoldierPistol_StandEnter(SoldierSM * soldierStateMachine, Soldier * soldier)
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

void SoldierPistol_StandEnter(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;

  humanView->human.crouch = 0;
  humanView->human.unk696 = 0;
  if (humanView->idleAnim == -1) {
    Human_PlayAnimSlot((Human *)(uintptr_t)(human), (int)(stateMachineView->state), (float)(0));
    *(CodePointer **)(stateMachine + 0x14) = SoldierPistol_StandUpdate;
    return;
  }
  intValue1 = Anim_Exists((BoneObj *)(uintptr_t)(human + 0x68), (int)(0), (int)(humanView->idleAnim));
  if (intValue1 == 0) {
    Warning_Show((const char *)(uintptr_t)(string_Animation_d_not_found_0053e628), humanView->idleAnim);
    Human_PlayAnimSlot((Human *)(uintptr_t)(human), (int)(stateMachineView->state), (float)(0));
    *(CodePointer **)(stateMachine + 0x14) = SoldierPistol_StandUpdate;
    return;
  }
  Anim_Play(human + 0x68,0,humanView->idleAnim,0,0);
  *(CodePointer **)(stateMachine + 0x14) = SoldierPistol_StandUpdate;
  return;

}
