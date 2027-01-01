/*
 * Project I.G.I. (2000) - decompiled function 004F18C0
 *
 * Name      : Param_Close
 * Module    : script
 * Signature : void Param_Close(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "script.h"

void Param_Close(void)
{
  rt_native_method_enter(0x004F18C0u, "Param_Close", 0u);
  ParamEvent_Free((char)(g_param_op_format));
  ParamEvent_Free((char)(g_param_op_parse));
  ParamEvent_Free((char)(g_param_op_copy));
  ParamEvent_Free((char)(g_param_op_paste));
  ParamEvent_Free((char)(g_param_op_size));
  ParamEvent_Free((char)(g_param_op_arg_count));
  g_param_op_format = 0xff;
  g_param_op_parse = 0xff;
  g_param_op_copy = 0xff;
  g_param_op_paste = 0xff;
  g_param_op_size = 0xff;
  g_param_op_arg_count = 0xff;
  TaskEvent_Free(g_param_table_event);
  TaskEvent_Free(g_param_changed_event);
  g_param_table_event = 0xff;
  g_param_changed_event = 0xff;
  return;

}
