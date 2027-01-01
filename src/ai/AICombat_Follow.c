/*
 * Project I.G.I. (2000) - decompiled function 0048C860
 *
 * Name      : AICombat_Follow
 * Module    : ai
 * Signature : void AICombat_Follow(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AICombat_Follow(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  int32_t * valueA = (int32_t *)igi_ptr((uintptr_t)(aiAction));
  int32_t * ptrVal1;
  char charValue2;
  int32_t state;
  double stackDouble_30;
  double stackDouble_28;
  double stackDouble_20;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  ptrVal1 = valueA;
  state = valueA[10];
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Combat_Follow_005418cc);
  ai->ctrl26 = 0x3f800000;
  AICombat_Update((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(state + 8));
  if (ai->seen == 0) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)(ptrVal1));
    return;
  }
  if (ai->followNode == -1) {
    AIAction_SetStep((int32_t)igi_guest_addr(ai),ptrVal1,ptrVal1[7],0);
    return;
  }
  HumanAI_SetRun((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
  Debug_Log
            ((int32_t)igi_guest_addr(ai),0xffffffff,string_Tracking_target_at_node_d_005418b0,
             ai->followNode);
  if (ai->targetMoved != '\0') {
    valueA = (int32_t *)0x0;
    AICombat_FindCover(&valueA,(int32_t)igi_guest_addr(ai),*(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(ai) + 0x3de4) + 0x29),5);
    if ((valueA != (int32_t *)0x0) && (*valueA != *(int32_t *)(uintptr_t)(int64_t)(((int32_t)igi_guest_addr(ai) + 0x3e2c)))) {
      ai->followNode = *valueA;
      *(uint32_t *)(state + 0x20) = 0;
    }
    ai->targetMoved = 0;
  }
  charValue2 = HumanAI_RunTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(ai->followNode), (const Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3eb0), (char)(0));
  if (charValue2 != '\0') {
    ai->followNode = 0xffffffff;
    AIAction_SetStep((int32_t)igi_guest_addr(ai),ptrVal1,ptrVal1[7],0);
    AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0xffffffff));
    return;
  }
  if (*(char *)(*(int32_t *)((int32_t)igi_guest_addr(ai) + 0x3de4) + 0x29) != '\0') {
    state = ai->target;
    stackDouble_30 = *(double *)(state + 0x110) - ai->viewPosX;
    stackDouble_28 = *(double *)(state + 0x118) - ai->viewPosY;
    stackDouble_20 = *(double *)(state + 0x120) - ai->viewPosZ;
    stackDouble_18 = (double)ai->viewView1;
    stackDouble_10 = (double)ai->viewView4;
    stackDouble_8 = (double)ai->viewView7;
    Vec3d_Normalize((Vec3d *)(uintptr_t)(&stackDouble_30));
    if (0.96 < stackDouble_18 * stackDouble_30 + stackDouble_10 * stackDouble_28 + stackDouble_8 * stackDouble_20) {
      state = AITarget_CountState((AITarget *)(uintptr_t)(ai->target), (int)(0));
      if (3 < state) {
        state = AITarget_GetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
        if (state != 0) {
          AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(2));
          return;
        }
      }
      ai->ctrl6 = 0x3f800000;
      AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0));
      return;
    }
  }
  AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0xffffffff));
  return;

}
