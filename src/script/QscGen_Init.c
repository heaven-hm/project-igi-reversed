/*
 * Project I.G.I. (2000) - decompiled function 004BC920
 *
 * Name      : QscGen_Init
 * Module    : script
 * Signature : void QscGen_Init(void)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "script.h"

void QscGen_Init(void)
{
  rt_native_method_enter(0x004BC920u, "QscGen_Init", 0u);
  g_qsc_gen_error_fn = 0;
  g_qsc_gen_log_fn = 0;
  _globalData_00a442b8 = 0;
  g_qsc_gen_error_data = 0;
  _globalData_00a442bc = 0;
  g_qsc_gen_log_data = 0;
  return;

}
