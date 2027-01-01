/*
 * Project I.G.I. (2000) - decompiled function 004D0C50
 *
 * Name      : Mesh3D_Shutdown
 * Module    : render
 * Signature : void Mesh3D_Shutdown(void)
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

void Mesh3D_Shutdown(void)
{
  rt_native_method_enter(0x004D0C50u, "Mesh3D_Shutdown", 0u);
  RenderMode_DeleteMethod((int)(g_generic_uv_from_render_mode_uv_method));
  RenderMode_DeleteMethod((int)(g_render_mode_uv_from_generic_uv_method));
  RenderMode_DeleteMethod((int)(g_draw_rigid_mesh_method));
  RenderMode_DeleteMethod((int)(g_draw_bone_mesh_method));
  RenderMode_DeleteMethod((int)(g_draw_spline_mesh_method));
  RenderMode_DeleteMethod((int)(g_draw_lightmap_mesh_method));
  RenderMode_DeleteMethod((int)(g_exclude_object_method));
  TaskEvent_Free2(g_mesh3_d_event5);
  TaskEvent_Free(g_mesh3_d_event1);
  TaskEvent_Free(g_mesh3_d_event2);
  TaskEvent_Free(g_mesh3_d_event3);
  TaskEvent_Free(g_mesh3_d_event0);
  TaskEvent_Free(g_mesh3_d_event4);
  return;

}
