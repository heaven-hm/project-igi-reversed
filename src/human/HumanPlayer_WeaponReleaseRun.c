/*
 * Project I.G.I. (2000) - decompiled function 0040F640
 *
 * Name      : HumanPlayer_WeaponReleaseRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponReleaseRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanPlayer_WeaponReleaseRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  uint32_t human_address = (uint32_t)igi_guest_addr((const void *)(humanPlayer));
  uint32_t state_machine_address = (uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  uint32_t view_address = self->human.view;
  GuestHumanView *view = (GuestHumanView *)igi_ptr((uintptr_t)view_address);
  uint32_t weapons_address = (uint32_t)igi_guest_addr(&self->human.weapons);
  uint32_t get;
  GuestWeaponType *weapon_type;
  uint8_t stackBytes_8 [4];
  int32_t stackInt_4;

  get = WeaponSlots_Get((Task **)(uintptr_t)weapons_address, (int)(0));
  weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)(Weapon_GetType((void *)(uintptr_t)(get))));
  self->human.cookTime = self->human.cookTime + 1;
  if (view->weaponAnimState == 3) {
    self->human.fire = 1;
    if (self->human.grenadeSound != 0) {
      Sound_Stop(self->human.grenadeSound);
      self->human.grenadeSound = 0;
    }
  }
  if ((stateMachine->input & 1) != 0) {
    Anim_Play((int32_t)(view_address + 0x68),0,(uint32_t)weapon_type->anim[0],0,0);
    HumanView_SetWeaponAngles((HumanView *)(uintptr_t)view_address, (float)(0xbf1c61aa), (float)(0xbeb2b8c3));
    HumanView_SetWeaponTarget((HumanView *)(uintptr_t)view_address, (float)(0), (float)(0), (float)(0x3d6e4bae), (float)(0x3d082b3f));
    Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(stackBytes_8));
    if ((stackInt_4 == 0) && (globalData_0056e214 == '\0') && !igi_ammo_mode()) {
      HumanPlayer_CycleWeapon((HumanPlayer *)(uintptr_t)(human_address), (int)(1));
      CodePointer lower_handler = (CodePointer)HumanPlayer_WeaponLowerRun;
      memcpy(&stateMachine->run, &lower_handler, sizeof(lower_handler));
      return;
    }
    Weapon_UseAmmo(get,(globalData_0056e214 != '\0') || igi_ammo_mode());
    CodePointer recover_handler = (CodePointer)HumanPlayer_WeaponRecoverRun;
    memcpy(&stateMachine->run, &recover_handler, sizeof(recover_handler));
  }
  return;

}
