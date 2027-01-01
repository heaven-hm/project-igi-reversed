/*
 * Project I.G.I. (2000) - decompiled function 0048DD10
 *
 * Name      : AICombat_KneelReload
 * Module    : ai
 * Signature : char AICombat_KneelReload(HumanAI * humanAI)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph-weak)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

char AICombat_KneelReload(HumanAI * humanAI)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  char charValue1;
  uint32_t get;
  int32_t aiStack_8 [2];

  get = WeaponSlots_Get((Task **)(uintptr_t)(ai->humanTask + 0x4c4), (int)(0));
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Kneel_Reload_00541aac);
  HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(1), (float)(0x3f800000));
  Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(aiStack_8));
  if (aiStack_8[0] != 0) {
    charValue1 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(1));
    if (charValue1 != '\0') {
      ai->reloadToggle = ai->reloadToggle ^ 1;
      return (char)(1);
    }
  }
  ai->ctrl6 = 0;
  if (ai->reloadToggle == '\0') {
    Weapon_UseAmmo(get,1);
    return (char)(0);
  }
  ai->ctrl8 = 0x3f800000;
  return (char)(0);

}
