/*
 * Project I.G.I. (2000) - decompiled function 004A4F60
 *
 * Name      : CameraFilter_Close
 * Module    : camera
 * Signature : void CameraFilter_Close(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void CameraFilter_Close(void)
{
  rt_native_method_enter(0x004A4F60u, "CameraFilter_Close", 0u);

  Primitive_Unregister((int)(g_handi_cam_filter_prim));
  Primitive_Unregister((int)(g_band_filter_prim));
  Primitive_Unregister((int)(g_wide_screen_prim));
  Primitive_Unregister((int)(g_line_filter_prim));
  RenderMode_DeleteMethod((int)(g_handi_cam_draw_method));
  RenderMode_DeleteMethod((int)(g_band_draw_method));
  RenderMode_DeleteMethod((int)(g_line_draw_method));
  TaskType_Free(g_handi_cam_filter_type);
  TaskType_Free(g_band_filter_type);
  TaskType_Free(g_wide_screen_filter_type);
  TaskType_Free(g_line_filter_type);
  return;

}
