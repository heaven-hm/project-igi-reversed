/*
 * Project I.G.I. (2000) - decompiled function 0041FF30
 *
 * Name      : SlideBar_Layout
 * Module    : menu
 * Signature : void SlideBar_Layout(SlideBar * slideBar2)
 * Evidence  : CFG gate PASS, structural score 0.75, confidence 5/6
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

void SlideBar_Layout(SlideBar * slideBar2)
{
  GuestSlideBar *self = (GuestSlideBar *)igi_ptr((uintptr_t)slideBar2);
  int32_t slideBar = (int32_t)igi_guest_addr((const void *)(slideBar2));
  char expr;
  int32_t loadEvent;
  GuestTask *node;
  uint32_t *taskStack;
  long double floatValue6;
  uint32_t stackUint_8;

  expr = VarString_HasExpr((VarString *)&self->valueExpr);
  if (expr != '\0') {
    floatValue6 = (long double)VarString_EvalReal((VarString *)&self->valueExpr, (Task *)(uintptr_t)(slideBar));
    stackUint_8 = (uint32_t)(int64_t)ROUND(floatValue6);
    self->steps = stackUint_8;
  }
  expr = VarString_HasExpr((VarString *)&self->loadExpr);
  if (expr != '\0') {
    if (self->steps == 0) {
      floatValue6 = (long double)VarString_EvalReal((VarString *)&self->loadExpr, (Task *)(uintptr_t)(slideBar));
      self->value = (double)floatValue6;
    }
    else {
      floatValue6 = (long double)VarString_EvalReal((VarString *)&self->loadExpr, (Task *)(uintptr_t)(slideBar));
      stackUint_8 = (uint32_t)(int64_t)ROUND(floatValue6);
      SlideBar_SetPos((SlideBar *)(uintptr_t)(slideBar), (int)(stackUint_8));
    }
  }
  node = (GuestTask *)igi_ptr((uintptr_t)self->task.head);
  taskStack = (uint32_t *)igi_ptr((uintptr_t)US_TASK_STACK_BASE);
  if (node != NULL && node->next != 0u) {
    do {
      uint32_t value = 0u;
      if (node->next != 0u) {
        GuestTask *next_task = (GuestTask *)igi_ptr((uintptr_t)node->next);
        if (next_task->next != 0u)
          value = node->next;
      }
      taskStack[globalData_00afa7e0] = value;
      globalData_00afa7e0 = globalData_00afa7e0 + 1u;
      loadEvent = MenuWindow_GetLoadEvent();
      if ((CodePointer *)(&globalData_00a96ae0)[loadEvent * 0x180 + (uint32_t)node->type] != (CodePointer *)0x0) {
        (*(CodePointer *)(&globalData_00a96ae0)[loadEvent * 0x180 + (uint32_t)node->type])(node);
      }
      globalData_00afa7e0 = globalData_00afa7e0 - 1u;
      node = (GuestTask *)igi_ptr((uintptr_t)taskStack[globalData_00afa7e0]);
    } while (node != NULL);
  }
  return;

}
