/*
 * Project I.G.I. (2000) - decompiled function 005235A0
 *
 * Name      : LightmapInfo_MakeName
 * Module    : fx
 * Signature : void LightmapInfo_MakeName(LightmapInfo * lightmapInfo)
 * Evidence  : CFG gate PASS, structural score 0.75, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void LightmapInfo_MakeName(LightmapInfo * lightmapInfo)
{
  GuestLightmapInfo *self = (GuestLightmapInfo *)igi_ptr((uintptr_t)lightmapInfo);
  bool byteValue1;
  uint32_t dir;
  int32_t intValue3;
  int32_t intValue4;
  int32_t intValue5;
  uint8_t localVar_100 [256];

  intValue4 = 0;
  do {
    byteValue1 = false;
    Game_DataSymbolLoad(localVar_100,string_s_05d_0054f090,&globalPointer_globalData_0054f098,intValue4);
    g_lightmap_scan_name = localVar_100;
    g_lightmap_file_found = 0;
    dir = Lightmap_GetDir();
    File_ScanDir(dir);
    intValue5 = 0;
    if (0 < globalData_00a83a08) {
      do {
        uint32_t *directory_entries = (uint32_t *)igi_ptr((uintptr_t)globalData_00a83a04);
        char *entry_name = (char *)igi_ptr((uintptr_t)(directory_entries[intValue5] * globalData_00a83a10 + g_lightmap_info_pool));
        intValue3 = Crt_StringSearch(entry_name + 0x78, localVar_100);
        if (intValue3 != 0) {
          byteValue1 = true;
          break;
        }
        intValue5 = intValue5 + 1;
      } while (intValue5 < globalData_00a83a08);
    }
    if ((g_lightmap_file_found == 0) && (!byteValue1)) {
      Game_DataSymbolLoad(self->name,string_s_05d_0054f090,&globalPointer_globalData_0054f098,intValue4);
      return;
    }
    intValue4 = intValue4 + 1;
  } while( true );

}
