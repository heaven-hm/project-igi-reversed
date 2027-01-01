/*
 * Project I.G.I. (2000) - decompiled function 0045CCF0
 *
 * Name      : Soldier_UpdateInput
 * Module    : human
 * Signature : void Soldier_UpdateInput(HumanSM * humanStateMachine, Human * human2)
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

void Soldier_UpdateInput(HumanSM * humanStateMachine, Human * human2)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(human2));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  uint32_t uintValue1;
  int32_t state;
  uint32_t uintValue3;
  uint32_t uintValue4;
  uint32_t stackUint_8;

  uintValue4 = stateMachineView->input & 0xf003e01c;
  uintValue1 = *(uint32_t *)(humanView->motion + 4);
  if ((uintValue1 & 0x100) != 0) {
    uintValue4 = uintValue4 | 1;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue4 = uintValue4 | 2;
  }
  if (*(char *)(human + 0xd00) != '\0') {
    uintValue4 = uintValue4 | 0x40000;
  }
  if (humanView->input[2] != 0.0) {
    uintValue4 = uintValue4 | 0x20;
  }
  if (humanView->input[3] != 0.0) {
    uintValue4 = uintValue4 | 0x40;
  }
  if (humanView->input[4] != 0.0) {
    uintValue4 = uintValue4 | 0x80;
  }
  if (humanView->input[5] != 0.0) {
    uintValue4 = uintValue4 | 0x100;
  }
  if (humanView->input[6] != 0.0) {
    uintValue4 = uintValue4 | 0x200;
  }
  if (humanView->input[7] != 0.0) {
    uintValue4 = uintValue4 | 0x400;
  }
  if (humanView->input[8] != 0.0) {
    uintValue4 = uintValue4 | 0x800;
  }
  if (humanView->input[9] != 0.0) {
    uintValue4 = uintValue4 | 0x1000;
  }
  if (humanView->input[21] != 0.0) {
    uintValue4 = uintValue4 | 0x80000;
  }
  if (humanView->input[22] != 0.0) {
    uintValue4 = uintValue4 | 0x100000;
  }
  if (humanView->input[23] != 0.0) {
    stackUint_8 = (uint32_t)(int64_t)ROUND(humanView->input[23]);
    uintValue4 = uintValue4 | 0x200000;
    *(uint32_t *)(human + 0xd0c) = stackUint_8;
  }
  if (humanView->input[24] != 0.0) {
    uintValue4 = uintValue4 | 0x400000;
    state = Human_GetState((Human *)(uintptr_t)(human));
    if (state != 0x24) {
      stackUint_8 = (uint32_t)(int64_t)ROUND(humanView->input[24]);
      *(uint32_t *)(human + 0xd10) = stackUint_8;
      SoldierPistol_UseTarget((Soldier *)(uintptr_t)(human));
      humanView->input[24] = 0;
    }
  }
  if (humanView->input[25] != 0.0) {
    uintValue4 = uintValue4 | 0x800000;
  }
  if (humanView->input[26] != 0.0) {
    uintValue4 = uintValue4 | 0x1000000;
  }
  if (humanView->input[27] != 0.0) {
    uintValue4 = uintValue4 | 0x2000000;
  }
  if (humanView->input[28] != 0.0) {
    stackUint_8 = (uint32_t)(int64_t)ROUND(humanView->input[28]);
    state = Task_FindWeapon((void *)(uintptr_t)(human), (int)(stackUint_8));
    if (state == 0) {
      uintValue3 = Task_GetId((Task *)(uintptr_t)((Task *)(human)));
      Warning_Show((const char *)(uintptr_t)(string_d_is_trying_to_change_to_inval_0053e660), uintValue3);
    }
    else {
      WeaponSlots_Set((Task **)(uintptr_t)(human + 0x4c4), (int)(0), (Task *)(uintptr_t)(state));
    }
  }
  if (humanView->input[29] != 0.0) {
    uintValue4 = uintValue4 | 0x4000000;
  }
  if (humanView->input[30] != 0.0) {
    uintValue4 = uintValue4 | 0x8000000;
  }
  stateMachineView->input = uintValue4;
  return;

}
