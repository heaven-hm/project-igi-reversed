/*
 * Project I.G.I. (2000) - decompiled function 00437AD0
 *
 * Name      : Smoke_Move
 * Module    : fx
 * Signature : void Smoke_Move(Smoke * smoke, MoveArg * moveArg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void Smoke_Move(Smoke * smoke, MoveArg * moveArg)
{
  rt_native_method_enter(0x00437AD0u, "Smoke_Move", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(smoke)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(moveArg)));
  GuestSmoke *self = (GuestSmoke *)igi_ptr((uintptr_t)smoke);
  GuestMoveArg *arg = (GuestMoveArg *)igi_ptr((uintptr_t)moveArg);
  GuestVec3d *delta = (GuestVec3d *)igi_ptr((uintptr_t)arg->pos);
  GuestVec3f *factors = (GuestVec3f *)igi_ptr((uintptr_t)arg->matrix);
  __typeof__(1.0) row0;
  __typeof__(1.0) row1;
  __typeof__(1.0) row2;

  __typeof__(1.0) axisX = self->axes.x;
  __typeof__(1.0) axisY = self->axes.y;
  __typeof__(1.0) axisZ = self->axes.z;
  __typeof__(1.0) factorX;
  __typeof__(1.0) factorY;
  __typeof__(1.0) factorZ;

  factorX = (__typeof__(1.0))factors[0].x;
  factorY = (__typeof__(1.0))factors[0].y;
  factorZ = (__typeof__(1.0))factors[0].z;
  row0 = (factorZ * axisZ + factorY * axisY) + factorX * axisX;
  factorX = (__typeof__(1.0))factors[1].x;
  factorY = (__typeof__(1.0))factors[1].y;
  factorZ = (__typeof__(1.0))factors[1].z;
  row1 = (factorZ * axisZ + factorY * axisY) + factorX * axisX;
  factorX = (__typeof__(1.0))factors[2].x;
  factorY = (__typeof__(1.0))factors[2].y;
  factorZ = (__typeof__(1.0))factors[2].z;
  row2 = (factorZ * axisZ + factorY * axisY) + factorX * axisX;
  self->position.x = row0;
  self->position.y = row1;
  self->position.z = row2;
  self->position.x = delta->x + self->position.x;
  self->position.y = delta->y + self->position.y;
  self->position.z = delta->z + self->position.z;
  return;
}
