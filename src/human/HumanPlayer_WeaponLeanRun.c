/*
 * Project I.G.I. (2000) - decompiled function 0040F3F0
 *
 * Name      : HumanPlayer_WeaponLeanRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponLeanRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_WeaponLeanRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;
  CodePointer * charPtr2;

  intValue1 = humanView->human.view;
  if ((humanView->human.input[12] == 0.0) || ((stateMachineView->input & 0x20000) != 0)) {
    Human_EndUse((Human *)(uintptr_t)(human));
    *(uint32_t *)(intValue1 + 0x19c) = 0;
    *(uint32_t *)(intValue1 + 0x1a0) = 0;
    *(uint32_t *)(intValue1 + 0x1a4) = 0;
    *(uint32_t *)(human + 0x2f8) = *(uint32_t *)(human + 0x2fc);
    *(uint32_t *)(human + 0x2fc) = 0;
    charPtr2 = (CodePointer *)**(uint32_t **)(human + 0x2f0);
    *(CodePointer **)(human + 0x300) = charPtr2;
    (*charPtr2)(human + 0x2ec,human);
    HumanView_SetWeaponTarget((HumanView *)(uintptr_t)(humanView->human.view), (float)(0), (float)(0), (float)(0x3d6e4bae), (float)(0x3d082b3f));
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 1;
    charPtr2 = *(CodePointer **)(stateMachineView->states + 4);
    *(CodePointer **)(stateMachine + 0x14) = charPtr2;
    (*charPtr2)(stateMachine,human);
  }
  return;

}
