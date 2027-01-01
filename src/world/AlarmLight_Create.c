/*
 * Project I.G.I. (2000) - decompiled function 0043A0E0
 *
 * Name      : AlarmLight_Create
 * Module    : world
 * Signature : void AlarmLight_Create(AlarmLight * alarmLight)
 * Evidence  : CFG gate PASS, structural score 0.875, confidence 5/6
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

void AlarmLight_Create(AlarmLight * alarmLight)
{
  int32_t alphaAngle = (int32_t)igi_guest_addr((const void *)(alarmLight));
  GuestAlarmLight *self = (GuestAlarmLight *)igi_ptr((uintptr_t)(alarmLight));
  float floatValue1;
  uint32_t position;
  uint8_t * uintPtr3;
  int32_t intValue4;
  uint32_t * uintPtr5;
  uint32_t * uintPtr6;
  long double radius;

  RigidDynCubeObj_Init(globalData_00a44344,alphaAngle,0);
  memset(&self->place, 0, sizeof(GuestVec3d));
  if (self->object.scale[1] <= self->object.scale[2]) {
    floatValue1 = self->object.scale[2];
  }
  else {
    floatValue1 = self->object.scale[1];
  }
  if (self->object.scale[0] <= floatValue1) {
    if (self->object.scale[1] <= self->object.scale[2]) {
      floatValue1 = self->object.scale[2];
    }
    else {
      floatValue1 = self->object.scale[1];
    }
  }
  else {
    floatValue1 = self->object.scale[0];
  }
  radius = (long double)VirModel_GetRadius(self->object.model,1);
  DynCube_Add(globalData_00a44344,alphaAngle,(uint32_t)igi_guest_addr(&self->place),(float)(radius * (long double)floatValue1));
  position = DynCubeObj_GetPosition(alphaAngle);
  Sector_AddObject(self->object.world,alphaAngle,position);
  memset(&self->placeMatrix, 0, sizeof(Matrix));
  self->placeMatrix.m[0] = 1.0f;
  self->placeMatrix.m[4] = 1.0f;
  self->placeMatrix.m[8] = 1.0f;
  memcpy(&self->object.matrix, &self->placeMatrix, sizeof(Matrix));
  memset(self->offModel, 0, sizeof self->offModel + sizeof self->onModel + sizeof self->deadModel);
  memset(self->onSound, 0, sizeof self->onSound + sizeof self->deadSound);
  self->isOn = 0;
  self->isDestroyed = 0;
  self->registered = 0;
  VarString_Init((VarString *)&self->condition);
  self->sound = 0;
  position = Game_GetTaskList3();
  QTaskList_Add((QTaskList *)(uintptr_t)((QTaskList *)(position)), (void *)(uintptr_t)((void *)0));
  return;

}
