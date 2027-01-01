/*
 * Project I.G.I. (2000) - decompiled function 0049B260
 *
 * Name      : PolyList_Close
 * Module    : render
 * Signature : void PolyList_Close(void)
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

void PolyList_Close(void)
{
  rt_native_method_enter(0x0049B260u, "PolyList_Close", 0u);

  PtrList_Clear(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_texture_states)))), (int)(g_poly_list_stage_state));
  PtrList_Clear(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_blend_states)))), (int)(g_poly_list_nothing_b));
  PtrList_Clear(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_render_states)))), (int)(g_poly_list_light_state));
  PtrList_Clear(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_clip_states)))), (int)(g_poly_list_nothing_d));
  TaskType_Free(g_poly_list_type);
  Primitive_Unregister((int)(g_poly_list_prim));
  return;

}
