/*
 * Project I.G.I. (2000) - decompiled function 00487860
 *
 * Name      : ConditionalContainer_Show
 * Module    : sound
 * Signature : void ConditionalContainer_Show(ConditionalContainer * conditionalContainer)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"
#include "../us_guest_types.h"

void ConditionalContainer_Show(ConditionalContainer * conditionalContainer)
{
  int32_t count = (int32_t)igi_guest_addr((const void *)(conditionalContainer));
  GuestConditionalContainer *self = (GuestConditionalContainer *)igi_ptr((uintptr_t)(conditionalContainer));
  int32_t * ptrVal1;
  uint32_t event0;
  uint32_t * uintPtr3;
  uint32_t stackUint_c;
  uint32_t world;
  uint32_t stackUint_4;

  if (self->shown == '\0') {
    stackUint_c = 0;
    world = Game_GetWorld();
    uintPtr3 = (uint32_t *)(uintptr_t)self->task.head;
    stackUint_4 = 2;
    if ((*uintPtr3 != 0) && (uintPtr3 != (uint32_t *)0x0)) {
      do {
        ptrVal1 = (int32_t *)*uintPtr3;
        if (ptrVal1 == (int32_t *)0x0) {
          event0 = 0;
        }
        else {
          event0 = -(uint32_t)(*ptrVal1 != 0) & (uint32_t)ptrVal1;
        }
        (&globalData_00afa6e0)[g_task_stack_top] = event0;
        g_task_stack_top = g_task_stack_top + 1;
        event0 = World_GetEvent0();
        if ((CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr3[7]] != (CodePointer *)0x0
           ) {
          (*(CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr3[7]])
                    (uintPtr3,&stackUint_c);
        }
        g_task_stack_top = g_task_stack_top + -1;
        uintPtr3 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
      } while (uintPtr3 != (uint32_t *)0x0);
    }
    self->shown = 1;
  }
  return;

}
