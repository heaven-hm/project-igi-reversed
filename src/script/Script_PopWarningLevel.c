/*
 * Project I.G.I. (2000) - decompiled function 004B89C0
 *
 * Name      : Script_PopWarningLevel
 * Module    : script
 * Signature : void Script_PopWarningLevel(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "script.h"

void Script_PopWarningLevel(void)
{
  rt_native_method_enter(0x004B89C0u, "Script_PopWarningLevel", 0u);
  if (g_script_warning_sp < 0x100) {
    g_script_warning_level = *((uint32_t *)igi_ptr((uintptr_t)((&globalData_00a965c0 + g_script_warning_sp * 4))));
    g_script_warning_sp = g_script_warning_sp + 1;
    return;
  }
  Error_Show(((const char *)igi_ptr((uintptr_t)((string_Script_Stack_overflow_00547328)))));
  do {
                    // WARNING: Do nothing block with infinite loop
  } while( true );

}
