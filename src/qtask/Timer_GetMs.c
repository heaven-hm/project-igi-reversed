/*
 * Project I.G.I. (2000) - decompiled function 00490370
 *
 * Name      : Timer_GetMs
 * Module    : qtask
 * Signature : int32_t Timer_GetMs(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "qtask.h"

int32_t Timer_GetMs(void)
{
  /* Reversed Mods sandbox: the scene time switch runs only while its ini switch is on. */
  if (!igi_sandbox_scene(IGI_SANDBOX_SCENE_TIME))
    return 0;
  rt_native_method_enter(0x00490370u, "Timer_GetMs", 0u);
  DWORD DVar1;

  DVar1 = GetTickCount();
  /* Reversed Mods: slow motion scales the elapsed game time here, in the
   * tick body every task timer reads. */
  return (int32_t)igi_slow_ms(DVar1 - _globalData_005c8e34);
}
