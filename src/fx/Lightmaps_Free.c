/*
 * Project I.G.I. (2000) - decompiled function 005237E0
 *
 * Name      : Lightmaps_Free
 * Module    : fx
 * Signature : void Lightmaps_Free(Lightmaps * lightmaps)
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

void Lightmaps_Free(Lightmaps * lightmaps)
{
  rt_native_method_enter(0x005237E0u, "Lightmaps_Free", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(lightmaps)));
  GuestLightmaps *self = (GuestLightmaps *)igi_ptr((uintptr_t)lightmaps);
  int32_t intValue2;

  if (self->chunks != 0) {
    for (intValue2 = 0; intValue2 < self->count; intValue2++) {
      GuestLightmapChunk *chunk = (GuestLightmapChunk *)igi_ptr((uintptr_t)(self->chunks + (uint32_t)intValue2 * 0x28u));
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[6])));
      chunk->words[6] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[5])));
      chunk->words[5] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[1])));
      chunk->words[1] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[0])));
      chunk->words[0] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[9])));
      chunk->words[9] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[4])));
      chunk->words[4] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[3])));
      chunk->words[3] = 0;
      Mem_Free(((void *)igi_ptr((uintptr_t)chunk->words[2])));
      chunk->words[2] = 0;
    }
    Mem_Free(((void *)igi_ptr((uintptr_t)self->chunks)));
    self->chunks = 0;
  }
  for (intValue2 = 0; intValue2 < self->count; intValue2++)
    LightmapTex_Free(((LightmapTex *)&self->textures[intValue2]));
  if (self->flag24 != 0) {
    Resource_Flush(((void *)self));
    return;
  }
  for (intValue2 = 0; intValue2 < self->count; intValue2++) {
    GuestLightmapTex *texture = &self->textures[intValue2];
    Mem_Free(((void *)igi_ptr((uintptr_t)texture->data)));
    texture->data = 0;
  }
  Mem_Free(((void *)self));
  return;

}
