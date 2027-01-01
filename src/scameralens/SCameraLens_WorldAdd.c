/*
 * Project I.G.I. (2000) - decompiled function 004432F0
 *
 * Name      : SCameraLens_WorldAdd
 * Module    : scameralens
 * Signature : void SCameraLens_WorldAdd(SCameraLens * sCameraLens, void ** dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scameralens.h"
#include "../us_guest_types.h"

void SCameraLens_WorldAdd(SCameraLens * sCameraLens, void ** dataPtr)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  int32_t arg = (int32_t)igi_guest_addr((const void *)(dataPtr));
  float floatValue1;
  int32_t intValue2;
  int32_t * ptrVal3;
  uint32_t position;
  uint32_t event0;
  uint32_t * uintPtr6;
  long double radius;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  GuestSCamera *scamera = (GuestSCamera *)igi_ptr((uintptr_t)(lens->camera));
  Model_GetPoint((int *)(uintptr_t)(&stackDouble_18), (ModelTask *)(uintptr_t)(intValue2), (int)(0));
  stackDouble_18 = stackDouble_18 + scamera->object.pos.x;
  stackDouble_10 = stackDouble_10 + scamera->object.pos.y;
  stackDouble_8 = stackDouble_8 + scamera->object.pos.z;
  if (lens->object.scale[1] <= lens->object.scale[2]) {
    floatValue1 = lens->object.scale[2];
  }
  else {
    floatValue1 = lens->object.scale[1];
  }
  if (lens->object.scale[0] <= floatValue1) {
    if (lens->object.scale[1] <= lens->object.scale[2]) {
      floatValue1 = lens->object.scale[2];
    }
    else {
      floatValue1 = lens->object.scale[1];
    }
  }
  else {
    floatValue1 = lens->object.scale[0];
  }
  radius = (long double)VirModel_GetRadius(lens->object.model,1);
  DynCube_Add(*(uint32_t *)(arg + 4),(int32_t)igi_guest_addr(lens),&stackDouble_18,(float)(radius * (long double)floatValue1));
  position = DynCubeObj_GetPosition((int32_t)igi_guest_addr(lens));
  Sector_AddObject(lens->object.world,(int32_t)igi_guest_addr(lens),position);
  uintPtr6 = lens->object.task.head;
  if ((*uintPtr6 != 0) && (uintPtr6 != (uint32_t *)0x0)) {
    do {
      ptrVal3 = (int32_t *)*uintPtr6;
      if (ptrVal3 == (int32_t *)0x0) {
        event0 = 0;
      }
      else {
        event0 = -(uint32_t)(*ptrVal3 != 0) & (uint32_t)ptrVal3;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = event0;
      g_task_stack_top = g_task_stack_top + 1;
      event0 = World_GetEvent0();
      if ((CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]])(uintPtr6,arg)
        ;
      }
      g_task_stack_top = g_task_stack_top + -1;
      uintPtr6 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
    } while (uintPtr6 != (uint32_t *)0x0);
  }
  return;

}
