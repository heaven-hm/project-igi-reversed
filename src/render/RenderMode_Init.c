/*
 * Project I.G.I. (2000) - decompiled function 004B0DC0
 *
 * Name      : RenderMode_Init
 * Module    : render
 * Signature : void RenderMode_Init(void)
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

void RenderMode_Init(void)
{
  rt_native_method_enter(0x004B0DC0u, "RenderMode_Init", 0u);
  GuestRenderModeEntry *modes = (GuestRenderModeEntry *)igi_ptr((uintptr_t)US_RENDER_MODES_BASE);
  GuestRenderModeEntry *current = (GuestRenderModeEntry *)igi_ptr((uintptr_t)US_RENDER_CURRENT_BASE);
  GuestRenderModeMethod *methods = (GuestRenderModeMethod *)igi_ptr((uintptr_t)US_RENDER_METHODS_BASE);
  uint32_t mode_index;
  uint32_t method_index;

  for (mode_index = 0; mode_index < US_RENDER_MODE_MAX; mode_index++) {
    modes[mode_index] = (GuestRenderModeEntry){0};
  }
  *current = (GuestRenderModeEntry){0};
  for (method_index = 0; method_index < US_RENDER_MODE_METHOD_MAX; method_index++) {
    methods[method_index] = (GuestRenderModeMethod){0};
  }
  g_render_mode_stack_top = 8;
  g_render_mode_index = 0xffffffff;
  return;

}
