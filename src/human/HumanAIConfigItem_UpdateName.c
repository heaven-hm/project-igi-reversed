/*
 * Project I.G.I. (2000) - decompiled function 00406D40
 *
 * Name      : HumanAIConfigItem_UpdateName
 * Module    : human
 * Signature : void HumanAIConfigItem_UpdateName(HumanAIConfigItem * humanAIConfigItem)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"

void HumanAIConfigItem_UpdateName(HumanAIConfigItem * humanAIConfigItem)
{
  rt_native_method_enter(0x00406D40u, "HumanAIConfigItem_UpdateName", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanAIConfigItem)));
  int32_t item = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanAIConfigItem)))));
  uint32_t name;
  uint32_t difficultyName;
  uint32_t scriptBuffer;

  scriptBuffer = scratch_alloc(256u, 4u);
  name = AIType_GetName((int)(*((uint32_t *)igi_ptr((uintptr_t)((item + 0x24))))));
  difficultyName = Config_GetDifficultyName((int)(*((uint32_t *)igi_ptr((uintptr_t)((item + 0x20))))));
  /* Retail formats "%s, %s" with both the AI type name and the difficulty name (the two pushes
     at 0x00406D63/0x00406D64). The 3-argument C bridge to the variadic sprintf drops the
     extra argument, so the call carries the full retail argument list explicitly. */
  {
    uint32_t arguments[4] = { scriptBuffer, (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((&string_s_s_00538400))))), name, difficultyName };
    (void)igi_call_guest(0x004A53B3u, 4u, arguments);
  }
  Debug_Log();
  return;

}
