/*
 * Project I.G.I. (2000) - decompiled function 004FE610
 *
 * Name      : Particle2D_Translate
 * Module    : fx
 * Signature : void Particle2D_Translate(Particle2DTask * particle2DTask, const double * doublePtr)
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

void Particle2D_Translate(Particle2DTask * particle2DTask, const double * doublePtr)
{
  rt_native_method_enter(0x004FE610u, "Particle2D_Translate", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(particle2DTask)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(doublePtr)));
  GuestParticle2DTask *self = (GuestParticle2DTask *)igi_ptr((uintptr_t)particle2DTask);
  GuestVec3d *delta = (GuestVec3d *)igi_ptr((uintptr_t)doublePtr);
  uint32_t *parts = (uint32_t *)igi_ptr((uintptr_t)self->items);

  for (int32_t index = 0; index < (int32_t)self->count; index++) {
    GuestParticle2DItem *item = (GuestParticle2DItem *)igi_ptr((uintptr_t)parts[index]);
    item->pos.x = item->pos.x + delta->x;
    item->pos.y = item->pos.y + delta->y;
    item->pos.z = item->pos.z + delta->z;
  }
  return;

}
