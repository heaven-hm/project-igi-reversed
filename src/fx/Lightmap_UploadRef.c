/*
 * Project I.G.I. (2000) - decompiled function 005253D0
 *
 * Name      : Lightmap_UploadRef
 * Module    : fx
 * Signature : void Lightmap_UploadRef(LightmapRef * lightmapRef)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void Lightmap_UploadRef(LightmapRef * lightmapRef)
{
  GuestLightmapRef *ref = (GuestLightmapRef *)igi_ptr((uintptr_t)lightmapRef);
  GuestLightmaps *lightmaps = (GuestLightmaps *)igi_ptr((uintptr_t)ref->lightmaps);
  int32_t intValue2 = 0;

  if (lightmaps != NULL && lightmaps->count > 0) {
    do {
      LightmapTex_Upload((LightmapTex *)&lightmaps->textures[intValue2]);
      intValue2++;
    } while (intValue2 < lightmaps->count);
  }
  return;

}
