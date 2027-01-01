/*
 * Project I.G.I. (2000) - decompiled function 004EBFC0
 *
 * Name      : AnimTrigger_Shutdown
 * Module    : anim
 * Signature : void AnimTrigger_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"

void AnimTrigger_Shutdown(void)
{
  rt_native_method_enter(0x004EBFC0u, "AnimTrigger_Shutdown", 0u);
  int32_t * ptrVal1;
  int32_t intValue2;

  intValue2 = 0;
  if (0 < g_anim_trigger_count) {
    ptrVal1 = &globalData_00a5ec88;
    do {
      if (*ptrVal1 != 0) {
        Mem_Free(((void *)igi_ptr((uintptr_t)((*ptrVal1)))));
        *ptrVal1 = 0;
      }
      intValue2 = intValue2 + 1;
      ptrVal1 = ptrVal1 + 3;
    } while (intValue2 < g_anim_trigger_count);
  }
  TaskEvent_Free(((uint32_t)(((uint64_t)((int3)((uint32_t)g_anim_trigger_count >> 8)) << 8) | ((uint64_t)(g_anim_trigger_fire_event) & 0xFFULL))));
  g_anim_trigger_fire_event = 0xff;
  TaskEvent_Free(g_anim_trigger_size_event);
  g_anim_trigger_size_event = 0xff;
  TaskEvent_Free(g_anim_trigger_parse_event);
  g_anim_trigger_parse_event = 0xff;
  return;

}
