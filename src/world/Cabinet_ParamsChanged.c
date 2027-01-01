/*
 * Project I.G.I. (2000) - decompiled function 004446E0
 *
 * Name      : Cabinet_ParamsChanged
 * Module    : world
 * Signature : void Cabinet_ParamsChanged(Cabinet * cabinet, char * text)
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

void Cabinet_ParamsChanged(Cabinet * cabinet, char * text)
{
  int32_t count = (int32_t)igi_guest_addr((const void *)(cabinet));
  GuestCabinet *self = (GuestCabinet *)igi_ptr((uintptr_t)(cabinet));
  char * arg = (char *)igi_ptr((uintptr_t)(text));
  float floatValue1;
  int32_t * ptrVal2;
  uint32_t find;
  uint32_t changedEvent;
  uint32_t * uintPtr5;
  long double radius;

  find = VirModel_Find((const char *)(uintptr_t)(self->model));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(count), (void **)(uintptr_t)(find));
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
  DynCube_Move(self->obj.world,count,(uint32_t)igi_guest_addr(&self->place),(float)(radius * (long double)floatValue1));
  find = DynCubeObj_GetPosition(count);
  Sector_MoveObject(self->obj.world,count,find);
  Matrix_SetRotZ(&self->obj.matrix, (float)igi_float_bits(self->yaw));
  if (self->obj.attached != 0) {
    Task_Delete((Task *)(uintptr_t)(self->obj.attached));
  }
  find = MagicObjContainer_New((Task *)(uintptr_t)(0), (void *)(uintptr_t)(count));
  self->obj.attached = find;
  RigidDynCubeObj_CreateMagicObjs(find,count,count);
  if ((((arg == (char *)0x0) || (*arg == '\0')) &&
      (uintPtr5 = *(uint32_t **)(*(int32_t *)(count + 0xe8) + 8), *uintPtr5 != 0)) && (uintPtr5 != (uint32_t *)0x0))
  {
    do {
      ptrVal2 = (int32_t *)*uintPtr5;
      if (ptrVal2 == (int32_t *)0x0) {
        changedEvent = 0;
      }
      else {
        changedEvent = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[globalData_00afa7e0] = changedEvent;
      globalData_00afa7e0 = globalData_00afa7e0 + 1;
      changedEvent = Param_GetChangedEvent();
      if ((CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]])(uintPtr5,0);
      }
      globalData_00afa7e0 = globalData_00afa7e0 + -1;
      uintPtr5 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[globalData_00afa7e0]);
    } while (uintPtr5 != (uint32_t *)0x0);
  }
  return;

}
