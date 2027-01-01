/*
 * Project I.G.I. (2000) - decompiled function 0052CA00
 *
 * Name      : LevelScript_Shutdown
 * Module    : core
 * Signature : void LevelScript_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

void LevelScript_Shutdown(void)
{
  rt_native_method_enter(0x0052CA00u, "LevelScript_Shutdown", 0u);

  TaskEvent_Free(g_level_script_event);
  g_level_script_event = 0xff;
  TaskType_Free(g_level_script_type);
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_level_script_params)))));
  return;

}
