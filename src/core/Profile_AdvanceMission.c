/*
 * Project I.G.I. (2000) - decompiled function 00406340
 *
 * Name      : Profile_AdvanceMission
 * Module    : core
 * Signature : void Profile_AdvanceMission(int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void Profile_AdvanceMission(int intValue)
{
  rt_native_method_enter(0x00406340u, "Profile_AdvanceMission", 1u, (uint64_t)(uint32_t)(intValue));
  int32_t mission = (int32_t)(intValue);
  int32_t first;

  first = Mission_GetFirst();
  while ((first != -1 && (first != mission))) {
    int32_t find = Mission_Find((int)(first));
    GuestPlayerProfile *profile = (GuestPlayerProfile *)igi_ptr((uintptr_t)Profile_GetActive());
    if (first == profile->activeMission) {
      profile->activeMission = mission;
    }
    GuestMission *record = (GuestMission *)igi_ptr((uintptr_t)find);
    first = record->next;
  }
  return;

}
