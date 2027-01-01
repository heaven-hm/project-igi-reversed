/*
 * Project I.G.I. (2000) - decompiled function 00497680
 *
 * Name      : Scene_SetRect
 * Module    : render
 * Signature : void Scene_SetRect(Scene * scene, const float * floatPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"
#include "../us_guest_types.h"
extern uint32_t scratch_alloc(uint32_t size, uint32_t align);

void Scene_SetRect(Scene * scene, const float * floatPtr)
{
  rt_native_method_enter(0x00497680u, "Scene_SetRect", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(scene)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(floatPtr)));
  GuestScene *self = (GuestScene *)igi_ptr((uintptr_t)scene);
  const float *rect = (const float *)igi_ptr((uintptr_t)floatPtr);
  uint32_t clipWindowPrim;
  uint32_t minRect;
  uint32_t maxRect;
  __typeof__(1.0) half = (__typeof__(1.0))igi_bits_float(0x3f000000u);

  self->x = igi_float_bits(rect[0]);
  self->y = igi_float_bits(rect[1]);
  self->w = igi_float_bits(rect[2]);
  self->h = igi_float_bits(rect[3]);
  self->halfW = igi_float_bits(half * (__typeof__(1.0))igi_bits_float(self->w));
  self->halfH = igi_float_bits(half * (__typeof__(1.0))igi_bits_float(self->h));
  clipWindowPrim = (uint32_t)Display_GetClipWindowPrim();
  minRect = scratch_alloc(8u, 4u);
  maxRect = scratch_alloc(8u, 4u);
  *((uint32_t *)igi_ptr((uintptr_t)(minRect + 0u))) = self->x;
  *((uint32_t *)igi_ptr((uintptr_t)(minRect + 4u))) = self->y;
  *((uint32_t *)igi_ptr((uintptr_t)(maxRect + 0u))) = igi_float_bits((__typeof__(1.0))igi_bits_float(self->w) + (__typeof__(1.0))igi_bits_float(self->x));
  *((uint32_t *)igi_ptr((uintptr_t)(maxRect + 4u))) = igi_float_bits((__typeof__(1.0))igi_bits_float(self->h) + (__typeof__(1.0))igi_bits_float(self->y));
  self->clip[1] = clipWindowPrim;
  Scene_SetBounds(scene, igi_ptr((uintptr_t)minRect), igi_ptr((uintptr_t)maxRect));
  return;
}
