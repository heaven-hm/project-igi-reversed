/*
 * Project I.G.I. (2000) - decompiled function 004FDD70
 *
 * Name      : Particle2D_Delete
 * Module    : fx
 * Signature : void Particle2D_Delete(Particle2DTask * particle2DTask)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void Particle2D_Delete(Particle2DTask * particle2DTask)
{
  rt_native_method_enter(0x004FDD70u, "Particle2D_Delete", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(particle2DTask)));
  GuestParticle2DTask *self = (GuestParticle2DTask *)igi_ptr((uintptr_t)particle2DTask);
  int32_t task = (int32_t)igi_guest_addr(particle2DTask);
  Mem_Free(((void *)igi_ptr((uintptr_t)self->field68)));
  self->field68 = 0;
  Mem_Free(((void *)igi_ptr((uintptr_t)self->items)));
  self->items = 0;
  Mem_Free(((void *)igi_ptr((uintptr_t)self->field70)));
  self->field70 = 0;
  Mem_Free(((void *)igi_ptr((uintptr_t)self->field7c)));
  self->field7c = 0;
  Mem_Free(((void *)igi_ptr((uintptr_t)self->field74)));
  self->field74 = 0;
  Mem_Free(((void *)igi_ptr((uintptr_t)self->field78)));
  self->field78 = 0;
  DynCube_Remove(self->dynObj, task);
  globalData_00a7a4d0 = globalData_00a7a4d0 + self->allocated * -0x58 + -0x100;
  return;

}
