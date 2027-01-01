/*
 * Project I.G.I. (2000) - decompiled function 00405EC0
 *
 * Name      : Config_WriteGfx
 * Module    : config
 * Signature : void Config_WriteGfx(void * dataPtr, int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "config.h"
#include "../us_guest_types.h"

void Config_WriteGfx(void * dataPtr, int intValue)
{
  uint32_t filePtr = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  GuestPlayerProfile *profile = (GuestPlayerProfile *)igi_ptr((uintptr_t)(US_PROFILE_TABLE_BASE + (uint32_t)intValue * US_PROFILE_STRIDE));
  int32_t intValue1;
  int32_t intValue2;
  int32_t intValue3;
  int32_t entryOffset;
  uint8_t localVar_200 [512];

  intValue1 = Game_DataSymbolLoad(localVar_200,string_s_d_d_d_005383a8,"GOGfxDisp",
                              profile->gfx.width,profile->gfx.height,profile->gfx.depth);
  intValue2 = Game_DataSymbolLoad(localVar_200 + intValue1,string_s_s_00538364,"GOGfxDevice",
                              profile->gfx.device);
  intValue3 = Game_DataSymbolLoad(localVar_200 + intValue1 + intValue2,string_s_f_0053839c,"GOGfxGamma",
                              (double)profile->gfx.gamma);
  intValue3 = intValue1 + intValue2 + intValue3;
  intValue1 = Game_DataSymbolLoad(localVar_200 + intValue3,string_s_d_00538358,"GOGfxPerformance",
                              (uint32_t)profile->gfx.perfFlags);
  File_Write(filePtr,localVar_200,intValue3 + intValue1);
  return;

}
