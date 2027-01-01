/*
 * Project I.G.I. (2000) - decompiled function 004675B0
 *
 * Name      : ComputerObject_Project
 * Module    : menu
 * Signature : void ComputerObject_Project(float * floatPtr, float * floatPtr2, MapQuery * mapQuery)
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

void ComputerObject_Project(float * floatPtr, float * floatPtr2, MapQuery * mapQuery)
{
  float * out = (float *)igi_ptr((uintptr_t)(floatPtr));
  float * input = (float *)igi_ptr((uintptr_t)(floatPtr2));
  GuestMapQuery *query = (GuestMapQuery *)igi_ptr((uintptr_t)(mapQuery));
  float floatValue1;
  float floatValue2;
  GuestDisplayMode *mode;
  long double aspect;

  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  floatValue2 = ((float)mode->width * 0.5) / (input[2] * query->fov);
  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  *out = floatValue2 * *input + (float)mode->width * 0.5;
  aspect = (long double)Display_GetAspect();
  floatValue1 = input[1];
  mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  out[1] = (float)mode->height * 0.5 + (float)(aspect * (long double)floatValue1 * (long double)floatValue2);
  return;

}
