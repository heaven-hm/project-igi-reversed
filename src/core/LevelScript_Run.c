/*
 * Project I.G.I. (2000) - decompiled function 0052C900
 *
 * Name      : LevelScript_Run
 * Module    : core
 * Signature : void LevelScript_Run(LevelScript * levelScript)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void LevelScript_Run(LevelScript * levelScript)
{
  /* Reversed Mods sandbox: the script module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_SCRIPT))
    return;
  int32_t list = (int32_t)igi_guest_addr((const void *)(levelScript));
  GuestLevelScript *script = (GuestLevelScript *)igi_ptr((uintptr_t)list);
  int32_t * ptrVal1;
  int32_t intValue2;
  uint32_t changedEvent;
  uint32_t * uintPtr4;
  uint32_t stackUint_8;
  char stackChar_4;

  if (script->current == 0) {
    uintPtr4 = (uint32_t *)igi_ptr((uintptr_t)script->task.head);
    script->current = -(uint32_t)(*uintPtr4 != 0) & (uint32_t)igi_guest_addr(uintPtr4);
    if ((*uintPtr4 != 0) && (uintPtr4 != (uint32_t *)0x0)) {
      do {
        ptrVal1 = (int32_t *)*uintPtr4;
        if (ptrVal1 == (int32_t *)0x0) {
          changedEvent = 0;
        }
        else {
          changedEvent = -(uint32_t)(*ptrVal1 != 0) & (uint32_t)ptrVal1;
        }
        (&globalData_00afa6e0)[g_task_stack_top] = changedEvent;
        g_task_stack_top = g_task_stack_top + 1;
        changedEvent = Param_GetChangedEvent();
        if ((CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr4[7]] != (CodePointer *)0x0
           ) {
          (*(CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr4[7]])(uintPtr4,0);
        }
        g_task_stack_top = g_task_stack_top + -1;
        uintPtr4 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
      } while (uintPtr4 != (uint32_t *)0x0);
    }
  }
  while( true ) {
    intValue2 = (int32_t)script->current;
    stackUint_8 = script->stackValue;
    stackChar_4 = '\0';
    if ((intValue2 == 0) ||
       ((*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)*(uint16_t *)(intValue2 + 0x1c) + (uint32_t)g_level_script_event * 0x180])
                  (intValue2,&stackUint_8), stackChar_4 == '\0')) break;
    ptrVal1 = (int32_t *)**(uint32_t **)(list + 0x24);
    if (ptrVal1 == (int32_t *)0x0) {
      script->current = 0;
    }
    else {
      script->current = -(uint32_t)(*ptrVal1 != 0) & (uint32_t)igi_guest_addr(ptrVal1);
    }
  }
  return;

}
