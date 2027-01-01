/*
 * Project I.G.I. (2000) - decompiled function 004FD5E0
 *
 * Name      : Particle2D_Create
 * Module    : fx
 * Signature : void Particle2D_Create(Particle2DTask * particle2DTask)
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

void Particle2D_Create(Particle2DTask * particle2DTask)
{
  rt_native_method_enter(0x004FD5E0u, "Particle2D_Create", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(particle2DTask)));
  GuestParticle2DTask *self = (GuestParticle2DTask *)igi_ptr((uintptr_t)particle2DTask);
  for (int axis = 0; axis < 3; axis++) {
    self->min[axis] = igi_bits_double(0x7fefffffffffffffULL);
    self->max[axis] = igi_bits_double(0xffefffffffffffffULL);
  }
  self->items = 0;
  self->count = 0;
  self->autoDelete = 1;
  self->fieldFC = 0;
  self->field70 = 0;
  self->field74 = 0;
  self->field78 = 0;
  self->field7c = 0;
  return;

}
