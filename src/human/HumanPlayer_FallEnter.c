/*
 * Project I.G.I. (2000) - decompiled function 0040BDB0
 *
 * Name      : HumanPlayer_FallEnter
 * Module    : human
 * Signature : void HumanPlayer_FallEnter(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_FallEnter(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  humanView->human.crouch = 0;
  Human_PlayAnimSlot((Human *)(uintptr_t)(human), (int)(stateMachineView->state), (float)(0));
  humanView->human.vel[0] = humanView->human.delta[0] + humanView->human.movePos[0];
  humanView->human.vel[1] = humanView->human.delta[1] + humanView->human.movePos[1];
  *(uint32_t *)(human + 0x66c) = *(uint32_t *)(human + 0x730);
  *(CodePointer **)(stateMachine + 0x14) = HumanPlayer_FallUpdate;
  return;

}
