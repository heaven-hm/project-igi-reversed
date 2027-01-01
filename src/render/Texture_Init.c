/*
 * Project I.G.I. (2000) - decompiled function 004B2180
 *
 * Name      : Texture_Init
 * Module    : render
 * Signature : void Texture_Init(void)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"

void Texture_Init(void)
{
  Texture_ResetColorParams((float *)(uintptr_t)(&globalData_00943b20));
  Texture_EndFileLoad();
  g_alloc_texture_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_AllocTexture_00547064));
  g_de_alloc_texture_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DeAllocTexture_00547054));
  g_download_texture_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_DownloadTexture_00547044));
  g_begin_texture_list_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_BeginTextureList_00547030));
  g_end_texture_list_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_EndTextureList_00547020));
  g_get_tm_us_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_GetTMUs_00547018));
  g_set_active_tmu_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_SetActiveTMU_00547008));
  g_get_active_tmu_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_GetActiveTMU_00546ff8));
  g_refresh_texture_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_RefreshTexture_00546fe8));
  g_reload_texture_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_ReloadTexture_00546fd8));
  g_get_texture_size_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_GetTextureSize_00546fc8));
  g_set_lod_id = RenderMode_CreateMethod((const char *)(uintptr_t)(string_SetLOD_00546fc0));
  D3DTex_Register();
  return;

}
