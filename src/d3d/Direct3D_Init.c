/*
 * Project I.G.I. (2000) - decompiled function 00493580
 *
 * Name      : Direct3D_Init
 * Module    : d3d
 * Signature : void Direct3D_Init(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"

void Direct3D_Init(void)
{
  uint32_t openMethod;
  int32_t intValue2;
  uint32_t * uintPtr3;

  g_d3_d_render_mode = RenderMode_Create(((const char *)igi_ptr((uintptr_t)((string_Direct3D_005436a4)))));
  openMethod = Display_GetOpenMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetCloseMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetSetModeMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetUnsetModeMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetVSyncMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetSwapBuffersMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetClearMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetEnumMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetBlitPrim();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetClipWindowPrim();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetSnapshotPrim();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  openMethod = Display_GetGFXCapsMethod();
  RenderMode_SetMethod(g_d3_d_render_mode,openMethod);
  g_d3_dz_enable = 1;
  g_d3_d_ready = 1;
  uintPtr3 = &globalData_00bcad20;
  for (intValue2 = 0x14; intValue2 != 0; intValue2 = intValue2 + -1) {
    *uintPtr3 = 0;
    uintPtr3 = uintPtr3 + 1;
  }
  g_world_scale = 0x3a83126f;
  _globalData_00bcad70 = 0x4479ffff;
  g_near_z = 0x434ccccd;
  _globalData_00bcadd0 = 0x45c00000;
  g_near_plane = 0x43cccccd;
  g_far_z = 0x4dc35000;
  _globalData_00bcadd4 = 0x4dc35000;
  _globalData_00bcadbc = 0x4dc35000;
  _globalData_00bcadd8 = 0x3e51b718;
  _globalData_00bcadb8 = 0x40c49ba6;
  g_d3_d_min_z = 0x3ed1b718;
  g_d3_d_max_z = 0x48c80001;
  _globalData_00bcadb0 = 0x48c80001;
  _globalData_00bcada8 = 0x48c80001;
  g_layer0_min_z = 0;
  g_layer0_max_z = 0x3d4ccccd;
  g_layer1_min_z = 0x3d75c290;
  g_layer1_max_z = 0x3f800000;
  g_layer2_min_z = 0x3f800000;
  g_layer2_max_z = 0x3f800000;
  g_d3_d_texture_states = PtrList_New((int)(10));
  g_d3_d_blend_states = PtrList_New((int)(10));
  g_d3_d_render_states = PtrList_New((int)(10));
  g_d3_d_clip_states = PtrList_New((int)(10));
  g_d3_d_clipping_on_index = PtrList_Add(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_clip_states)))), ((void *)igi_ptr((uintptr_t)((DisplayRender_ProcessCouldntsetrender)))));
  g_d3_d_clipping_off_index = PtrList_Add(((PtrList *)igi_ptr((uintptr_t)((g_d3_d_clip_states)))), ((void *)igi_ptr((uintptr_t)((Direct3D_ClippingOff)))));
  AppMain_AddWinProcCallback(Direct3D_WinProcCB);
  Direct3D_AddRestoreCallback(Direct3D_RestoreVertexBuffers);
  return;

}
