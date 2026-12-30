/*
 * Project I.G.I. (2000) - decompiled function 0042FA60
 *
 * Name      : Car_LoadState
 * Module    : vehicle
 * Signature : void Car_LoadState(Car * car, void ** dataPtr)
 * Evidence  : CFG gate PASS, structural score 0.75, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "vehicle.h"

void Car_LoadState(Car * car, void ** dataPtr)
{
  int32_t count = (int32_t)igi_guest_addr((const void *)(car));
  int32_t * arg = (int32_t *)igi_ptr((uintptr_t)(dataPtr));
  __typeof__(1.0) firstExtent;
  __typeof__(1.0) extent;
  __typeof__(1.0) radius;
  int32_t intValue2;
  uint32_t scaledRadius;
  uint32_t world;

  intValue2 = *arg;
  Vehicle_LoadState((Vehicle *)(uintptr_t)(count), (void **)(uintptr_t)(arg));
  *(uint8_t *)(count + 0x744) = *(uint8_t *)(intValue2 + 0x74);
  firstExtent = igi_bits_float(*(uint32_t *)(count + 0x9c));
  if (firstExtent <= igi_bits_float(*(uint32_t *)(count + 0xa0))) {
    extent = igi_bits_float(*(uint32_t *)(count + 0xa0));
  }
  else {
    extent = firstExtent;
  }
  if (igi_bits_float(*(uint32_t *)(count + 0x98)) <= extent) {
    if (firstExtent <= igi_bits_float(*(uint32_t *)(count + 0xa0))) {
      extent = igi_bits_float(*(uint32_t *)(count + 0xa0));
    }
    else {
      extent = firstExtent;
    }
  }
  else {
    extent = igi_bits_float(*(uint32_t *)(count + 0x98));
  }
  radius = (__typeof__(1.0))VirModel_GetRadius(*(uint32_t *)(count + 0x6c));
  scaledRadius = igi_float_bits(radius * extent);
  world = Game_GetWorld(count, intValue2 + 0x10, scaledRadius);
  DynCube_Move(world);
  return;
}
