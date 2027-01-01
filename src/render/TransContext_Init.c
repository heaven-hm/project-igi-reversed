/*
 * Project I.G.I. (2000) - decompiled function 00497980
 *
 * Name      : TransContext_Init
 * Module    : render
 * Signature : void TransContext_Init(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"

void TransContext_Init(void)
{
  uint32_t renderMode;

  TransContext_Invalidate();
  g_trans_context_prim = Primitive_Register(((const char *)igi_ptr((uintptr_t)((string_TransContextPrimitive_00543a9c)))));
  RenderMode_ForEach(((void *)igi_ptr((uintptr_t)(TransContext_RegisterModeCB))),0);
  g_set_active_trans_context_method = RenderMode_CreateMethod(((const char *)igi_ptr((uintptr_t)((string_SetActiveTransContext_00543a84)))));
  g_set_near_clipping_plane_method = RenderMode_CreateMethod(((const char *)igi_ptr((uintptr_t)((string_SetNearClippingPlane_00543a6c)))));
  TransContext_SetAutoNear((int)(1));
  renderMode = Direct3D_GetRenderMode();
  RenderMode_SetMethod(renderMode);
  renderMode = Direct3D_GetRenderMode();
  RenderMode_SetMethod(renderMode);
  return;

}
