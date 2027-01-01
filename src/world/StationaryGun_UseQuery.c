/*
 * Project I.G.I. (2000) - decompiled function 00474E30
 *
 * Name      : StationaryGun_UseQuery
 * Module    : world
 * Signature : void StationaryGun_UseQuery(StatGun * statGun, UseQuery * useQuery)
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

void StationaryGun_UseQuery(StatGun * statGun, UseQuery * useQuery)
{
  int32_t object = (int32_t)igi_guest_addr((const void *)(statGun));
  int32_t quat = (int32_t)igi_guest_addr((const void *)(useQuery));
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;
  GuestStatGun *self = (GuestStatGun *)igi_ptr((uintptr_t)(statGun));
  GuestUseQuery *query = (GuestUseQuery *)igi_ptr((uintptr_t)(useQuery));

  if (self->used == '\0') {
    Model_GetPoint((int *)(uintptr_t)(&stackDouble_18), (ModelTask *)(uintptr_t)(object), (int)(0));
    stackDouble_18 = stackDouble_18 + self->obj.pos.x;
    stackDouble_10 = stackDouble_10 + self->obj.pos.y;
    stackDouble_8 = stackDouble_8 + self->obj.pos.z;
    if (0.0 <= (double)self->obj.matrix.m[1] * (query->pos.x - stackDouble_18) +
               (double)self->obj.matrix.m[4] * (query->pos.y - stackDouble_10) +
               (double)self->obj.matrix.m[7] * (query->pos.z - stackDouble_8)) {
      UseQuery_Consider(quat,object,&stackDouble_18);
    }
  }
  return;

}
