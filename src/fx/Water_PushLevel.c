/*
 * Project I.G.I. (2000) - decompiled function 00518B00
 *
 * Name      : Water_PushLevel
 * Module    : fx
 * Signature : void Water_PushLevel(Water * water)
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

void Water_PushLevel(Water * water)
{
  rt_native_method_enter(0x00518B00u, "Water_PushLevel", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(water)));
  uint32_t water_address = igi_guest_addr(((const void *)igi_ptr((uintptr_t)((water)))));
  GuestWater *self = (GuestWater *)igi_ptr((uintptr_t)water);
  union { __typeof__(1.0) value; uint64_t bits; } level;
  uint32_t weight;

  level.value = (__typeof__(1.0))self->level;
  *(uint64_t *)igi_ptr((uintptr_t)(&_globalData_00ba2040)) = level.bits;
  *(uint32_t *)igi_ptr((uintptr_t)((uint32_t)g_terrain + 0xdfc)) = 0x00ba2040u;
  weight = (uint32_t)g_water_depth + 1u;
  g_water_depth = (int32_t)weight;
  *(uint32_t *)igi_ptr((uintptr_t)(0x00a80308u + weight * 4u)) = water_address;
  return;
}
