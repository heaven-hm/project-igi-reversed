/*
 * Project I.G.I. (2000) - decompiled function 004452F0
 *
 * Name      : Switch_ParamsChanged
 * Module    : world
 * Signature : void Switch_ParamsChanged(Switch * switch2)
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

void Switch_ParamsChanged(Switch * switch2)
{
  int32_t text = (int32_t)igi_guest_addr((const void *)(switch2));
  GuestSwitch *self = (GuestSwitch *)igi_ptr((uintptr_t)(switch2));
  float floatValue1;
  uint8_t uintValue2;
  uint32_t find;
  int32_t intValue4;
  uint32_t * uintPtr5;
  uint32_t * uintPtr6;
  long double radius;

  find = VirModel_Find((const char *)(uintptr_t)(self->models[0]));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(text), (void **)(uintptr_t)(find));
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
  DynCube_Move(self->obj.world,text,(uint32_t)igi_guest_addr(&self->place),(float)(radius * (long double)floatValue1));
  find = DynCubeObj_GetPosition(text);
  Sector_MoveObject(self->obj.world,text,find);
  uintValue2 = self->isOn;
  memcpy(&self->obj.matrix, &self->matrix, sizeof(Matrix));
  self->isLastOn = uintValue2;
  VarString_Bind((VarString *)&self->onExpr, (Task *)(uintptr_t)(text));
  Switch_UpdateLocal((Switch *)(uintptr_t)(text));
  return;

}
