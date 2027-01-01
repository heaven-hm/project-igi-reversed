/*
 * Project I.G.I. (2000) - decompiled function 004D0E20
 *
 * Name      : ModelLod_RestoreTexAnims
 * Module    : render
 * Signature : void ModelLod_RestoreTexAnims(ModelLod * modelLod)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"
#include "../us_guest_types.h"

void ModelLod_RestoreTexAnims(ModelLod * modelLod)
{
  GuestModelLod *lod = (GuestModelLod *)igi_ptr((uintptr_t)(modelLod));
  GuestMesh *mesh = (GuestMesh *)igi_ptr((uintptr_t)lod->mesh);
  uint32_t *textures = (uint32_t *)igi_ptr((uintptr_t)lod->textures);
  int32_t count;
  GuestTexAnim *anim;

  count = mesh->animCount;
  if ((count != 0) && (0 < count)) {
    anim = (GuestTexAnim *)igi_ptr((uintptr_t)(mesh->anims + 8));
    do {
      int32_t index = anim->index;
      uint32_t texture = anim->texture;
      anim = (GuestTexAnim *)((uintptr_t)anim + 0x14);
      count = count + -1;
      textures[index] = texture;
    } while (count != 0);
  }
  return;

}
