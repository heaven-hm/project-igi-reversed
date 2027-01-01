/*
 * Project I.G.I. (2000) - decompiled function 0048E270
 *
 * Name      : AIRunPanicking_Start
 * Module    : ai
 * Signature : void AIRunPanicking_Start(HumanAI * humanAI, AIAction * aiAction)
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

void AIRunPanicking_Start(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  int32_t intValue2;
  long double floatValue3;

  intValue1 = self->param;
  self->update = AIRunPanicking_Update;
  intValue2 = intValue1 + 8;
  *(uint32_t *)(intValue1 + 0x28) = 0xffffffff;
  floatValue3 = (long double)Vec3d_Distance((const Vec3d *)(uintptr_t)(intValue2), (const Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x20));
  if (floatValue3 <= (long double)*(double *)(intValue1 + 0x20) * (long double)4096.0) {
    if (0x3ff < *(int32_t *)(*(int32_t *)((int32_t)igi_guest_addr(ai) + 0x3b6c) + 0x5c)) {
      Warning_Show((const char *)(uintptr_t)(string_RunPanicking_stack_not_large_eno_00541b70));
      return;
    }
    int32_t valueA;
    AIGraph_FindNearest(&valueA,ai->graph,intValue2);
    if (valueA != 0) {
      AIGraph_Search((int32_t)igi_guest_addr(ai),valueA,10,AIRunPanicking_Check,intValue2);
    }
  }
  return;

}
