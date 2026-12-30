/*
 * Project I.G.I. (2000) - decompiled function 0044DFA0
 *
 * Name      : AIFunction_GetCurrentEventType
 * Module    : ai
 * Signature : uint32_t AIFunction_GetCurrentEventType(int32_t * param1)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"

uint32_t AIFunction_GetCurrentEventType(int32_t * param1)
{
  rt_native_method_enter(0x0044DFA0u, "AIFunction_GetCurrentEventType", 1u,
                         (uint64_t)(uint32_t)igi_guest_addr((const void *)(param1)));
  uint32_t * out = (uint32_t *)igi_ptr((uintptr_t)(param1));
  uint32_t event_stack = *(uint32_t *)igi_ptr((uintptr_t)globalData_005bda60);
  union ScriptNumber { __typeof__(1.0) number; uint64_t bits; } converted;

  if (*(int32_t *)igi_ptr((uintptr_t)event_stack) == 0) {
    Error_Show((const char *)(uintptr_t)(string_EventStack_empty_0053d9ec));
    for (;;) {
    }
  }
  int32_t event_type = *(int32_t *)igi_ptr((uintptr_t)(event_stack + 8u));
  converted.number = (__typeof__(1.0))event_type;
  out[0] = (uint32_t)event_type;
  out[1] = 0u;
  out[2] = (uint32_t)converted.bits;
  out[3] = (uint32_t)(converted.bits >> 32);
  out[4] = 0x00567C74u;
  out[5] = 0u;
  return igi_guest_addr(((const void *)igi_ptr((uintptr_t)(param1))));
}
