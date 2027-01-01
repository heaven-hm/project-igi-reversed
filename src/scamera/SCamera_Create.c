/*
 * Project I.G.I. (2000) - decompiled function 004423F0
 *
 * Name      : SCamera_Create
 * Module    : scamera
 * Signature : void SCamera_Create(SCamera * sCamera)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"
#include "../us_guest_types.h"

void SCamera_Create(SCamera * sCamera)
{
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(sCamera));
  float floatValue1;
  uint8_t uintValue2;
  uint32_t position;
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
  AIDetection_Add((void *)(uintptr_t)((int32_t)igi_guest_addr(camera)));
  RigidDynCubeObj_Init(g_terrain,(int32_t)igi_guest_addr(camera),0);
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
  DynCube_Add(g_terrain,(int32_t)igi_guest_addr(camera),&localVar_20,(float)(radius * (long double)floatValue1));
  position = DynCubeObj_GetPosition((int32_t)igi_guest_addr(camera));
  Sector_AddObject(camera->object.world,(int32_t)igi_guest_addr(camera),position);
  camera->place.x = 0.0;
  camera->place.y = 0.0;
  camera->place.z = 0.0;
  camera->yaw = 0.0f;
  *(uint32_t *)&camera->model[0] = globalData_0053c64c;
  *(uint32_t *)&camera->model[4] = globalData_0053c650;
  camera->model[8] = globalData_0053c654;
  camera->pitch = 0.0f;
  camera->yawOffset = 0.0f;
  *(uint32_t *)&camera->lensModel[0] = globalData_0053c640;
  *(uint32_t *)&camera->lensModel[4] = globalData_0053c644;
  camera->lensModel[8] = globalData_0053c648;
  *(uint32_t *)&camera->brokenModel[0] = globalData_0053c634;
  position = globalData_0053c638;
  *(uint32_t *)&camera->brokenModel[4] = globalData_0053c638;
  uintValue2 = globalData_0053c63c;
  camera->wait = 1.0f;
  camera->range = 10.0f;
  camera->brokenModel[8] = uintValue2;
  camera->yawMin = 0x2d;
  camera->yawMax = 0x2d;
  camera->turnSpeed = 0x2d;
  camera->fovX = 0x5a;
  camera->fovY = 0x5a;
  position = Task_New((int32_t)igi_guest_addr(camera),((uint32_t)(((uint64_t)((int16_t)((uint32_t)position >> 0x10)) << 16) | ((uint64_t)(g_lens_type) & 0xFFFFULL))),0);
  camera->lens = position;
  camera->alarm = 0;
  camera->on = 0;
  camera->detect = 0;
  camera->lastDetect = 0;
  camera->detectTime = 0;
  camera->exploded = 0;
  camera->registered = 0;
  VarString_Init((VarString *)&camera->condition);
  return;

}
