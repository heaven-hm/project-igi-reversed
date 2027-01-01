/*
 * Project I.G.I. (2000) - decompiled function 004FDCD0
 *
 * Name      : Particle2D_GetCenter
 * Module    : fx
 * Signature : void Particle2D_GetCenter(Vec3d * vec3D, Particle2DTask * particle2DTask)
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

void Particle2D_GetCenter(Vec3d * vec3D, Particle2DTask * particle2DTask)
{
  rt_native_method_enter(0x004FDCD0u, "Particle2D_GetCenter", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(vec3D)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(particle2DTask)));
  GuestParticle2DTask *self = (GuestParticle2DTask *)igi_ptr((uintptr_t)particle2DTask);
  GuestVec3d *out = (GuestVec3d *)igi_ptr((uintptr_t)vec3D);

  out->x = (self->max[0] + self->min[0]) * 0.5;
  out->y = (self->max[1] + self->min[1]) * 0.5;
  out->z = (self->max[2] + self->min[2]) * 0.5;
  return;

}
