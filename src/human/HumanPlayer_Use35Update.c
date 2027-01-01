/*
 * Project I.G.I. (2000) - decompiled function 0040D580
 *
 * Name      : HumanPlayer_Use35Update
 * Module    : human
 * Signature : void HumanPlayer_Use35Update(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 0.182, confidence 5/6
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

void HumanPlayer_Use35Update(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  int32_t param1 = (int32_t)igi_guest_addr((const void *)(humanPlayerStateMachine));
  GuestHumanPlayerSM *param1View = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(param1));
  int32_t param2 = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *param2View = (GuestHumanPlayer *)igi_ptr((uintptr_t)(param2));
  CodePointer * charPtr1;
  bool byteValue2;
  uint32_t climbObject;
  bool byteValue4;

  climbObject = Human_GetClimbObject((Human *)(uintptr_t)(param2));
  byteValue2 = param2View->human.input[9] != 0.0;
  byteValue4 = (param1View->input & 0x20000) == 0;
  if (param2View->actionFrame < param2View->actionFrames) {
    param2View->actionFrame = param2View->actionFrame + 1;
  }
  if (param2View->actionFrame == param2View->actionFrames) {
    if (byteValue4 && byteValue2) {
      Terminal_SetHacked((Terminal *)(uintptr_t)(climbObject));
    }
  }
  else if (byteValue4 && byteValue2) {
    return;
  }
  HumanPlayer_ClearFlagD44((HumanPlayer *)(uintptr_t)(param2));
  HumanView_UnlockPitch((HumanView *)(uintptr_t)(param2View->human.view));
  Human_UnfreezeView((Human *)(uintptr_t)(param2));
  Human_EndUse((Human *)(uintptr_t)(param2));
  Human_SetClimbObject(param2,0);
  HumanViewCam((Human *)(uintptr_t)(param2), (int)(1));
  HumanPlayer_ClearFlagD68((HumanPlayer *)(uintptr_t)(param2));
  Human_ClearExactMotion((Human *)(uintptr_t)(param2));
  if (param2View->actionSound != 0) {
    Sound_Stop(param2View->actionSound);
  }
  param1View->prev = param1View->state;
  param1View->state = 0;
  charPtr1 = (CodePointer *)**(uint32_t **)(param1 + 4);
  *(CodePointer **)(param1 + 0x14) = charPtr1;
  (*charPtr1)(param1,param2);
  return;

}
