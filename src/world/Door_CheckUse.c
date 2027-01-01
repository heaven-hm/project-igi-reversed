/*
 * Project I.G.I. (2000) - decompiled function 00446B50
 *
 * Name      : Door_CheckUse
 * Module    : world
 * Signature : void Door_CheckUse(Door * door, UseQuery * useQuery)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Door_CheckUse(Door * door, UseQuery * useQuery)
{
  int32_t data = (int32_t)igi_guest_addr((const void *)(door));
  int32_t quat = (int32_t)igi_guest_addr((const void *)(useQuery));
  GuestDoor *self = (GuestDoor *)igi_ptr((uintptr_t)(door));
  GuestUseQuery *query = (GuestUseQuery *)igi_ptr((uintptr_t)(useQuery));
  double doubleValue1;
  double doubleValue2;
  double doubleValue3;
  char locked;
  double stackDouble_48;
  double stackDouble_40;
  double stackDouble_38;
  double stackDouble_30;
  double stackDouble_20;
  double stackDouble_10;
  double stackDouble_8;

  locked = Door_IsLocked((Door *)(uintptr_t)(data));
  if (locked != '\0') {
    locked = Door_IsLocked((Door *)(uintptr_t)(data));
    if (locked == '\0') {
      return;
    }
    locked = Door_IsPickable((Door *)(uintptr_t)(data));
    if (locked == '\0') {
      return;
    }
  }
  Model_GetPoint((int *)(uintptr_t)(&stackDouble_48), (ModelTask *)(uintptr_t)(data), (int)(0));
  stackDouble_48 = stackDouble_48 + self->obj.pos.x;
  stackDouble_40 = stackDouble_40 + self->obj.pos.y;
  stackDouble_38 = stackDouble_38 + self->obj.pos.z;
  doubleValue1 = query->pos.x - stackDouble_48;
  doubleValue3 = query->pos.y - stackDouble_40;
  doubleValue2 = query->pos.z - stackDouble_38;
  stackDouble_30 = (double)self->obj.matrix.m[0] * doubleValue1 +
              (double)self->obj.matrix.m[6] * doubleValue2 +
              (double)self->obj.matrix.m[3] * doubleValue3;
  stackDouble_20 = (double)self->obj.matrix.m[2] * doubleValue1 +
              (double)self->obj.matrix.m[8] * doubleValue2 +
              (double)self->obj.matrix.m[5] * doubleValue3;
  if ((((-4096.0 < stackDouble_30) && (stackDouble_30 < 1843.2)) && (-4096.0 < stackDouble_20)) &&
     (stackDouble_20 < 4096.0)) {
    UseQuery_Consider(quat,data,&stackDouble_48);
    stackDouble_10 = (double)(self->obj.matrix.m[3] * (float)stackDouble_30 +
                        self->obj.matrix.m[5] * (float)stackDouble_20);
    stackDouble_8 = (double)(self->obj.matrix.m[6] * (float)stackDouble_30 +
                       self->obj.matrix.m[8] * (float)stackDouble_20);
    stackDouble_48 = (double)(self->obj.matrix.m[0] * (float)stackDouble_30 +
                         self->obj.matrix.m[2] * (float)stackDouble_20 + (float)stackDouble_48);
    stackDouble_40 = stackDouble_10 + stackDouble_40;
    stackDouble_38 = stackDouble_8 + stackDouble_38;
    UseQuery_Consider(quat,data,&stackDouble_48);
  }
  return;

}
