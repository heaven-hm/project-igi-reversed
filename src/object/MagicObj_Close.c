/*
 * Project I.G.I. (2000) - decompiled function 004D9F60
 *
 * Name      : MagicObj_Close
 * Module    : object
 * Signature : void MagicObj_Close(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "object.h"

void MagicObj_Close(void)
{
  rt_native_method_enter(0x004D9F60u, "MagicObj_Close", 0u);
  TaskType_Free((uint16_t)(g_magic_type));
  g_magic_type = 0x181;
  TaskEvent_Free(g_magic_move_event);
  g_magic_move_event = 0xff;
  TaskEvent_Free(g_magic_event1);
  g_magic_event1 = 0xff;
  return;

}
