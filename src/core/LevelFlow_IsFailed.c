/*
 * Project I.G.I. (2000) - decompiled function 00489460
 *
 * Name      : LevelFlow_IsFailed
 * Module    : core
 * Signature : char LevelFlow_IsFailed(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

char LevelFlow_IsFailed(void)
{
  rt_native_method_enter(0x00489460u, "LevelFlow_IsFailed", 0u);
  if (g_level_flow == 0) {
    return (char)(0);
  }
  return (char)(((uint32_t)(((uint64_t)((int3)((uint32_t)g_level_flow >> 8)) << 8) | ((uint64_t)(*((uint8_t *)igi_ptr((uintptr_t)((g_level_flow + 0x61))))) & 0xFFULL))));

}
