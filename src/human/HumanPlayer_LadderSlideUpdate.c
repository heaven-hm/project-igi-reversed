/*
 * Project I.G.I. (2000) - decompiled function 0040DBF0
 *
 * Name      : HumanPlayer_LadderSlideUpdate
 * Module    : human
 * Signature : void HumanPlayer_LadderSlideUpdate(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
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

void HumanPlayer_LadderSlideUpdate(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t stateMachine = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  CodePointer * charPtr1;

  humanView->human.vel[0] = humanView->human.vel[0] * 0.99;
  humanView->human.vel[1] = humanView->human.vel[1] * 0.99;
  humanView->human.vel[2] = (humanView->human.vel[2] - 44.600887) * 0.99;
  if ((*(uint8_t *)(stateMachine + 8) & 4) != 0) {
    humanView->ladderLeave = 1;
    humanView->human.vel[0] = 0;
    humanView->human.vel[1] = 0;
    humanView->human.vel[2] = 0;
    humanView->human.push[0] = 0;
    humanView->human.push[1] = 0;
    humanView->human.push[2] = 0;
    if (humanView->ziplineSound != 0) {
      Sound_Stop(humanView->ziplineSound);
      humanView->ziplineSound = 0;
    }
    stateMachineView->prev = stateMachineView->state;
    stateMachineView->state = 0;
    charPtr1 = (CodePointer *)**(uint32_t **)(stateMachine + 4);
    *(CodePointer **)(stateMachine + 0x14) = charPtr1;
    (*charPtr1)(stateMachine,human);
  }
  return;

}
