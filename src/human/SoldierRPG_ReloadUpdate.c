/*
 * Project I.G.I. (2000) - decompiled function 004564B0
 *
 * Name      : SoldierRPG_ReloadUpdate
 * Module    : human
 * Signature : void SoldierRPG_ReloadUpdate(SoldierSM * soldierStateMachine, Soldier * soldier)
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

void SoldierRPG_ReloadUpdate(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(soldier));
  uint32_t uintValue1;
  CodePointer * charPtr2;
  uint32_t get;

  get = WeaponSlots_Get((Task **)(uintptr_t)(human + 0x4c4), (int)(0));
  uintValue1 = stateMachineView->input;
  if ((uintValue1 & 4) == 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0xb;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x2c);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if ((uintValue1 & 0x10000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0xc;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x30);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if ((uintValue1 & 0x20000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0xd;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x34);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
    return;
  }
  if ((uintValue1 & 1) != 0) {
    Weapon_UseAmmo(get,1);
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 7;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x1c);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
  }
  return;

}
