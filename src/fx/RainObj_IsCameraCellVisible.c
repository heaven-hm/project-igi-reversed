/*
 * Project I.G.I. (2000) - decompiled function 004F7C20
 *
 * Name      : RainObj_IsCameraCellVisible
 * Module    : fx
 * Signature : int RainObj_IsCameraCellVisible(RainObj * rainObj)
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

int RainObj_IsCameraCellVisible(RainObj * rainObj)
{
  rt_native_method_enter(0x004F7C20u, "RainObj_IsCameraCellVisible", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rainObj)));
  GuestRainObj *self = (GuestRainObj *)igi_ptr((uintptr_t)rainObj);
  uint32_t visible = 0;
  __typeof__(1.0) radius = (__typeof__(1.0))(self->field2c7c * 0.5f);
  __typeof__(1.0) camera_x = (__typeof__(1.0))self->bounds[0];
  __typeof__(1.0) camera_y = (__typeof__(1.0))self->bounds[1];
  __typeof__(1.0) camera_z = (__typeof__(1.0))self->bounds[2];
  for (int32_t outer = 0; outer < 7; outer++) {
    for (int32_t middle = 0; middle < 7; middle++) {
      for (int32_t inner = 0; inner < 7; inner++) {
        GuestRainCell *cell = &self->cells[outer * 49 + middle * 7 + inner];
        __typeof__(1.0) offset = (__typeof__(1.0))cell->pos.x - camera_x;
        __typeof__(1.0) offset_y = (__typeof__(1.0))((float)(cell->pos.y - camera_y));
        __typeof__(1.0) offset_z = (__typeof__(1.0))((float)(cell->pos.z - camera_z));
        if ((ABS(offset) <= radius) && (ABS(offset_y) <= radius) && (ABS(offset_z) <= radius)) {
          visible = visible | cell->visible;
        }
      }
    }
  }
  return (int)(visible);
}
