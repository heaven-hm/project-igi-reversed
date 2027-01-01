/*
 * Project I.G.I. (2000) - decompiled function 0049BB40
 *
 * Name      : Direct3DRender_Init
 * Module    : d3d
 * Signature : void Direct3DRender_Init(void)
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

void Direct3DRender_Init(void)
{
  uint32_t drawRigidMethod;
  uint32_t * uintPtr2;

  drawRigidMethod = Mesh3D_GetDrawRigidMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Mesh3D_GetDrawBoneMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Mesh3D_GetDrawSplineMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Mesh3D_GetExcludeMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Model_GetLoadMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Model_GetUnloadMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Model_GetInitMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  drawRigidMethod = Model_GetDeinitMethod();
  drawRigidMethod = Direct3D_GetRenderMode();
  RenderMode_SetMethod(drawRigidMethod);
  uintPtr2 = &globalData_00721560;
  do {
    uintPtr2[1] = 0;
    *uintPtr2 = 0;
    uintPtr2 = uintPtr2 + 0x3ea;
  } while ((int32_t)uintPtr2 < 0x724458);
  g_mesh_vb_count = 0;
  g_tex_stage_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_texture_states), (void *)(uintptr_t)(Direct3DRender_SetTextureStages));
  g_opaque_blend_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_blend_states), (void *)(uintptr_t)(Direct3DRender_AlphaBlendOff));
  g_lit_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_render_states), (void *)(uintptr_t)(Direct3DRender_SetLitState));
  g_lm_stage_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_texture_states), (void *)(uintptr_t)(Direct3DRender_SetLightmapStages));
  g_unlit_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_render_states), (void *)(uintptr_t)(Direct3DRender_SetUnlitState));
  g_alpha_blend_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_blend_states), (void *)(uintptr_t)(Direct3DRender_AlphaBlendOff));
  g_lit_alpha_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_render_states), (void *)(uintptr_t)(Direct3DRender_SetLitAlphaState));
  g_unlit_alpha_idx = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_render_states), (void *)(uintptr_t)(Direct3DRender_SetUnlitAlphaState));
  Direct3D_AddRestoreCallback(Direct3DRender_RestoreVertexBuffers);
  drawRigidMethod = QCube_GetNearClipEvent(Direct3DRender_SplineNearZ);
  drawRigidMethod = SplineObjSegment_GetType(drawRigidMethod);
  TaskType_SetHandler(drawRigidMethod);
  return;

}
