/*
 * Project I.G.I. (2000) - decompiled function 004113E0
 *
 * Name      : HumanPlayer_UpdateLadder
 * Module    : human
 * Signature : void HumanPlayer_UpdateLadder(HumanPlayer * humanPlayer)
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

void HumanPlayer_UpdateLadder(HumanPlayer * humanPlayer)
{
  double human = (double)igi_guest_addr((const void *)(humanPlayer));
  float floatValue1;
  GuestHumanPlayer *floatValue1View = (GuestHumanPlayer *)igi_ptr((uintptr_t)(floatValue1));
  int32_t climbObject;
  GuestHumanAI *climbObjectView = (GuestHumanAI *)igi_ptr((uintptr_t)(climbObject));
  CodePointer * charPtr3;
  uint8_t localVar_38 [4];
  uint8_t localVar_34 [4];
  double localVar_30;
  double localVar_28;
  double localVar_20;
  double localVar_10;
  double localVar_8;

  floatValue1 = human;
  climbObject = Human_GetClimbObject((Human *)(uintptr_t)(human));
  if (floatValue1View->ladderEnter == '\0') {
    if (floatValue1View->ladderLeave == '\0') {
      return;
    }
    floatValue1View->ladderLeave = 0;
    floatValue1View->onLadder = 0;
    Human_EndUse((Human *)(uintptr_t)(floatValue1));
    Human_UnfreezeView((Human *)(uintptr_t)(floatValue1));
    HumanView_UnlockPitch((HumanView *)(uintptr_t)(floatValue1View->human.view));
    Human_ShowShadow((Human *)(uintptr_t)(floatValue1));
    Human_EnableCollision((Human *)(uintptr_t)(floatValue1));
    Human_ClearExactMotion((Human *)(uintptr_t)(floatValue1));
    HumanViewCam((Human *)(uintptr_t)(floatValue1), (int)(1));
    HumanPlayer_ClearFlagD44((HumanPlayer *)(uintptr_t)(floatValue1));
    Human_PlayAnimSlot((Human *)(uintptr_t)(floatValue1), (int)(0), (float)(0));
    if ((floatValue1View->human.sm.input & 0x20000) == 0) {
      return;
    }
    floatValue1View->human.sm.prev = floatValue1View->human.sm.state;
    floatValue1View->human.sm.state = 0x2f;
    charPtr3 = *(CodePointer **)(uintptr_t)(int64_t)((floatValue1View->human.sm.states + 0xbc));
  }
  else {
    if (floatValue1View->ladderFromTop == '\0') {
      Model_GetPoint((int *)(uintptr_t)(&localVar_30), (ModelTask *)(uintptr_t)(climbObject), (int)(2));
      localVar_10 = (double)(climbObjectView->view.view[3] * 3915.776 + climbObjectView->view.view[2] * 1515.52);
      localVar_8 = (double)(climbObjectView->view.view[6] * 3915.776 + climbObjectView->view.view[5] * 1515.52);
      localVar_30 = (double)climbObjectView->view.view[0] * 3915.776 +
                 (double)climbObjectView->view.body[9] * 1515.52 + localVar_30 + climbObjectView->view.pos.x;
      localVar_28 = localVar_10 + localVar_28 + climbObjectView->view.pos.y;
      localVar_20 = localVar_8 + localVar_20 + climbObjectView->view.pos.z;
      Human_SetPosition((Human *)(uintptr_t)(floatValue1), (double *)(uintptr_t)(&localVar_30));
      Matrix_GetEuler((const Matrix *)(uintptr_t)(climbObject + 0x70), (float *)(uintptr_t)(localVar_34), (float *)(uintptr_t)(localVar_38), (float *)(uintptr_t)(&human));
      human = human + 3.1415927;
      Human_SetYaw((Human *)(uintptr_t)(floatValue1), (float)(human));
      floatValue1View->ladderPos = 0;
    }
    else {
      Model_GetPoint((int *)(uintptr_t)(&localVar_30), (ModelTask *)(uintptr_t)(climbObject), (int)(3));
      localVar_10 = (double)(climbObjectView->view.view[3] * 3481.6 - climbObjectView->view.view[2] * 1638.4);
      localVar_8 = (double)(climbObjectView->view.view[6] * 3481.6 - climbObjectView->view.view[5] * 1638.4);
      localVar_30 = ((double)climbObjectView->view.view[0] * 3481.6 -
                 (double)climbObjectView->view.body[9] * 1638.4) + localVar_30 + climbObjectView->view.pos.x;
      localVar_28 = localVar_10 + localVar_28 + climbObjectView->view.pos.y;
      localVar_20 = localVar_8 + localVar_20 + climbObjectView->view.pos.z;
      Human_SetPosition((Human *)(uintptr_t)(floatValue1), (double *)(uintptr_t)(&localVar_30));
      Matrix_GetEuler((const Matrix *)(uintptr_t)(climbObject + 0x70), (float *)(uintptr_t)(localVar_34), (float *)(uintptr_t)(localVar_38), (float *)(uintptr_t)(&human));
      human = human + 3.1415927;
      Human_SetYaw((Human *)(uintptr_t)(floatValue1), (float)(human));
      floatValue1View->ladderPos = climbObjectView->eventPool[1].pos.yBits[0] + -6;
    }
    floatValue1View->human.velBits[0] = 0;
    floatValue1View->human.velBits[1] = 0;
    floatValue1View->human.velBits[2] = 0;
    floatValue1View->human.pushBits[0] = 0;
    floatValue1View->human.pushBits[1] = 0;
    floatValue1View->human.pushBits[2] = 0;
    floatValue1View->ladderEnter = 0;
    floatValue1View->onLadder = 1;
    Human_BeginUse((Human *)(uintptr_t)(floatValue1));
    Human_FreezeView((Human *)(uintptr_t)(floatValue1));
    HumanView_LockPitch((HumanView *)(uintptr_t)(floatValue1View->human.view));
    HumanView_ClearAngles((HumanView *)(uintptr_t)(floatValue1View->human.view));
    Human_DisableCollision((Human *)(uintptr_t)(floatValue1));
    Human_HideShadow((Human *)(uintptr_t)(floatValue1));
    Human_LeaveGround((Human *)(uintptr_t)(floatValue1));
    Human_SetExactMotion((Human *)(uintptr_t)(floatValue1));
    HumanViewCam((Human *)(uintptr_t)(floatValue1), (int)(3));
    HumanPlayer_SetFlagD44((HumanPlayer *)(uintptr_t)(floatValue1));
    floatValue1View->ladderTop = climbObjectView->eventPool[1].pos.yBits[0];
    if (floatValue1View->ladderFromTop == '\0') {
      floatValue1View->human.sm.prev = floatValue1View->human.sm.state;
      floatValue1View->human.sm.state = 0x25;
      charPtr3 = *(CodePointer **)(uintptr_t)(int64_t)((floatValue1View->human.sm.states + 0x94));
    }
    else {
      floatValue1View->human.sm.prev = floatValue1View->human.sm.state;
      floatValue1View->human.sm.state = 0x26;
      charPtr3 = *(CodePointer **)(uintptr_t)(int64_t)((floatValue1View->human.sm.states + 0x98));
    }
  }
  *(CodePointer **)(uintptr_t)(int64_t)(((int32_t)floatValue1 + 0x300)) = charPtr3;
  (*charPtr3)((int32_t)floatValue1 + 0x2ec,floatValue1);
  return;

}
