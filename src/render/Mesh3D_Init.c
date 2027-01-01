/*
 * Project I.G.I. (2000) - decompiled function 004D0B30
 *
 * Name      : Mesh3D_Init
 * Module    : render
 * Signature : void Mesh3D_Init(void)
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

void Mesh3D_Init(void)
{
  float floatValue1;
  float * floatPtr2;
  float * floatPtr3;
  int32_t localVar_4;

  localVar_4 = 0;
  floatPtr2 = (float *)&globalData_00b817c0;
  do {
    floatValue1 = (float)localVar_4;
    floatPtr3 = floatPtr2 + 3;
    localVar_4 = localVar_4 + 1;
    floatValue1 = floatValue1 * 0.06666667;
    floatPtr2[1] = floatValue1 * 0.7;
    *floatPtr2 = floatValue1 * 0.7;
    floatPtr2[2] = floatValue1 * floatValue1 * floatValue1 * 40.0 + 1.0;
    floatPtr2 = floatPtr3;
  } while ((int32_t)floatPtr3 < 0xb81880);
  g_mesh3_d_event0 = TaskEvent_Alloc(0);
  g_mesh3_d_event1 = TaskEvent_Alloc(0);
  g_mesh3_d_event2 = TaskEvent_Alloc(0);
  g_mesh3_d_event3 = TaskEvent_Alloc(0);
  g_mesh3_d_event4 = TaskEvent_Alloc(0);
  g_mesh3_d_event5 = TaskEvent_Alloc2((uint16_t)(0));
  g_generic_uv_from_render_mode_uv_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_GenericUVFromRenderModeUV_00548420));
  g_render_mode_uv_from_generic_uv_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_RenderModeUVFromGenericUV_00548404));
  g_draw_rigid_mesh_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DrawRigidMesh_005483f4));
  g_draw_bone_mesh_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DrawBoneMesh_005483e4));
  g_draw_spline_mesh_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DrawSplineMesh_005483d4));
  g_draw_lightmap_mesh_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DrawLightmapMesh_005483c0));
  g_exclude_object_method = RenderMode_CreateMethod((const char *)(uintptr_t)(string_ExcludeObject_005483b0));
  SplineCache_Reset();
  globalData_00b81700 = 0x3f800000;
  _globalData_00b81704 = 0x3f800000;
  _globalData_00b81708 = 0x3f800000;
  return;

}
