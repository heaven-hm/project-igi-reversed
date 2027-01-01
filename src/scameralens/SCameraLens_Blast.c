/*
 * Project I.G.I. (2000) - decompiled function 004422F0
 *
 * Name      : SCameraLens_Blast
 * Module    : scameralens
 * Signature : void SCameraLens_Blast(SCameraLens * sCameraLens, void * dataPtr)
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

void SCameraLens_Blast(SCameraLens * sCameraLens, void * dataPtr)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  uint32_t blast = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  float floatValue1;
  long double radius;

  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(lens->camera));
  if (camera->exploded == '\0') {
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
    radius = (long double)Game_BlastFalloff(blast,(int32_t)igi_guest_addr(lens),(int32_t)igi_guest_addr(lens) + 0x20,
                                       (float)(radius * (long double)floatValue1));
    radius = radius + (long double)lens->damage;
    lens->damage = (float)radius;
    if ((long double)lens->maxDamage <= radius) {
      lens->explode = 1;
    }
  }
  return;

}
