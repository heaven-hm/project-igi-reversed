/*
 * Project I.G.I. (2000) - decompiled function 004946D0
 *
 * Name      : Direct3D_ResetLists
 * Module    : d3d
 * Signature : void Direct3D_ResetLists(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"

void Direct3D_ResetLists(void)
{
  rt_native_method_enter(0x004946D0u, "Direct3D_ResetLists", 0u);
  *((uint32_t *)igi_ptr((uintptr_t)((g_d3_d_texture_states + 4)))) = 0xffffffff;
  *((uint32_t *)igi_ptr((uintptr_t)((g_d3_d_blend_states + 4)))) = 0xffffffff;
  *((uint32_t *)igi_ptr((uintptr_t)((g_d3_d_render_states + 4)))) = 0xffffffff;
  *((uint32_t *)igi_ptr((uintptr_t)((g_d3_d_clip_states + 4)))) = 0xffffffff;
  return;

}
