/*
 * Project I.G.I. (2000) - decompiled function 0050DC30
 *
 * Name      : D3DQVertex_Init
 * Module    : core
 * Signature : void D3DQVertex_Init(void)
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

void D3DQVertex_Init(void)
{
  uint32_t renderMode;

  renderMode = Direct3D_GetRenderMode();
  RenderMode_SetMethod(renderMode);
  renderMode = Direct3D_GetRenderMode();
  RenderMode_SetMethod(renderMode);
  g_qv_last_flags = 0xffffffff;
  g_qv_last_texture = 0;
  g_qv_texture_states_index = PtrList_Add(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_texture_states)))), ((void *)igi_ptr((uintptr_t)((D3DQVertex_SetTextureStates)))));
  g_qv_blend_states_index = PtrList_Add(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_blend_states)))), ((void *)igi_ptr((uintptr_t)((D3DQVertex_SetBlendStates)))));
  g_qv_render_states_index = PtrList_Add(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_render_states)))), ((void *)igi_ptr((uintptr_t)((D3DQVertex_SetRenderStates)))));
  return;

}
