/*
 * Project I.G.I. (2000) - decompiled function 00486CD0
 *
 * Name      : StatusScreen_Run
 * Module    : menu
 * Signature : void StatusScreen_Run(StatusScreen * statusScreen)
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

void StatusScreen_Run(StatusScreen * statusScreen)
{
  GuestStatusScreen *self = (GuestStatusScreen *)igi_ptr((uintptr_t)statusScreen);
  int32_t text = (int32_t)igi_guest_addr((const void *)(statusScreen));
  float floatValue2;
  GuestTask *node;
  uint32_t *taskStack;

  floatValue2 = self->animationTime + 0.06666667;
  self->animationTime = floatValue2;
  if (2.0 < floatValue2) {
    self->animationTime = 0.0f;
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
      if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)node->type * 4) != (CodePointer *)0x0) {
        (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)node->type * 4))((uint32_t *)igi_ptr((uintptr_t)node));
      }
      globalData_00afa7e0 = globalData_00afa7e0 - 1u;
      node = (GuestTask *)igi_ptr((uintptr_t)taskStack[globalData_00afa7e0]);
    } while (node != NULL);
  }
  return;

}
