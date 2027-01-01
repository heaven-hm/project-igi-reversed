/*
 * Project I.G.I. (2000) - decompiled function 00424380
 *
 * Name      : MenuWindow_ForwardUpdateText
 * Module    : menu
 * Signature : void MenuWindow_ForwardUpdateText(MenuWindow * menuWindow)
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

void MenuWindow_ForwardUpdateText(MenuWindow * obj)
{
  rt_native_method_enter(0x00424380u, "MenuWindow_ForwardUpdateText", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(obj)));
  GuestTask *window = (GuestTask *)igi_ptr((uintptr_t)(obj));
  GuestTask *node = (GuestTask *)igi_ptr((uintptr_t)window->head);
  uint32_t *task_stack = (uint32_t *)igi_ptr((uintptr_t)US_TASK_STACK_BASE);
  if (node != NULL && node->next != 0u) {
    do {
      uint32_t value = 0u;
      if (node->next != 0u) {
        GuestTask *next_task = (GuestTask *)igi_ptr((uintptr_t)node->next);
        if (next_task->next != 0u)
          value = node->next;
      }
      task_stack[globalData_00afa7e0] = value;
      globalData_00afa7e0 = globalData_00afa7e0 + 1u;
      uint32_t event_id = MenuWindow_GetUpdateTextEvent();
      uint32_t event_slot = event_id * 0x180u + (uint32_t)node->type;
      GuestCodePointer handler = igi_guest_code_pointer(0x00A96AE0u + event_slot * 4u);
      if (handler != 0u) {
        uint32_t arguments[1] = { (uint32_t)igi_guest_addr(node) };
        (void)igi_call_guest(handler, 1u, arguments);
      }
      globalData_00afa7e0 = globalData_00afa7e0 - 1u;
      node = (GuestTask *)igi_ptr((uintptr_t)task_stack[globalData_00afa7e0]);
    } while (node != NULL);
  }
  return;
}
