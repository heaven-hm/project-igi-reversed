/*
 * Project I.G.I. (2000) - decompiled function 004ECDB0
 *
 * Name      : Body_Update
 * Module    : human
 * Signature : void Body_Update(Body * body)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void Body_Update(Body * body)
{
  int32_t valueB = (int32_t)igi_guest_addr((const void *)(body));
  GuestBody *valueBView = (GuestBody *)igi_ptr((uintptr_t)(valueB));
  float floatValue1;
  long double floatValue2;
  float localVar_c;
  float localVar_8;
  float localVar_4;

  localVar_c = valueBView->vel[0];
  localVar_8 = valueBView->vel[1];
  localVar_4 = valueBView->vel[2];
  floatValue2 = (long double)Vec3_FastLength(&localVar_c);
  valueBView->speed = (float)floatValue2;
  if (floatValue2 <= (long double)0.0) {
    localVar_c = 0.0;
    localVar_8 = 0.0;
    localVar_4 = 0.0;
  }
  else if (((localVar_c != 0.0) || (localVar_8 != 0.0)) || (localVar_4 != 0.0)) {
    floatValue1 = 1.0 / SQRT(localVar_4 * localVar_4 + localVar_8 * localVar_8 + localVar_c * localVar_c);
    localVar_c = localVar_c * floatValue1;
    localVar_8 = localVar_8 * floatValue1;
    localVar_4 = localVar_4 * floatValue1;
  }
  valueBView->dir[0] = localVar_c;
  valueBView->dir[1] = localVar_8;
  valueBView->dir[2] = localVar_4;
  return;

}
