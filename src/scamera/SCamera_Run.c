/*
 * Project I.G.I. (2000) - decompiled function 00442610
 *
 * Name      : SCamera_Run
 * Module    : scamera
 * Signature : void SCamera_Run(SCamera * sCamera)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"
#include "../us_guest_types.h"

void SCamera_Run(SCamera * sCamera)
{
  /* Reversed Mods sandbox: the camera module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_CAMERA))
    return;
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(sCamera));
  int32_t * ptrVal1;
  char expr;
  uint32_t uintValue3;
  uint32_t * uintPtr4;
  long double floatValue5;
  uint8_t stackUint_8;

  uintPtr4 = camera->object.task.head;
  if ((*uintPtr4 != 0) && (uintPtr4 != (uint32_t *)0x0)) {
    do {
      ptrVal1 = (int32_t *)*uintPtr4;
      if (ptrVal1 == (int32_t *)0x0) {
        uintValue3 = 0;
      }
      else {
        uintValue3 = -(uint32_t)(*ptrVal1 != 0) & (uint32_t)ptrVal1;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = uintValue3;
      g_task_stack_top = g_task_stack_top + 1;
      if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr4[7] * 4) != (CodePointer *)0x0) {
        (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr4[7] * 4))(uintPtr4);
      }
      uintPtr4 = *(uint32_t **)(&globalData_00afa6dc + g_task_stack_top * 4);
      g_task_stack_top = g_task_stack_top + -1;
    } while (uintPtr4 != (uint32_t *)0x0);
  }
  if (camera->exploded == '\0') {
    expr = VarString_HasExpr((VarString *)(uintptr_t)((int32_t)igi_guest_addr(camera) + 0x174));
    if (expr != '\0') {
      floatValue5 = (long double)VarString_EvalReal((VarString *)(uintptr_t)((int32_t)igi_guest_addr(camera) + 0x174), (Task *)(uintptr_t)((int32_t)igi_guest_addr(camera)));
      stackUint_8 = (uint8_t)(int64_t)ROUND(floatValue5);
      camera->on = stackUint_8;
      return;
    }
  }
  else {
    camera->on = 0;
  }
  return;

}
