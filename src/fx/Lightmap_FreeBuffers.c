/*
 * Project I.G.I. (2000) - decompiled function 00521040
 *
 * Name      : Lightmap_FreeBuffers
 * Module    : fx
 * Signature : void Lightmap_FreeBuffers(void)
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

void Lightmap_FreeBuffers(void)
{
  rt_native_method_enter(0x00521040u, "Lightmap_FreeBuffers", 0u);
  if (g_lightmap_buf_a != 0) {
    Mem_Free(((void *)igi_ptr((uintptr_t)((g_lightmap_buf_a)))));
    g_lightmap_buf_a = 0;
  }
  if (g_lightmap_buf_b != 0) {
    Mem_Free(((void *)igi_ptr((uintptr_t)((g_lightmap_buf_b)))));
    g_lightmap_buf_b = 0;
  }
  if (g_lightmap_buf_c != 0) {
    Mem_Free(((void *)igi_ptr((uintptr_t)((g_lightmap_buf_c)))));
    g_lightmap_buf_c = 0;
  }
  if (g_lightmap_buf_d != 0) {
    Mem_Free(((void *)igi_ptr((uintptr_t)((g_lightmap_buf_d)))));
    g_lightmap_buf_d = 0;
  }
  _globalData_00a83d24 = 0;
  _globalData_00a83d28 = 0;
  return;

}
