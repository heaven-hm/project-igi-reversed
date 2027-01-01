/*
 * Project I.G.I. (2000) - decompiled function 00472630
 *
 * Name      : BinocularOverlay_SetPos
 * Module    : camera
 * Signature : void BinocularOverlay_SetPos(BinocularOverlay * binocularOverlay, const Vec3d * pos)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void BinocularOverlay_SetPos(BinocularOverlay * binocularOverlay, const Vec3d * pos)
{
  rt_native_method_enter(0x00472630u, "BinocularOverlay_SetPos", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(binocularOverlay)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(pos)));
  GuestBinocularOverlay *self = (GuestBinocularOverlay *)igi_ptr((uintptr_t)(binocularOverlay));
  uint32_t *position = (uint32_t *)igi_ptr((uintptr_t)(pos));
  uint32_t *destination = (uint32_t *)&self->pos;

  destination[0] = position[0];
  destination[1] = position[1];
  destination[2] = position[2];
  destination[3] = position[3];
  destination[4] = position[4];
  destination[5] = position[5];
  return;

}
