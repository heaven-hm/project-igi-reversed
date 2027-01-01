/*
 * Project I.G.I. (2000) - decompiled function 004087B0
 *
 * Name      : HumanState_Update00
 * Module    : human
 * Signature : void HumanState_Update00(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanState_Update00(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t param = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *paramView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(param));
  uint32_t uintValue1;
  uint32_t uintValue2;
  CodePointer * charPtr3;
  float floatValue4;

  if (0.0 <= paramView->earFade) {
    if ((paramView->earFade <= 0.0) ||
       (floatValue4 = paramView->earFade - 0.0033333334, paramView->earFade = floatValue4,
       0.0 <= floatValue4)) goto label_0040881e;
  }
  else {
    floatValue4 = paramView->earFade + 0.0033333334;
    paramView->earFade = floatValue4;
    if (floatValue4 <= 0.0) goto label_0040881e;
  }
  paramView->earFade = 0;
label_0040881e:
  uintValue1 = stateMachineView->input;
  if ((uintValue1 & 4) == 0) {
    uintValue2 = stateMachineView->state;
    stateMachineView->state = 0x1d;
    stateMachineView->prev = uintValue2;
    charPtr3 = *(CodePointer **)(stateMachineView->states + 0x74);
    *(CodePointer **)(stateMachine + 0x14) = charPtr3;
    (*charPtr3)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue2 = stateMachineView->state;
    stateMachineView->state = 0x2e;
    stateMachineView->prev = uintValue2;
    charPtr3 = *(CodePointer **)(stateMachineView->states + 0xb8);
    *(CodePointer **)(stateMachine + 0x14) = charPtr3;
    (*charPtr3)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x20000) != 0) {
    uintValue2 = stateMachineView->state;
    stateMachineView->state = 0x2f;
    stateMachineView->prev = uintValue2;
    charPtr3 = *(CodePointer **)(stateMachineView->states + 0xbc);
    *(CodePointer **)(stateMachine + 0x14) = charPtr3;
    (*charPtr3)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x40000) == 0) {
    if ((uintValue1 & 0x80) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 1;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 4);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x100) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 4;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x10);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x40) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 7;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x1c);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x20) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 8;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x20);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
  }
  else {
    if ((uintValue1 & 0x80) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 9;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x24);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x100) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 0xc;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x30);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x40) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 0xf;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x3c);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
    if ((uintValue1 & 0x20) != 0) {
      uintValue2 = stateMachineView->state;
      stateMachineView->state = 0x10;
      stateMachineView->prev = uintValue2;
      charPtr3 = *(CodePointer **)(stateMachineView->states + 0x40);
      *(CodePointer **)(stateMachine + 0x14) = charPtr3;
      (*charPtr3)(stateMachine,param);
      return;
    }
  }
  if ((paramView->human.input[11] != 0.0) && (paramView->human.prevInput[11] == 0.0)) {
    uintValue2 = stateMachineView->state;
    stateMachineView->state = 0x1c;
    stateMachineView->prev = uintValue2;
    charPtr3 = *(CodePointer **)(stateMachineView->states + 0x70);
    *(CodePointer **)(stateMachine + 0x14) = charPtr3;
    (*charPtr3)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x2000) != 0) {
    uintValue2 = stateMachineView->state;
    stateMachineView->state = 0x13;
    stateMachineView->prev = uintValue2;
    charPtr3 = *(CodePointer **)(stateMachineView->states + 0x4c);
    *(CodePointer **)(stateMachine + 0x14) = charPtr3;
    (*charPtr3)(stateMachine,param);
  }
  return;

}
