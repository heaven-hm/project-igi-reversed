/*
 * Project I.G.I. (2000) - decompiled function 004415C0
 *
 * Name      : SCameraLens_Create
 * Module    : scameralens
 * Signature : void SCameraLens_Create(SCameraLens * sCameraLens)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scameralens.h"
#include "../us_guest_types.h"

void SCameraLens_Create(SCameraLens * sCameraLens)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  float floatValue1;
  uint32_t taskList3;
  uint32_t maskType;
  uint32_t detectMask;
  long double radius;
  uint32_t stackUint_18;
  uint32_t stackUint_14;
  uint32_t stackUint_10;
  uint32_t stackUint_c;
  uint32_t stackUint_8;
  uint32_t stackUint_4;

  stackUint_18 = 0;
  stackUint_14 = 0;
  stackUint_10 = 0;
  stackUint_c = 0;
  stackUint_8 = 0;
  stackUint_4 = 0;
  taskList3 = Game_GetTaskList3();
  QTaskList_Add((QTaskList *)(uintptr_t)((QTaskList *)(taskList3)), (void *)(uintptr_t)(sCameraLens));
  QTaskList_Add((QTaskList *)(uintptr_t)(g_lens_list), (void *)(uintptr_t)((int32_t)igi_guest_addr(lens)));
  taskList3 = Game_GetWorld((int32_t)igi_guest_addr(lens),0);
  RigidDynCubeObj_Init(taskList3);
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
  taskList3 = Game_GetWorld((int32_t)igi_guest_addr(lens),&stackUint_18,(float)(radius * (long double)floatValue1));
  DynCube_Add(taskList3);
  taskList3 = DynCubeObj_GetPosition((int32_t)igi_guest_addr(lens));
  Sector_AddObject(lens->object.world,(int32_t)igi_guest_addr(lens),taskList3);
  lens->camera = lens->object.task.parent;
  lens->pitch = 0.0f;
  lens->yaw = 0.0f;
  lens->yawTarget = 0.0f;
  lens->wait = 0;
  lens->dir = 0;
  maskType = Human_GetMaskType(4,8);
  detectMask = SCamera_GetDetectMask();
  AIDetector_Init((int32_t)igi_guest_addr(lens) + 0x188,1,6,maskType | detectMask);
  lens->target = 0;
  lens->lost = 0;
  lens->moveSound = 0;
  lens->beep = 0;
  lens->beepLoop = 0;
  lens->damage = 0.0f;
  lens->maxDamage = 0.5f;
  lens->explode = 0;
  lens->blinkWait = 0;
  lens->blink = 0;
  lens->frameWait = 0;
  lens->frame = 0;
  return;

}
