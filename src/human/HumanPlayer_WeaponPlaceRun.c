/*
 * Project I.G.I. (2000) - decompiled function 0040F950
 *
 * Name      : HumanPlayer_WeaponPlaceRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponPlaceRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_WeaponPlaceRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  uint32_t human_address = (uint32_t)igi_guest_addr((const void *)(humanPlayer));
  uint32_t state_machine_address = (uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  uint32_t weapons_address = (uint32_t)igi_guest_addr(&self->human.weapons);
  uint32_t get;
  uint8_t stackBytes_8 [4];
  int32_t stackInt_4;

  if (self->human.fired == '\0') {
    stateMachine->prev = stateMachine->state;
    stateMachine->state = 1;
    CodePointer *state_handler = *(CodePointer **)((uint8_t *)igi_ptr((uintptr_t)stateMachine->states) + 4);
    memcpy(&stateMachine->run, &state_handler, sizeof(state_handler));
    (*state_handler)(state_machine_address, human_address);
    return;
  }
  HumanView_SetWeaponAngles((HumanView *)(uintptr_t)self->human.view, (float)(0xbf1c61aa), (float)(0xbeb2b8c3));
  get = WeaponSlots_Get((Task **)(uintptr_t)weapons_address, (int)(0));
  Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(stackBytes_8));
  if ((stackInt_4 == 0) && (globalData_0056e214 == '\0') && !igi_ammo_mode()) {
    HumanPlayer_CycleWeapon((HumanPlayer *)(uintptr_t)(human_address), (int)(1));
    CodePointer lower_handler = (CodePointer)HumanPlayer_WeaponLowerRun;
    memcpy(&stateMachine->run, &lower_handler, sizeof(lower_handler));
    return;
  }
  Weapon_UseAmmo(get,(globalData_0056e214 != '\0') || igi_ammo_mode());
  HumanView_SetWeaponTarget((HumanView *)(uintptr_t)self->human.view, (float)(0), (float)(0), (float)(0x3d6e4bae), (float)(0x3d082b3f));
  CodePointer recover_handler = (CodePointer)HumanPlayer_WeaponRecoverRun;
  memcpy(&stateMachine->run, &recover_handler, sizeof(recover_handler));
  return;

}
