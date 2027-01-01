/*
 * Project I.G.I. (2000) - decompiled function 0043DDB0
 *
 * Name      : Elevator_ParamsChanged
 * Module    : world
 * Signature : void Elevator_ParamsChanged(Elevator * elevator, char * text)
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

void Elevator_ParamsChanged(Elevator * elevator, char * text)
{
  int32_t entry = (int32_t)igi_guest_addr((const void *)(elevator));
  GuestElevator *self = (GuestElevator *)igi_ptr((uintptr_t)(elevator));
  char * arg = (char *)igi_ptr((uintptr_t)(text));
  float floatValue1;
  uint32_t find;
  int32_t intValue3;
  uint32_t * uintPtr4;
  uint32_t * uintPtr5;
  int32_t intValue6;
  uint32_t * uintPtr7;
  long double length;

  find = VirModel_Find((const char *)(uintptr_t)(self->model));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(entry), (void **)(uintptr_t)(find));
  memcpy(&self->obj.matrix, &self->placeMatrix, sizeof(Matrix));
  self->lastFloorPos = self->floorPos;
  self->restTicks = 0;
  self->speed = 0;
  for (intValue3 = 0; intValue3 < 10; intValue3 = intValue3 + 1) {
    VarString_Bind((VarString *)&self->wantedFloor[intValue3], (Task *)(uintptr_t)(entry));
  }
  VarString_Bind((VarString *)&self->down, (Task *)(uintptr_t)(entry));
  VarString_Bind((VarString *)&self->up, (Task *)(uintptr_t)(entry));
  VarString_Bind((VarString *)&self->move, (Task *)(uintptr_t)(entry));
  length = (long double)SplineObj_GetLength(self->graph);
  floatValue1 = (float)length;
  self->height = self->startHeight;
  if (self->startHeight < 0.0) {
    self->height = 0;
  }
  if (floatValue1 < self->startHeight) {
    self->height = floatValue1;
  }
  Elevator_UpdatePlace((Elevator *)(uintptr_t)(entry));
  if ((arg != (char *)0x0) && (*arg != '\0')) {
    memcpy(&self->lastPos, &self->obj.pos, sizeof(GuestVec3d));
    memcpy(&self->lastMatrix, &self->obj.matrix, sizeof(Matrix));
  }
  memcpy(&self->lastPos, &self->obj.pos, sizeof(GuestVec3d));
  memcpy(&self->lastMatrix, &self->obj.matrix, sizeof(Matrix));
  _globalData_0057c0ec = floatValue1;
  self->isStarting = 0;
  self->isStopping = 0;
  self->lastMove = 1;
  return;

}
