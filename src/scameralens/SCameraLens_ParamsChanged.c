/*
 * Project I.G.I. (2000) - decompiled function 004420D0
 *
 * Name      : SCameraLens_ParamsChanged
 * Module    : scameralens
 * Signature : void SCameraLens_ParamsChanged(SCameraLens * sCameraLens)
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

void SCameraLens_ParamsChanged(SCameraLens * sCameraLens)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  float floatValue1;
  int32_t intValue2;
  int32_t find;
  uint32_t position;
  double * doublePtr5;
  uint32_t * uintPtr6;
  uint32_t * uintPtr7;
  long double radius;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  GuestSCamera *scamera = (GuestSCamera *)igi_ptr((uintptr_t)(lens->camera));
  find = VirModel_Find((const char *)&scamera->lensModel[0]);
  if (find != 0) {
    RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)((int32_t)igi_guest_addr(lens)), (void **)(uintptr_t)(find));
  }
  Model_GetPoint((int *)(uintptr_t)(&stackDouble_18), (ModelTask *)(uintptr_t)(lens->camera), (int)(0));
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
  radius = (long double)VirModel_GetRadius(lens->object.model);
  DynCube_Move
            (lens->object.world,(int32_t)igi_guest_addr(lens),&stackDouble_18,(float)(radius * (long double)floatValue1));
  position = DynCubeObj_GetPosition((int32_t)igi_guest_addr(lens));
  Sector_MoveObject(lens->object.world,(int32_t)igi_guest_addr(lens),position);
  position = *(const uint32_t *)&scamera->pitch;
  lens->pitch = scamera->pitch;
  Matrix_SetEuler
            ((Matrix *)&lens->object.matrix, (float)(position), (float)(0), (float)(scamera->yaw + scamera->yawOffset));
  Model_GetPoint((int *)(uintptr_t)(&stackDouble_18), (ModelTask *)(uintptr_t)((int32_t)igi_guest_addr(lens)), (int)(1));
  stackDouble_18 = stackDouble_18 + lens->object.pos.x;
  stackDouble_10 = stackDouble_10 + lens->object.pos.y;
  stackDouble_8 = stackDouble_8 + lens->object.pos.z;
  doublePtr5 = &stackDouble_18;
  uintPtr6 = (uint32_t *)&lens->eye.pos.x;
  for (find = 6; find != 0; find = find + -1) {
    *uintPtr6 = *(uint32_t *)doublePtr5;
    doublePtr5 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr5 + 4));
    uintPtr6 = uintPtr6 + 1;
  }
  uintPtr6 = (uint32_t *)&lens->object.matrix.m[0];
  uintPtr7 = (uint32_t *)&lens->eye.matrix.m[0];
  for (find = 10; find != 0; find = find + -1) {
    *uintPtr7 = *uintPtr6;
    uintPtr6 = uintPtr6 + 1;
    uintPtr7 = uintPtr7 + 1;
  }
  lens->eye.halfX = (double)((float)((int32_t)scamera->fovX / 2) * 0.017453292)
  ;
  lens->eye.halfY = (double)((float)((int32_t)scamera->fovY / 2) * 0.017453292)
  ;
  lens->eye.range = (double)(scamera->range * 4096.0);
  return;

}
