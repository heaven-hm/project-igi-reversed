/*
 * Project I.G.I. (2000) - decompiled function 0049A520
 *
 * Name      : PolyList_Init
 * Module    : render
 * Signature : void PolyList_Init(void)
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

void PolyList_Init(void)
{
  uint32_t renderMode;
  uint16_t extraOutVar;

  renderMode = TaskType_New(string_PolyListDynCubeObj_00543c84,0xb8,g_dyn_cube_obj_type,0,0);
  g_poly_list_type = (uint16_t)renderMode;
  TaskType_SetHandler(renderMode,4,PolyList_Render);
  TaskType_SetHandler2(((uint32_t)(((uint64_t)(extraOutVar) << 16) | ((uint64_t)(g_poly_list_type) & 0xFFFFULL))),2,PolyList_Delete);
  g_poly_list_prim = Primitive_Register((const char *)(uintptr_t)(string_PolyListDynCubeObjPrimitive_00543c68));
  renderMode = Direct3D_GetRenderMode();
  RenderMode_SetMethod(renderMode);
  g_poly_list_stage_state = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_texture_states), (void *)(uintptr_t)(PolyList_SetStagesCB));
  g_poly_list_nothing_b = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_blend_states), (void *)(uintptr_t)(Task_Nothing));
  g_poly_list_light_state = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_render_states), (void *)(uintptr_t)(PolyList_SetLightsCB));
  g_poly_list_nothing_d = PtrList_Add((PtrList *)(uintptr_t)(g_d3_d_clip_states), (void *)(uintptr_t)(Task_Nothing));
  return;

}
