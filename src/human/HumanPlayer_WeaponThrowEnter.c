/*
 * Project I.G.I. (2000) - decompiled function 0040F4F0
 *
 * Name      : HumanPlayer_WeaponThrowEnter
 * Module    : human
 * Signature : void HumanPlayer_WeaponThrowEnter(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_WeaponThrowEnter(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  float floatValue1;
  uint32_t get;
  int32_t type;
  int32_t find;
  uint32_t stackUint_8;

  find = humanView->human.view;
  get = WeaponSlots_Get((Task **)(uintptr_t)(human + 0x4c4), (int)(0));
  type = Weapon_GetType((void *)(uintptr_t)(get));
  Anim_Play(find + 0x68,0,*(uint32_t *)(type + 0x684),0,0);
  find = PhysicsObjType_Find((const char *)(uintptr_t)(type + 0x61c));
  floatValue1 = **(float **)(find + 0x2d4);
  humanView->human.grenadeTicking = 0;
  humanView->human.cookTime = 0;
  humanView->human.grenadeSound = 0;
  stackUint_8 = (uint32_t)(int64_t)ROUND(floatValue1 * 30.0);
  humanView->human.grenadeFuse = stackUint_8;
  *(CodePointer **)(stateMachine + 0x14) = HumanPlayer_WeaponThrowRun;
  return;

}
