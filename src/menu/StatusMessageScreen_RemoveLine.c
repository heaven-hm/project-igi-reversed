/*
 * Project I.G.I. (2000) - decompiled function 00485D20
 *
 * Name      : StatusMessageScreen_RemoveLine
 * Module    : menu
 * Signature : void StatusMessageScreen_RemoveLine(StatusMessageScreen * statusMessageScreen, int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void StatusMessageScreen_RemoveLine(StatusMessageScreen * statusMessageScreen, int intValue)
{
  rt_native_method_enter(0x00485D20u, "StatusMessageScreen_RemoveLine", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(statusMessageScreen)), (uint64_t)(uint32_t)(intValue));
  GuestStatusMessageScreen *screen = (GuestStatusMessageScreen *)igi_ptr((uintptr_t)(statusMessageScreen));
  int32_t index = (int32_t)(intValue);
  int32_t message;
  GuestStatusMessage *message_view;
  GuestStatusLine *line;
  int32_t text_index;

  message = (int32_t)StatusMessageScreen_GetMessage(statusMessageScreen, (int)(index));
  if (message != 0) {
    message_view = (GuestStatusMessage *)igi_ptr((uintptr_t)(message));
    if (globalData_00bc2360 == 0) {
      message_view->tickFinished = 0;
    }
    else {
      message_view->tickFinished = *((uint32_t *)igi_ptr((uintptr_t)((globalData_00bc2360 + 0x68))));
    }
    message_view->isFinished = 1;
    message_view->ticksSinceFinished = 0;
  }
  line = &screen->lines[index];
  TaskRef_Remove(((Task **)igi_ptr((uintptr_t)line->msg)));
  line->msg = 0;
  line->used = 0;
  for (text_index = 0; text_index < 3; text_index++) {
    Text_Free(((Text *)igi_ptr((uintptr_t)line->texts[text_index])));
    line->texts[text_index] = 0;
  }
  return;

}
