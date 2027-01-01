/*
 * Project I.G.I. (2000) - decompiled function 004B0F30
 *
 * Name      : RenderMode_Select
 * Module    : render
 * Signature : void RenderMode_Select(int intValue)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"
#include "../us_guest_types.h"

void RenderMode_Select(int intValue)
{
  rt_native_method_enter(0x004B0F30u, "RenderMode_Select", 1u, (uint64_t)(uint32_t)(intValue));
  uint32_t mode = (uint32_t)(intValue);
  GuestRenderModeEntry *modes = (GuestRenderModeEntry *)igi_ptr((uintptr_t)US_RENDER_MODES_BASE);
  GuestRenderModeEntry *current = (GuestRenderModeEntry *)igi_ptr((uintptr_t)US_RENDER_CURRENT_BASE);

  if (mode != g_render_mode_index) {
    g_render_mode_index = mode;
    *current = modes[mode];
  }
  return;

}
