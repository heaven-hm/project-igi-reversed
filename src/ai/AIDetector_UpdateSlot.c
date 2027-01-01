/*
 * Project I.G.I. (2000) - decompiled function 004898D0
 *
 * Name      : AIDetector_UpdateSlot
 * Module    : ai
 * Signature : void AIDetector_UpdateSlot(AIDetector * aiDetector, AIDetectSlot * aiDetectSlot, Vec3d * pos, DetectView * detectView, Task * task)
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

void AIDetector_UpdateSlot(AIDetector * aiDetector, AIDetectSlot * aiDetectSlot, Vec3d * pos, DetectView * detectView, Task * task)
{
  int32_t data = (int32_t)igi_guest_addr((const void *)(aiDetector));
  GuestAIDetectSlot *self2 = (GuestAIDetectSlot *)igi_ptr((uintptr_t)(aiDetectSlot));
  uint32_t position = (uint32_t)igi_guest_addr((const void *)(pos));
  uint32_t view = (uint32_t)igi_guest_addr((const void *)(detectView));
  GuestTask *taskView = (GuestTask *)igi_ptr((uintptr_t)(task));
  char charValue1;
  uint8_t visible;
  long double floatValue3;

  if (self2->unk10 == 0) {
    charValue1 = AIView_Contains((DetectView *)(uintptr_t)(view), (Vec3d *)(uintptr_t)(position));
    if (charValue1 == '\0') {
      self2->unk28 = 0;
      self2->unk29 = 0;
    }
    else {
      self2->unk28 = 1;
    }
    self2->unk10 = *(int32_t *)(data + 4) + 1;
  }
  if (self2->unk28 != '\0') {
    if (self2->unk14 == 0) {
      visible = AIDetection_IsVisible((Task *)(uintptr_t)((int32_t)igi_guest_addr(self2)), (const Vec3d *)(uintptr_t)(view), (Task *)(uintptr_t)(*(int32_t *)(uintptr_t)(self2->unk8)), (const Vec3d *)(uintptr_t)(position));
      self2->unk29 = visible;
      self2->unk14 = *(int32_t *)(data + 8) + 1;
    }
    self2->unk14 = self2->unk14 + -1;
  }
  self2->unk10 = self2->unk10 + -1;
  floatValue3 = (long double)Vec3d_Distance((const Vec3d *)(uintptr_t)(view), (const Vec3d *)(uintptr_t)(position));
  self2->unk20 = (double)floatValue3;
  return;

}
