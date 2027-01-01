/*
 * Project I.G.I. (2000) - decompiled function 00444420
 *
 * Name      : Cabinet_Create
 * Module    : world
 * Signature : void Cabinet_Create(Cabinet * cabinet)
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

void Cabinet_Create(Cabinet * cabinet)
{
  int32_t count = (int32_t)igi_guest_addr((const void *)(cabinet));
  GuestCabinet *self = (GuestCabinet *)igi_ptr((uintptr_t)(cabinet));
  float floatValue1;
  uint32_t taskList0;
  long double radius;
  uint32_t localVar_20;
  uint32_t localVar_1c;
  uint32_t localVar_18;
  uint32_t localVar_14;
  uint32_t localVar_10;
  uint32_t localVar_c;

  localVar_20 = 0;
  localVar_1c = 0;
  localVar_18 = 0;
  localVar_14 = 0;
  localVar_10 = 0;
  localVar_c = 0;
  taskList0 = Game_GetTaskList0();
  QTaskList_Add((QTaskList *)(uintptr_t)((QTaskList *)(taskList0)), (void *)(uintptr_t)((void *)0));
  RigidDynCubeObj_Init(globalData_00a44344,count,0);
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
  radius = (long double)VirModel_GetRadius(self->obj.model,1);
  DynCube_Add(globalData_00a44344,count,&localVar_20,(float)(radius * (long double)floatValue1));
  taskList0 = DynCubeObj_GetPosition(count);
  Sector_AddObject(self->obj.world,count,taskList0);
  memset(&self->place, 0, sizeof(GuestVec3d));
  self->yaw = 0;
  self->model[0] = 0;
  self->opening = 0;
  self->closing = 0;
  self->inUse = 0;
  self->lastInUse = 0;
  self->useTick = 0;
  self->searched = 0;
  self->registered = 0;
  self->searchTime = igi_bits_float(0x40800000u);
  self->moving = 0;
  return;

}
