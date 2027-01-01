/*
 * Project I.G.I. (2000) - decompiled function 0040A090
 *
 * Name      : HumanState_Update12
 * Module    : human
 * Signature : void HumanState_Update12(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanState_Update12(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t param = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *paramView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(param));
  uint32_t uintValue1;
  CodePointer * charPtr2;
  uint32_t uintValue3;

  uintValue1 = stateMachineView->input;
  if ((uintValue1 & 4) == 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0x1d;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x74);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x10000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0x2e;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0xb8);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x20000) != 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0x2f;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0xbc);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x40000) == 0) {
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 4;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x10);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((paramView->human.input[11] != 0.0) && (paramView->human.prevInput[11] == 0.0)) {
    uintValue3 = stateMachineView->state;
    stateMachineView->state = 0x1c;
    stateMachineView->prev = uintValue3;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x70);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x40) != 0) {
    uintValue3 = stateMachineView->state;
    stateMachineView->state = 0xd;
    stateMachineView->prev = uintValue3;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x34);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x20) != 0) {
    uintValue3 = stateMachineView->state;
    stateMachineView->state = 0xe;
    stateMachineView->prev = uintValue3;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x38);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x100) == 0) {
    uintValue3 = stateMachineView->state;
    stateMachineView->state = 0;
    stateMachineView->prev = uintValue3;
    charPtr2 = (CodePointer *)**(uint32_t **)(stateMachine + 4);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
    return;
  }
  if ((uintValue1 & 0x2000) != 0) {
    uintValue3 = stateMachineView->state;
    stateMachineView->state = 0x17;
    stateMachineView->prev = uintValue3;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 0x5c);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,param);
  }
  return;

}
