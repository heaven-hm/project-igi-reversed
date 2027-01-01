/*
 * Project I.G.I. (2000) - decompiled function 00475310
 *
 * Name      : StationaryGun_GetMuzzle
 * Module    : world
 * Signature : void StationaryGun_GetMuzzle(StatGun * statGun, Vec3d * pos, Matrix * matrix2)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void StationaryGun_GetMuzzle(StatGun * statGun, Vec3d * pos, Matrix * matrix2)
{
  rt_native_method_enter(0x00475310u, "StationaryGun_GetMuzzle", 3u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(statGun)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(pos)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(matrix2)));
  GuestStatGun *self = (GuestStatGun *)igi_ptr((uintptr_t)(statGun));
  uint32_t * position = (uint32_t *)igi_ptr((uintptr_t)(pos));
  uint32_t * matrix = (uint32_t *)igi_ptr((uintptr_t)(matrix2));
  memcpy(matrix, &self->muzzleMatrix, sizeof(Matrix));
  memcpy(position, &self->muzzlePos, sizeof(GuestVec3d));
  return;

}
