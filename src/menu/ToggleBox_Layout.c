/*
 * Project I.G.I. (2000) - decompiled function 0041E420
 *
 * Name      : ToggleBox_Layout
 * Module    : menu
 * Signature : void ToggleBox_Layout(ToggleBox * toggleBox)
 * Evidence  : CFG gate PASS, structural score 0.8, confidence 5/6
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

void ToggleBox_Layout(ToggleBox * toggleBox)
{
  GuestToggleBox *self = (GuestToggleBox *)igi_ptr((uintptr_t)toggleBox);
  int32_t textBox = (int32_t)igi_guest_addr((const void *)(toggleBox));
  char expr;
  int32_t loadEvent;
  uint32_t string;
  uint32_t string2;
  GuestTask *node;

  string2 = self->window.menu;
  expr = VarString_HasExpr((VarString *)&self->value);
  if (expr != '\0') {
    loadEvent = MenuExpr_Eval(textBox + 0xac,textBox);
    self->isOn = (loadEvent != 0);
  }
  string = MenuManager_GetString((MenuManager *)igi_ptr((uintptr_t)string2), (const char *)(uintptr_t)(&globalPointer_globalData_0053b688));
  Text_SetString((Text *)igi_ptr((uintptr_t)self->yes), (const char *)(uintptr_t)(string));
  string2 = MenuManager_GetString((MenuManager *)igi_ptr((uintptr_t)string2), (const char *)(uintptr_t)(&globalData_0053b684));
  Text_SetString((Text *)igi_ptr((uintptr_t)self->no), (const char *)(uintptr_t)(string2));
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
      globalData_00afa7e0 = globalData_00afa7e0 + 1;
      loadEvent = MenuWindow_GetLoadEvent();
      GuestCodePointer handler = igi_guest_code_pointer(0x00A96AE0u + ((uint32_t)loadEvent * 0x180u + (uint32_t)node->type) * 4u);
      if (handler != 0u) {
        uint32_t arguments[1] = { (uint32_t)igi_guest_addr(node) };
        (void)igi_call_guest(handler, 1u, arguments);
      }
      globalData_00afa7e0 = globalData_00afa7e0 + -1;
      node = (GuestTask *)igi_ptr((uintptr_t)task_stack[globalData_00afa7e0]);
    } while (node != NULL);
  }
  return;

}
