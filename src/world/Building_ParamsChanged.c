/*
 * Project I.G.I. (2000) - decompiled function 00448890
 *
 * Name      : Building_ParamsChanged
 * Module    : world
 * Signature : void Building_ParamsChanged(Building * building)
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

void Building_ParamsChanged(Building * building)
{
  int32_t valueB = (int32_t)igi_guest_addr((const void *)(building));
  GuestBuilding *self = (GuestBuilding *)igi_ptr((uintptr_t)(building));
  float floatValue1;
  uint32_t world;
  long double radius;

  SectorObject_SetModel((SectorObject *)(uintptr_t)(valueB), (const char *)(uintptr_t)(self->model));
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
  world = Game_GetWorld(valueB,(int64_t)(uintptr_t)&self->pos,(float)(radius * (long double)floatValue1));
  DynCube_Move(world);
  SectorObject_SetMatrix((SectorObject *)(uintptr_t)(valueB), &self->matrix);
  SectorObject_Update((SectorObject *)(uintptr_t)(valueB));
  return;

}
