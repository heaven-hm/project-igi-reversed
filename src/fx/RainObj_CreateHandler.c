/*
 * Project I.G.I. (2000) - decompiled function 004F6C00
 *
 * Name      : RainObj_CreateHandler
 * Module    : fx
 * Signature : void RainObj_CreateHandler(RainObj * rainObj)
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

#define US_RAINOBJ_LIST_BASE 0x00A76CA4u /* RainObj registry slots */
#define US_RAINOBJ_LIST_COUNT 8u

void RainObj_CreateHandler(RainObj * rainObj)
{
  rt_native_method_enter(0x004F6C00u, "RainObj_CreateHandler", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rainObj)));
  GuestRainObj *self = (GuestRainObj *)igi_ptr((uintptr_t)rainObj);
  uint32_t *slots = (uint32_t *)igi_ptr((uintptr_t)US_RAINOBJ_LIST_BASE);
  uint32_t slot;

  self->bounds[0] = 0.0;
  self->bounds[1] = 0.0;
  self->bounds[2] = 0.0;
  self->bounds[3] = 0.0;
  self->bounds[4] = 0.0;
  self->bounds[5] = 0.0;
  self->bounds[6] = 500.0;
  self->bounds[7] = 500.0;
  self->dropCount = 0;
  self->field2c84 = 0;
  self->field2cb0 = 0;
  self->field2cac = 0;
  self->field2c74 = 0;
  self->field2c78 = 0;
  self->field2c54 = 0;
  self->field2c58 = 0;
  self->field2c5c = 0;
  self->field2c98 = igi_bits_float(0x41700000u);
  self->field2c9c = igi_bits_float(0x3e800000u);
  self->field2ca0 = igi_bits_float(0x3f000000u);
  self->field2c6c = igi_bits_float(0xbe4ccccdu);
  self->field2c70 = igi_bits_float(0x3dcccccdu);
  self->field2ca4 = igi_bits_float(0x3f800000u);
  self->field2cb4 = 1;
  self->field2ba8 = 0;
  self->field2bac = 0x10;
  self->field2bb0 = 0x3f800000u;
  self->field2bb4 = 0x3f800000u;
  self->field2bb8 = 0;
  self->soundBucket = (uint32_t)Sound_HashBucket(((void *)igi_ptr((uintptr_t)(string_gen_32_0054e2d0))));
  self->soundName = (uint32_t)Sound_HashName(((void *)igi_ptr((uintptr_t)(string_gen_32_0054e2d0))));
  self->field2d0c = 0;
  VarString_Init((VarString *)self->condition);
  self->hitCount = 0;
  for (slot = 0; slot < US_RAINOBJ_LIST_COUNT; slot++) {
    if (slots[slot] == 0) {
      slots[slot] = (uint32_t)igi_guest_addr(rainObj);
      return;
    }
  }
}
