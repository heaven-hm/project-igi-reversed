/*
 * Project I.G.I. (2000) - decompiled function 0041E500
 *
 * Name      : ToggleBox_Save
 * Module    : menu
 * Signature : void ToggleBox_Save(ToggleBox * toggleBox)
 * Evidence  : CFG gate PASS, structural score 0.667, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void ToggleBox_Save(ToggleBox * obj)
{
  rt_native_method_enter(0x0041E500u, "ToggleBox_Save", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(obj)));
  GuestToggleBox *self = (GuestToggleBox *)igi_ptr((uintptr_t)obj);
  uint32_t task = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((obj)))));
  GuestTask *node;
  if (VarString_HasExpr(((void *)igi_ptr((uintptr_t)((VarString *)&self->forward)))) != 0)
    (void)MenuExpr_Eval((int32_t)(task + 0xFCu));
  node = (GuestTask *)igi_ptr((uintptr_t)self->window.task.head);
  if (node != NULL && node->next != 0u) {
    uint32_t *task_stack = (uint32_t *)igi_ptr((uintptr_t)US_TASK_STACK_BASE);
    do {
      uint32_t value = 0u;
      if (node->next != 0u) {
        GuestTask *next_task = (GuestTask *)igi_ptr((uintptr_t)node->next);
        if (next_task->next != 0u)
          value = node->next;
      }
      task_stack[globalData_00afa7e0] = value;
      globalData_00afa7e0 = globalData_00afa7e0 + 1u;
      uint32_t event_id = MenuWindow_GetSaveEvent();
      uint32_t event_slot = event_id * 0x180u + (uint32_t)node->type;
      GuestCodePointer handler = igi_guest_code_pointer(0x00A96AE0u + event_slot * 4u);
      if (handler != 0u) {
        uint32_t arguments[2] = { (uint32_t)igi_guest_addr(node), 0u };
        (void)igi_call_guest(handler, 1u, arguments);
      }
      globalData_00afa7e0 = globalData_00afa7e0 - 1u;
      node = (GuestTask *)igi_ptr((uintptr_t)task_stack[globalData_00afa7e0]);
    } while (node != NULL);
  }
  return;
}
