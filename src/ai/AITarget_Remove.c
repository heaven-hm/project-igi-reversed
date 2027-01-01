/*
 * Project I.G.I. (2000) - decompiled function 004512A0
 *
 * Name      : AITarget_Remove
 * Module    : ai
 * Signature : void AITarget_Remove(AITarget * aiTarget, HumanAI * humanAI, char character)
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

void AITarget_Remove(AITarget * aiTarget, HumanAI * humanAI, char character)
{
  rt_native_method_enter(0x004512A0u, "AITarget_Remove", 3u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(aiTarget)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanAI)), (uint64_t)(uint32_t)(character));
  GuestAITarget *self = (GuestAITarget *)igi_ptr((uintptr_t)(aiTarget));
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  int32_t count = (int32_t)(character);
  int32_t intValue1;
  int32_t intValue2;
  int32_t * ptrVal3;

  intValue1 = self->count;
  if (intValue1 == 1) {
    self->count = 0;
    AITarget_Free(((AITarget *)self));
    return;
  }
  intValue2 = 0;
  if (0 < intValue1) {
    ptrVal3 = (int32_t *)igi_ptr((uintptr_t)((int32_t)igi_guest_addr(self) + 0x10));
    while (*ptrVal3 != ai->humanTask) {
      intValue2 = intValue2 + 1;
      ptrVal3 = ptrVal3 + 1;
      if (intValue1 <= intValue2) {
        return;
      }
    }
    self->count = intValue1 + -1;
    *((uint32_t *)igi_ptr((uintptr_t)(((int32_t)igi_guest_addr(self) + 0x10 + intValue2 * 4)))) = *((uint32_t *)igi_ptr((uintptr_t)(((int32_t)igi_guest_addr(self) + 0x10 + (intValue1 + -1) * 4))))
    ;
    *((uint32_t *)igi_ptr((uintptr_t)(((int32_t)igi_guest_addr(self) + 0x90 + intValue2 * 4)))) =
         *((uint32_t *)igi_ptr((uintptr_t)(((int32_t)igi_guest_addr(self) + 0x90 + self->count * 4))));
    if (count != '\0') {
      self->removed = self->removed + 1;
    }
  }
  return;

}
