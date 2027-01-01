/*
 * Project I.G.I. (2000) - decompiled function 004595D0
 *
 * Name      : SoldierPistol_Die3Enter
 * Module    : human
 * Signature : void SoldierPistol_Die3Enter(SoldierSM * soldierStateMachine, Soldier * soldier)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph-weak)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void SoldierPistol_Die3Enter(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t param1 = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  int32_t param2 = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *param2View = (GuestSoldier *)igi_ptr((uintptr_t)(param2));
  int32_t get;

  get = WeaponSlots_Get((Task **)(uintptr_t)(param2 + 0x4c4), (int)(0));
  if (get != 0) {
    Weapon_Drop(get);
    WeaponSlots_Set((Task **)(uintptr_t)(param2 + 0x4c4), (int)(0), (Task *)(uintptr_t)(0));
  }
  Weapon_DeleteAll((Task *)(uintptr_t)(param2));
  param2View->human.crouch = 0;
  param2View->human.unk696 = 1;
  Anim_Play(param2 + 0x68,0,0x1e,0,0);
  Soldier_GetDeathVelocity((double *)(uintptr_t)(param2 + 0xd38), (Human *)(uintptr_t)(param2), (int)(param2View->model), (int)(0x1e));
  HumanViewCam((Human *)(uintptr_t)(param2), (int)(3));
  HumanView_LockPitch((HumanView *)(uintptr_t)(param2View->human.view));
  Human_FreezeView((Human *)(uintptr_t)(param2));
  Human_Say((Human *)(uintptr_t)(param2), (const char *)(uintptr_t)(string_ai_death_0053e640), (int)(4));
  Human_DisableLook((Human *)(uintptr_t)(param2));
  *(CodePointer **)(param1 + 0x14) = SoldierPistol_DieUpdate;
  return;

}
