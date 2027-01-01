/*
 * Project I.G.I. (2000) - decompiled function 00485FB0
 *
 * Name      : StatusMessageScreen_GetFont
 * Module    : menu
 * Signature : void * StatusMessageScreen_GetFont(StatusMessageScreen * statusMessageScreen, int intValue)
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

void * StatusMessageScreen_GetFont(StatusMessageScreen * statusMessageScreen, int intValue)
{
  rt_native_method_enter(0x00485FB0u, "StatusMessageScreen_GetFont", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(statusMessageScreen)), (uint64_t)(uint32_t)(intValue));
  uint32_t index = (uint32_t)(intValue);
  int32_t message;
  uint32_t font;
  GuestStatusMessage *message_view;

  message = (int32_t)(uintptr_t)StatusMessageScreen_GetMessage(statusMessageScreen, (int)(index));
  if (message == 0) {
    return ((void *)igi_ptr((uintptr_t)(igi_guest_ptr((uint32_t)(0)))));
  }
  message_view = (GuestStatusMessage *)igi_ptr((uintptr_t)(message));
  if (message_view->plain == '\0') {
    font = (uint32_t)(uintptr_t)MenuManager_FindFont(((MenuManager *)igi_ptr((uintptr_t)((*((uint32_t *)igi_ptr((uintptr_t)((g_level_flow + 0x120)))))))), ((const char *)igi_ptr((uintptr_t)((string_font1_fnt_0053b574)))));
    return ((void *)igi_ptr((uintptr_t)(igi_guest_ptr((uint32_t)(font)))));
  }
  font = (uint32_t)(uintptr_t)MenuManager_FindFont(((MenuManager *)igi_ptr((uintptr_t)((*((uint32_t *)igi_ptr((uintptr_t)((g_level_flow + 0x120)))))))), ((const char *)igi_ptr((uintptr_t)((string_font4_fnt_0053b550)))));
  return ((void *)igi_ptr((uintptr_t)(igi_guest_ptr((uint32_t)(font)))));

}
