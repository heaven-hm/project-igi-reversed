/*
 * Project I.G.I. (2000) - decompiled function 004F6FE0
 *
 * Name      : RainObj_IsCameraOutside
 * Module    : fx
 * Signature : int RainObj_IsCameraOutside(RainObj * rainObj)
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

int RainObj_IsCameraOutside(RainObj * rainObj)
{
  rt_native_method_enter(0x004F6FE0u, "RainObj_IsCameraOutside", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rainObj)));
  GuestRainObj *object = (GuestRainObj *)igi_ptr((uintptr_t)rainObj);
  __typeof__(1.0) d0 = object->bounds[6];
  __typeof__(1.0) d1 = object->bounds[2];
  __typeof__(1.0) d2 = object->bounds[0];
  __typeof__(1.0) d3 = object->bounds[1];
  __typeof__(1.0) d4 = object->bounds[3];
  __typeof__(1.0) d5 = object->bounds[7];
  __typeof__(1.0) d6 = object->bounds[4];
  if (!(d0 >= 0.0)) {
    return 0;
  }
  __typeof__(1.0) extent_sum = d1 + d2 + d3;
  if (igi_x87_equal(extent_sum, 0.0)) {
    return 1;
  }
  __typeof__(1.0) v1 = d0 * 2048.0;
  if ((d4 - v1) > d2) {
    return 1;
  }
  __typeof__(1.0) v2 = d5 * 2048.0;
  if ((d6 - v2) > d3) {
    return 1;
  }
  if (!(((v1 + d4) >= d2) && ((v2 + d6) >= d3))) {
    return 1;
  }
  return 0;

}
