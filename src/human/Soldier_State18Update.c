/*
 * Project I.G.I. (2000) - decompiled function 0045AB00
 *
 * Name      : Soldier_State18Update
 * Module    : human
 * Signature : void Soldier_State18Update(SoldierSM * soldierStateMachine, Soldier * soldier)
 * Evidence  : CFG gate PASS, structural score 0.25, confidence 5/6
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

void Soldier_State18Update(SoldierSM * soldierStateMachine, Soldier * soldier)
{
  int32_t param1 = (int32_t)igi_guest_addr((const void *)(soldierStateMachine));
  GuestHumanPlayerSM *param1View = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(param1));
  int32_t param2 = (int32_t)igi_guest_addr((const void *)(soldier));
  GuestSoldier *param2View = (GuestSoldier *)igi_ptr((uintptr_t)(param2));
  uint32_t uintValue1;
  CodePointer * charPtr2;
  uint32_t get;
  uint8_t stackBytes_8 [8];

  get = WeaponSlots_Get((Task **)(uintptr_t)(param2 + 0x4c4), (int)(0));
  Weapon_GetType((void *)(uintptr_t)(get));
  Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(stackBytes_8));
  uintValue1 = param1View->input;
  if ((uintValue1 & 4) == 0) {
    param1View->prev = param1View->state;
    param1View->state = 0x1d;
    charPtr2 = *(CodePointer **)(param1View->states + 0x74);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
    return;
  }
  if ((uintValue1 & 0x10000) != 0) {
    param1View->prev = param1View->state;
    param1View->state = 0x1e;
    charPtr2 = *(CodePointer **)(param1View->states + 0x78);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
    return;
  }
  if ((uintValue1 & 0x20000) != 0) {
    param1View->prev = param1View->state;
    param1View->state = 0x20;
    charPtr2 = *(CodePointer **)(param1View->states + 0x80);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
    return;
  }
  Weapon_UseAmmo(get,1);
  if (param2View->human.input[6] != 0.0) {
    param2View->human.fire = 1;
  }
  if ((param1View->input & 0x1000000) == 0) {
    if ((uintValue1 & 0x40000) == 0) {
      param1View->prev = param1View->state;
      param1View->state = 2;
      charPtr2 = *(CodePointer **)(param1View->states + 8);
      *(CodePointer **)(param1 + 0x14) = charPtr2;
      (*charPtr2)(param1,param2);
      return;
    }
    param1View->prev = param1View->state;
    param1View->state = 3;
    charPtr2 = *(CodePointer **)(param1View->states + 0xc);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
    return;
  }
  if ((uintValue1 & 0x80) == 0) {
    param1View->prev = param1View->state;
    param1View->state = 0;
    charPtr2 = (CodePointer *)**(uint32_t **)(param1 + 4);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
    return;
  }
  if (((uintValue1 & 1) != 0) && ((uintValue1 & 0x200) == 0)) {
    param1View->prev = param1View->state;
    param1View->state = 0x11;
    charPtr2 = *(CodePointer **)(param1View->states + 0x44);
    *(CodePointer **)(param1 + 0x14) = charPtr2;
    (*charPtr2)(param1,param2);
  }
  return;

}
