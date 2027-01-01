/*
 * Project I.G.I. (2000) - decompiled function 00457CB0
 *
 * Name      : SoldierPistol_State1Enter
 * Module    : human
 * Signature : void SoldierPistol_State1Enter(SoldierSM * soldierStateMachine, Soldier * soldier)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph-weak)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void SoldierPistol_State1Enter(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t param1 = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *param1View = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(param1));
  int32_t param2 = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *param2View = (GuestSoldier *)igi_ptr((uintptr_t)(param2));
  int32_t intValue1;
  int32_t intValue2;
  long double phase;
  long double length;

  intValue1 = param2 + 0x68;
  param2View->human.crouch = 0;
  param2View->human.unk696 = 0;
  phase = (long double)Anim_GetPhase((BoneObj *)(uintptr_t)(intValue1), (int)(0));
  Human_PlayAnimSlot((Human *)(uintptr_t)(param2), (int)(param1View->state), (float)(0));
  intValue2 = param1View->prev;
  if ((1 < intValue2) && ((intValue2 < 4 || (intValue2 == 0x11)))) {
    length = (long double)Anim_GetLength((BoneObj *)(uintptr_t)(intValue1), (int)(0));
    Anim_SetTime((BoneObj *)(uintptr_t)(intValue1), (int)(0), (float)((float)(length * (long double)(float)phase)));
  }
  *(CodePointer **)(param1 + 0x14) = SoldierPistol_State1Update;
  return;

}
