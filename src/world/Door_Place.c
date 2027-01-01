/*
 * Project I.G.I. (2000) - decompiled function 00446290
 *
 * Name      : Door_Place
 * Module    : world
 * Signature : void Door_Place(Door * door)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Door_Place(Door * door)
{
  int32_t data = (int32_t)igi_guest_addr((const void *)(door));
  GuestDoor *self = (GuestDoor *)igi_ptr((uintptr_t)(door));
  float floatValue1;
  float floatValue2;
  uint32_t world;
  long double radius;
  double localVar_18;
  double localVar_10;
  double localVar_8;

  floatValue1 = self->slide[0] * self->slidePos * 4096.0;
  floatValue2 = self->slide[1] * self->slidePos * 4096.0;
  localVar_18 = (double)(self->base.m[0] * floatValue1 + self->base.m[1] * floatValue2) +
             self->place.x;
  localVar_10 = (double)(self->base.m[3] * floatValue1 + self->base.m[4] * floatValue2) +
             self->place.y;
  localVar_8 = (double)(self->base.m[6] * floatValue1 + self->base.m[7] * floatValue2 +
                    (float)self->place.z);
  if (self->obj.scale[1] <= self->obj.scale[2]) {
    floatValue1 = self->obj.scale[2];
  }
  else {
    floatValue1 = self->obj.scale[1];
  }
  if (self->obj.scale[0] <= floatValue1) {
    if (self->obj.scale[1] <= self->obj.scale[2]) {
      floatValue1 = self->obj.scale[2];
    }
    else {
      floatValue1 = self->obj.scale[1];
    }
  }
  else {
    floatValue1 = self->obj.scale[0];
  }
  radius = (long double)VirModel_GetRadius(self->obj.model);
  world = Game_GetWorld(data,&localVar_18,(float)(radius * (long double)floatValue1));
  DynCube_Move(world);
  return;

}
