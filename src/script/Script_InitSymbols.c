/*
 * Project I.G.I. (2000) - decompiled function 004BACD0
 *
 * Name      : Script_InitSymbols
 * Module    : script
 * Signature : void Script_InitSymbols(void)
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

void Script_InitSymbols(void)
{
  rt_native_method_enter(0x004BACD0u, "Script_InitSymbols", 0u);
  uint32_t * ref_blocks_sentinel = &globalData_00a43ea4;
  uint32_t * ref_blocks_head = &g_script_ref_blocks;
  uint32_t * free_refs_sentinel = &globalData_00a43eb4;
  uint32_t * free_refs_head = &g_script_ref_free;
  uint32_t * live_refs_sentinel = &globalData_00a43e94;
  uint32_t * live_refs_head = &g_script_refs;

  g_script_symbols = igi_guest_addr(SymbolTable_Create((unsigned int)(4999)));
  g_script_ref_peak = 0;
  g_script_ref_count = 0;
  g_script_ref_blocks = igi_guest_addr(ref_blocks_sentinel);
  _globalData_00a43ea8 = igi_guest_addr(ref_blocks_head);
  _globalData_00a43ea4 = 0;
  g_script_ref_free = igi_guest_addr(free_refs_sentinel);
  _globalData_00a43eb8 = igi_guest_addr(free_refs_head);
  _globalData_00a43eb4 = 0;
  g_script_refs = igi_guest_addr(live_refs_sentinel);
  _globalData_00a43e98 = igi_guest_addr(live_refs_head);
  _globalData_00a43e94 = 0;
  return;

}
