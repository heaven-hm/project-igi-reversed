/*
 * Project I.G.I. (2000) - decompiled function 0048EB60
 *
 * Name      : AIFallFlat_Update
 * Module    : ai
 * Signature : void AIFallFlat_Update(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AIFallFlat_Update(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  int32_t frames;
  int32_t stackInt_8;

  intValue1 = self->param;
  frames = Flow_GetFrames();
  Debug_Log
            ((int32_t)igi_guest_addr(ai),0xffffffff,string_Fall_flat_d_00541c7c,*(int32_t *)(intValue1 + 0xc) - frames);
  HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(2), (float)(0x3f800000));
  if (*(int32_t *)(intValue1 + 0xc) < 0) {
    frames = Flow_GetFrames();
    stackInt_8 = (int32_t)(int64_t)ROUND(*(float *)(intValue1 + 8) * -30.0);
    *(int32_t *)(intValue1 + 0xc) = frames - stackInt_8;
  }
  frames = Flow_GetFrames();
  if (*(int32_t *)(intValue1 + 0xc) < frames) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
  }
  return;

}
