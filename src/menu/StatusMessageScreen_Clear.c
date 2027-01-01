/*
 * Project I.G.I. (2000) - decompiled function 004868D0
 *
 * Name      : StatusMessageScreen_Clear
 * Module    : menu
 * Signature : uint32_t StatusMessageScreen_Clear(int32_t text)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

uint32_t StatusMessageScreen_Clear(int32_t text)
{
  rt_native_method_enter(0x004868D0u, "StatusMessageScreen_Clear", 1u, (uint64_t)(uint32_t)(text));
  GuestStatusMessageScreen *screen = (GuestStatusMessageScreen *)igi_ptr((uintptr_t)(text));
  int32_t slot_index;

  for (slot_index = 0; slot_index < 0x18; slot_index++) {
    if (screen->lines[slot_index].used != '\0') {
      StatusMessageScreen_RemoveLine(((StatusMessageScreen *)igi_ptr((uintptr_t)((text)))), (int)(slot_index));
    }
  }
  return 0;
}
