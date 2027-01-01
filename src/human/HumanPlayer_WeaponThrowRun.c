/*
 * Project I.G.I. (2000) - decompiled function 0040F590
 *
 * Name      : HumanPlayer_WeaponThrowRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponThrowRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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
#include "../us_guest_types.h"

void HumanPlayer_WeaponThrowRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;
  uint32_t get;
  int32_t type;

  intValue1 = humanView->human.view;
  get = WeaponSlots_Get((Task **)(uintptr_t)(human + 0x4c4), (int)(0));
  type = Weapon_GetType((void *)(uintptr_t)(get));
  if (*(int32_t *)(intValue1 + 0x20c) == 4) {
    humanView->human.grenadeTicking = 1;
    get = Sound_Play(humanView->human.view,string_grenade_tick_1_00538e64);
    humanView->human.grenadeSound = get;
  }
  if (humanView->human.grenadeTicking != '\0') {
    humanView->human.cookTime = humanView->human.cookTime + 1;
  }
  if (((*(uint8_t *)(stateMachine + 8) & 1) != 0) && (humanView->human.input[6] == 0.0)) {
    Anim_Play(intValue1 + 0x68,0,*(uint32_t *)(type + 0x688),0,0);
    *(CodePointer **)(stateMachine + 0x14) = HumanPlayer_WeaponReleaseRun;
  }
  return;

}
