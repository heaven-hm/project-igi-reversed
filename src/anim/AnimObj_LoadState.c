/*
 * Project I.G.I. (2000) - decompiled function 0052AC50
 *
 * Name      : AnimObj_LoadState
 * Module    : anim
 * Signature : void AnimObj_LoadState(AnimObj * animObj, AnimObjState ** msg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"

void AnimObj_LoadState(AnimObj * animObj, AnimObjState ** msg)
{
  int32_t object = (int32_t)igi_guest_addr((const void *)(animObj));
  int32_t * message = (int32_t *)igi_ptr((uintptr_t)(msg));
  __typeof__(1.0) firstExtent;
  __typeof__(1.0) secondExtent;
  __typeof__(1.0) extent;
  __typeof__(1.0) radius;
  int32_t intValue3;
  int32_t intValue4;

  firstExtent = igi_bits_float(*(uint32_t *)(object + 0x9c));
  secondExtent = igi_bits_float(*(uint32_t *)(object + 0xa0));
  intValue3 = *message;
  for (intValue4 = 0; intValue4 != 10; intValue4 = intValue4 + 1) {
    *(uint32_t *)igi_ptr((uintptr_t)(object + 0x70 + intValue4 * 4)) = *(uint32_t *)igi_ptr((uintptr_t)(intValue3 + 0x18 + intValue4 * 4));
  }
  if (firstExtent <= secondExtent) {
    extent = igi_bits_float(*(uint32_t *)(object + 0xa0));
  }
  else {
    extent = igi_bits_float(*(uint32_t *)(object + 0x9c));
  }
  if (igi_bits_float(*(uint32_t *)(object + 0x98)) <= extent) {
    if (firstExtent <= secondExtent) {
      extent = igi_bits_float(*(uint32_t *)(object + 0xa0));
    }
    else {
      extent = igi_bits_float(*(uint32_t *)(object + 0x9c));
    }
  }
  else {
    extent = igi_bits_float(*(uint32_t *)(object + 0x98));
  }
  radius = (__typeof__(1.0))VirModel_GetRadius(*(uint32_t *)(object + 0x6c));
  DynCube_Move(*(uint32_t *)(object + 0x68), object, intValue3, igi_float_bits(radius * extent));
  return;
}
