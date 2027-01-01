/*
 * Project I.G.I. (2000) - decompiled function 00416C90
 *
 * Name      : Game_BlastFalloff
 * Module    : core
 * Signature : long double Game_BlastFalloff(int32_t text, uint32_t unused, double * position, double radius)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

long double Game_BlastFalloff(int32_t text, uint32_t unused, double * position, double radius)
{
  GuestBlastMsg *blast = (GuestBlastMsg *)igi_ptr((uintptr_t)text);
  float floatValue1;
  double * blast_pos;
  long double floatValue3;
  double localVar_18;
  double localVar_10;
  double localVar_8;

  blast_pos = (double *)igi_ptr((uintptr_t)blast->pos);
  localVar_18 = blast_pos[0] - position[0];
  localVar_10 = blast_pos[1] - position[1];
  localVar_8 = blast_pos[2] - position[2];
  floatValue3 = (long double)Vec3d_Length((const Vec3d *)(uintptr_t)(&localVar_18));
  floatValue3 = (floatValue3 - (long double)radius) - (long double)blast->size;
  floatValue1 = (float)floatValue3;
  if (floatValue3 < (long double)0.0) {
    return (long double)blast->blast;
  }
  if (floatValue1 < blast->outerSize) {
    return (((long double)blast->outerSize - (long double)floatValue1) *
           (long double)blast->blast) / (long double)blast->outerSize;
  }
  return (long double)0.0;
}
