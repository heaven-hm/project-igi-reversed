/*
 * Project I.G.I. (2000) - decompiled function 00445730
 *
 * Name      : Switch_OnEvent
 * Module    : world
 * Signature : uint32_t Switch_OnEvent(int32_t param1, int32_t param2)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : catalog (catalog-only)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

uint32_t Switch_OnEvent(int32_t param1, int32_t param2)
{
  float floatValue1;
  double stackDouble_30;
  double stackDouble_28;
  double stackDouble_20;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  GuestSwitch *self = (GuestSwitch *)igi_ptr((uintptr_t)param1);
  GuestUseQuery *query = (GuestUseQuery *)igi_ptr((uintptr_t)param2);

  if (self->isDestroyed == '\0') {
    Model_GetPoint((int *)(uintptr_t)(&stackDouble_30), (ModelTask *)(uintptr_t)(param1), (int)(0));
    stackDouble_30 = stackDouble_30 + self->obj.pos.x;
    stackDouble_28 = stackDouble_28 + self->obj.pos.y;
    stackDouble_20 = stackDouble_20 + self->obj.pos.z;
    stackDouble_18 = query->pos.x - stackDouble_30;
    stackDouble_10 = query->pos.y - stackDouble_28;
    stackDouble_8 = query->pos.z - stackDouble_20;
    floatValue1 = self->obj.matrix.m[0] * (float)stackDouble_18 +
            self->obj.matrix.m[3] * (float)stackDouble_10 +
            self->obj.matrix.m[6] * (float)stackDouble_8;
    if (0.0 < self->obj.matrix.m[1] * (float)stackDouble_18 +
              self->obj.matrix.m[4] * (float)stackDouble_10 +
              self->obj.matrix.m[7] * (float)stackDouble_8) {
      if (floatValue1 < 0.0) {
        floatValue1 = -floatValue1;
      }
      if (floatValue1 < 3072.0) {
        UseQuery_Consider(param2,param1,&stackDouble_30);
        return 0;
      }
    }
  }
  return 0;
}
