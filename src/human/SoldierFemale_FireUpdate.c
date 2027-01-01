/*
 * Project I.G.I. (2000) - decompiled function 00453FB0
 *
 * Name      : SoldierFemale_FireUpdate
 * Module    : human
 * Signature : void SoldierFemale_FireUpdate(SoldierSM * soldierStateMachine, Soldier * soldier)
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

void SoldierFemale_FireUpdate(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  uint32_t uintValue1;
  CodePointer * charPtr2;
  uint32_t get;
  uint8_t stackBytes_8 [8];

  get = WeaponSlots_Get((Task **)(uintptr_t)(human + 0x4c4), (int)(0));
  Weapon_GetType((void *)(uintptr_t)(get));
  Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(stackBytes_8));
  uintValue1 = stateMachineView->input;
  if ((uintValue1 & 4) == 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 8;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x20);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if ((uintValue1 & 0x10000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 9;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x24);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if ((uintValue1 & 0x20000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 10;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x28);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if (humanView->human.input[6] != 0.0) {
    humanView->human.fire = 1;
  }
  if (((uintValue1 & 1) != 0) && ((uintValue1 & 0x200) == 0)) {
    stateMachineView->prev = stateMachineView->state;
    if ((uintValue1 & 0x200000) != 0) {
      stateMachineView->state = 5;
      charPtr2 = *(CodePointer **)(stateMachineView->states + 0x14);
      *(CodePointer **)(stateMachine + 0x14) = charPtr2;
      (*charPtr2)(stateMachine,human);
      return;
    }
    stateMachineView->state = 7;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x1c);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
  }
  return;

}
