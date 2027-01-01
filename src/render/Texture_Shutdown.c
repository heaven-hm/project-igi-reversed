/*
 * Project I.G.I. (2000) - decompiled function 004B2250
 *
 * Name      : Texture_Shutdown
 * Module    : render
 * Signature : void Texture_Shutdown(void)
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

void Texture_Shutdown(void)
{
  rt_native_method_enter(0x004B2250u, "Texture_Shutdown", 0u);
  D3DTex_Unregister();
  RenderMode_DeleteMethod((int)(g_alloc_texture_id));
  RenderMode_DeleteMethod((int)(g_de_alloc_texture_id));
  RenderMode_DeleteMethod((int)(g_download_texture_id));
  RenderMode_DeleteMethod((int)(g_begin_texture_list_id));
  RenderMode_DeleteMethod((int)(g_end_texture_list_id));
  RenderMode_DeleteMethod((int)(g_get_tm_us_id));
  RenderMode_DeleteMethod((int)(g_set_active_tmu_id));
  RenderMode_DeleteMethod((int)(g_get_active_tmu_id));
  RenderMode_DeleteMethod((int)(g_reload_texture_id));
  RenderMode_DeleteMethod((int)(g_refresh_texture_id));
  RenderMode_DeleteMethod((int)(g_get_texture_size_id));
  RenderMode_DeleteMethod((int)(g_set_lod_id));
  return;

}
