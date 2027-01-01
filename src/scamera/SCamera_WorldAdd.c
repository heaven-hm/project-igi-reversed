/*
 * Project I.G.I. (2000) - decompiled function 004434F0
 *
 * Name      : SCamera_WorldAdd
 * Module    : scamera
 * Signature : void SCamera_WorldAdd(SCamera * sCamera, void ** dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"
#include "../us_guest_types.h"

void SCamera_WorldAdd(SCamera * sCamera, void ** dataPtr)
{
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(sCamera));
  int32_t arg = (int32_t)igi_guest_addr((const void *)(dataPtr));
  float floatValue1;
  int32_t * ptrVal2;
  uint32_t position;
  uint32_t event0;
  uint32_t * uintPtr5;
  long double radius;

  if (camera->object.scale[1] <= camera->object.scale[2]) {
    floatValue1 = camera->object.scale[2];
  }
  else {
    floatValue1 = camera->object.scale[1];
  }
  if (camera->object.scale[0] <= floatValue1) {
    if (camera->object.scale[1] <= camera->object.scale[2]) {
      floatValue1 = camera->object.scale[2];
    }
    else {
      floatValue1 = camera->object.scale[1];
    }
  }
  else {
    floatValue1 = camera->object.scale[0];
  }
  radius = (long double)VirModel_GetRadius(camera->object.model,1);
  DynCube_Add(*(uint32_t *)(arg + 4),(int32_t)igi_guest_addr(camera),(int32_t)(uintptr_t)&camera->place,(float)(radius * (long double)floatValue1));
  position = DynCubeObj_GetPosition((int32_t)igi_guest_addr(camera));
  Sector_AddObject(camera->object.world,(int32_t)igi_guest_addr(camera),position);
  uintPtr5 = camera->object.task.head;
  if ((*uintPtr5 != 0) && (uintPtr5 != (uint32_t *)0x0)) {
    do {
      ptrVal2 = (int32_t *)*uintPtr5;
      if (ptrVal2 == (int32_t *)0x0) {
        event0 = 0;
      }
      else {
        event0 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = event0;
      g_task_stack_top = g_task_stack_top + 1;
      event0 = World_GetEvent0();
      if ((CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]])(uintPtr5,arg)
        ;
      }
      g_task_stack_top = g_task_stack_top + -1;
      uintPtr5 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
    } while (uintPtr5 != (uint32_t *)0x0);
  }
  return;

}
