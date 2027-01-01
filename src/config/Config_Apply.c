/*
 * Project I.G.I. (2000) - decompiled function 00405B30
 *
 * Name      : Config_Apply
 * Module    : config
 * Signature : void Config_Apply(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "config.h"
#include "../us_guest_types.h"

void Config_Apply(void)
{
  long double musicVolume;
  GuestPlayerProfile *profiles = (GuestPlayerProfile *)igi_ptr((uintptr_t)US_PROFILE_TABLE_BASE);
  uint8_t localVar_100 [256];

  if (g_language_alias_set != '\0') {
    Alias_Remove((const char *)(uintptr_t)(string_LANGUAGE_005382dc));
  }
  Game_DataSymbolLoad(localVar_100,string_LOCAL_language_s_0053831c,
                      "ENGLISH" + profiles[g_active_profile].language * 0x10);
  Alias_Set((const char *)(uintptr_t)(string_LANGUAGE_005382dc), (const char *)(uintptr_t)(localVar_100));
  g_language_alias_set = 1;
  musicVolume = (long double)Profile_GetMusicVolume();
  musicVolume = (long double)Profile_GetMusicVolume();
  Music_SetVolume((float)((float)((float)musicVolume)), (float)((float)0));
  musicVolume = (long double)Profile_GetSfxVolume();
  Music_SetSfxVolume((float)((float)musicVolume));
  return;

}
