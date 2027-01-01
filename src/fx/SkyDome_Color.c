/*
 * Project I.G.I. (2000) - decompiled function 0052CE90
 *
 * Name      : SkyDome_Color
 * Module    : fx
 * Signature : uint32_t SkyDome_Color(const float * floatPtr, const float * floatPtr2, const float * floatPtr3, const float * floatPtr4, float floatValue, float floatValue4)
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

uint32_t SkyDome_Color(const float * floatPtr, const float * floatPtr2, const float * floatPtr3, const float * floatPtr4, float floatValue, float floatValue4)
{
  rt_native_method_enter(0x0052CE90u, "SkyDome_Color", 6u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(floatPtr)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(floatPtr2)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(floatPtr3)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(floatPtr4)), (uint64_t)(uint32_t)(floatValue), (uint64_t)(uint32_t)(floatValue4));
  GuestVec3f *low = (GuestVec3f *)igi_ptr((uintptr_t)floatPtr);
  GuestVec3f *high = (GuestVec3f *)igi_ptr((uintptr_t)floatPtr2);
  GuestVec3f *low2 = (GuestVec3f *)igi_ptr((uintptr_t)floatPtr3);
  GuestVec3f *high2 = (GuestVec3f *)igi_ptr((uintptr_t)floatPtr4);
  __typeof__(1.0) blend = (__typeof__(1.0))(floatValue);
  __typeof__(1.0) depth = (__typeof__(1.0))(floatValue4);
  __typeof__(1.0) lowX, lowY, lowZ, highX, highY, highZ;
  __typeof__(1.0) fromA, fromB, fromC;
  __typeof__(1.0) toA, toB, toC;
  __typeof__(1.0) nearA, nearB, nearC;
  __typeof__(1.0) farA, farB, farC;
  __typeof__(1.0) red, green, blue;
  uint32_t redByte, greenByte, blueByte;

  lowX = (__typeof__(1.0))low->x;
  lowY = (__typeof__(1.0))low->y;
  lowZ = (__typeof__(1.0))low->z;
  highX = (__typeof__(1.0))high->x;
  highY = (__typeof__(1.0))high->y;
  highZ = (__typeof__(1.0))high->z;
  /* The first blend component stays on the x87 stack; the other two are stored
   * to 32-bit slots (fstp dword) and therefore round to single precision. */
  fromA = (highX - lowX) * blend + lowX;
  fromB = (__typeof__(1.0))igi_bits_float(igi_float_bits((highY - lowY) * blend + lowY));
  fromC = (__typeof__(1.0))igi_bits_float(igi_float_bits((highZ - lowZ) * blend + lowZ));
  lowX = (__typeof__(1.0))low2->x;
  lowY = (__typeof__(1.0))low2->y;
  lowZ = (__typeof__(1.0))low2->z;
  highX = (__typeof__(1.0))high2->x;
  highY = (__typeof__(1.0))high2->y;
  highZ = (__typeof__(1.0))high2->z;
  toA = (highX - lowX) * blend + lowX;
  toB = (__typeof__(1.0))igi_bits_float(igi_float_bits((highY - lowY) * blend + lowY));
  toC = (__typeof__(1.0))igi_bits_float(igi_float_bits((highZ - lowZ) * blend + lowZ));
  nearA = (toA - fromA) * depth + fromA;
  nearB = (__typeof__(1.0))igi_bits_float(igi_float_bits((toB - fromB) * depth + fromB));
  nearC = (__typeof__(1.0))igi_bits_float(igi_float_bits((toC - fromC) * depth + fromC));
  red = nearA * 255.0;
  green = nearB * 255.0;
  blue = nearC * 255.0;
  redByte = (uint32_t)(int32_t)(int64_t)ROUND(red);
  if ((int32_t)redByte >= 0xFF) {
    redByte = 0xFF;
  }
  greenByte = (uint32_t)(int32_t)(int64_t)ROUND(green);
  if ((int32_t)greenByte >= 0xFF) {
    greenByte = 0xFF;
  }
  blueByte = (uint32_t)(int32_t)(int64_t)ROUND(blue);
  if ((int32_t)blueByte >= 0xFF) {
    blueByte = 0xFF;
  }
  return ((redByte << 8 | greenByte) << 8 | blueByte);
}
