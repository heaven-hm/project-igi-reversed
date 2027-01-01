/*
 * Project I.G.I. (2000) - decompiled function 00467620
 *
 * Name      : ComputerObject_ProjectPos
 * Module    : menu
 * Signature : void ComputerObject_ProjectPos(float * floatPtr, float * floatPtr2, Vec3d * pos, MapQuery * mapQuery)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void ComputerObject_ProjectPos(float * floatPtr, float * floatPtr2, Vec3d * pos, MapQuery * mapQuery)
{
  float * out = (float *)igi_ptr((uintptr_t)(floatPtr));
  float * depth = (float *)igi_ptr((uintptr_t)(floatPtr2));
  double * position = (double *)igi_ptr((uintptr_t)(pos));
  GuestMapQuery *query = (GuestMapQuery *)igi_ptr((uintptr_t)(mapQuery));
  float floatValue1;
  float floatValue2;
  float floatValue3;
  float floatValue4;
  float floatValue5;
  float floatValue6;
  float floatValue7;
  double * from;
  float * orientation;
  float floatValue10;
  GuestDisplayMode *mode;
  long double floatValue12;
  long double floatValue13;
  long double floatValue14;
  long double aspect;

  from = (double *)igi_ptr((uintptr_t)query->from);
  floatValue12 = (long double)*position - (long double)*from;
  floatValue13 = (long double)position[1] - (long double)from[1];
  floatValue14 = (long double)position[2] - (long double)from[2];
  orientation = (float *)igi_ptr((uintptr_t)query->orientation);
  floatValue1 = orientation[2];
  floatValue2 = orientation[1];
  floatValue3 = *orientation;
  floatValue4 = orientation[5];
  floatValue5 = orientation[4];
  floatValue6 = orientation[3];
  floatValue7 = (float)(floatValue12 * (long double)orientation[6] +
                 floatValue13 * (long double)orientation[7] + floatValue14 * (long double)orientation[8]);
  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  floatValue10 = ((float)mode->width * 0.5) / (floatValue7 * query->fov);
  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  *out = floatValue10 * (float)(floatValue12 * (long double)floatValue3 +
                             floatValue13 * (long double)floatValue2 + floatValue14 * (long double)floatValue1) +
             (float)mode->width * 0.5;
  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  int32_t modeHeight = mode->height;
  aspect = (long double)Display_GetAspect();
  out[1] = (float)(aspect * (long double)floatValue10 *
                       (long double)(float)(floatValue12 * (long double)floatValue6 +
                                       floatValue13 * (long double)floatValue5 + floatValue14 * (long double)floatValue4) +
                      (long double)((float)modeHeight * 0.5));
  if (depth != (float *)0x0) {
    *depth = floatValue7;
  }
  return;

}
