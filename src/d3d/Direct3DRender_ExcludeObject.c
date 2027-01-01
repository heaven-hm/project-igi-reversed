/*
 * Project I.G.I. (2000) - decompiled function 0049FEB0
 *
 * Name      : Direct3DRender_ExcludeObject
 * Module    : d3d
 * Signature : void Direct3DRender_ExcludeObject(ExcludeArg * excludeArg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"
#include "../us_guest_types.h"

void Direct3DRender_ExcludeObject(ExcludeArg * excludeArg)
{
  GuestExcludeArg * arg = (GuestExcludeArg *)igi_ptr((uintptr_t)(excludeArg));
  GuestVec3f * center;
  uint32_t * inside;
  float floatValue1;
  float floatValue2;
  float floatValue4;
  float floatValue5;
  float floatValue6;
  float floatValue7;
  float floatValue8;
  float floatValue9;
  float floatValue10;
  uint32_t uintValue11;

  center = (GuestVec3f *)igi_ptr((uintptr_t)arg->center);
  inside = (uint32_t *)igi_ptr((uintptr_t)arg->inside);
  floatValue10 = globalData_00bcaddc;
  floatValue9 = globalData_00bcadcc;
  floatValue2 = (float)arg->radius;
  floatValue4 = -floatValue2;
  floatValue1 = center->z;
  if ((floatValue2 + center->z < globalData_00bcaddc) || (globalData_00bcadcc < center->z - floatValue2)) {
    if (inside != NULL) {
      *inside = 0;
    }
    arg->outside = 1;
    return;
  }
  floatValue5 = (center->x - _globalData_00b46ce4 * center->z) * _globalData_00b817a4;
  floatValue6 = (center->x - _globalData_00b46d1c * center->z) * _globalData_00b46d20;
  floatValue7 = (center->y - _globalData_00b816fc * center->z) * _globalData_00b46d18;
  floatValue8 = (center->y - _globalData_00b8179c * center->z) * _globalData_00b46ce8;
  if (inside != NULL) {
    if ((((floatValue5 <= floatValue2) || (floatValue4 <= floatValue6)) || (floatValue7 <= floatValue2)) ||
       ((floatValue4 <= floatValue8 || (center->z <= floatValue2 + 409.6)))) {
      uintValue11 = 0;
    }
    else {
      uintValue11 = 1;
    }
    *inside = uintValue11;
    if ((center->z - floatValue2 <= floatValue10) || (floatValue9 <= floatValue2 + center->z)) {
      *inside = 0;
    }
    else {
      *inside = *inside & 1;
    }
  }
  if ((((floatValue4 <= floatValue5) && (floatValue6 <= floatValue2)) && (floatValue4 <= floatValue7)) &&
     ((floatValue8 <= floatValue2 && (floatValue4 <= floatValue1)))) {
    arg->outside = 0;
    return;
  }
  arg->outside = 1;
  return;

}
