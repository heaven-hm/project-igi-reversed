/*
 * Project I.G.I. (2000) - decompiled function 004B0EE0
 *
 * Name      : RenderMode_ForEach
 * Module    : render
 * Signature : uint32_t RenderMode_ForEach(CodePointer * param1, uint32_t param2)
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
#include "../us_guest_types.h"

uint32_t RenderMode_ForEach(CodePointer * param1, uint32_t param2)
{
  int32_t intValue2;
  int32_t localVar_8;
  uint32_t localVar_4;
  GuestRenderModeEntry *mode;

  intValue2 = 0;
  mode = (GuestRenderModeEntry *)igi_ptr((uintptr_t)US_RENDER_MODES_BASE);
  do {
    if (mode->used != '\0') {
      localVar_4 = mode->name;
      localVar_8 = intValue2;
      (*param1)(&localVar_8,param2);
    }
    mode = mode + 1;
    intValue2 = intValue2 + 1;
  } while (intValue2 < (int32_t)US_RENDER_MODE_MAX);
  return 0;
}
