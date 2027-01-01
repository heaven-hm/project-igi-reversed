/*
 * Project I.G.I. (2000) - decompiled function 004643A0
 *
 * Name      : HumanView_CreateHandler
 * Module    : human
 * Signature : void HumanView_CreateHandler(HumanView * humanView)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanView_CreateHandler(HumanView * humanView)
{
  int32_t vector = (int32_t)igi_guest_addr((const void *)(humanView));
  GuestHumanView *vectorView = (GuestHumanView *)igi_ptr((uintptr_t)(vector));
  long double floatValue1;

  vectorView->unkD8 = 0;
  vectorView->inWorld = 0;
  HumanView_ClearAngles((HumanView *)(uintptr_t)(vector));
  vectorView->targetWords[0] = 0;
  vectorView->targetWords[2] = 0;
  vectorView->targetWords[4] = 0;
  vectorView->unk138 = 0;
  vectorView->unk139 = 1;
  vectorView->camOverride = 0;
  vectorView->targetWords[1] = 0;
  vectorView->targetWords[3] = 0;
  vectorView->targetWords[5] = 0;
  vectorView->hasTarget = 0;
  vectorView->lean[0] = 0;
  vectorView->lean[1] = 0;
  vectorView->lean[2] = 0;
  vectorView->leanSpeed[0] = 0;
  vectorView->leanSpeed[1] = 0;
  vectorView->leanSpeed[2] = 0;
  vectorView->shake = 0;
  vectorView->dip = 0;
  HumanView_ClearWeaponAngles((HumanView *)(uintptr_t)(vector));
  floatValue1 = (long double)fptan((long double)0.7853981852531433);
  vectorView->zoomed = 0;
  *(uint32_t *)(vector + 0x20c) = 0xffffffff;
  vectorView->duck = 0;
  vectorView->duckNow = 0;
  vectorView->fovX = (float)floatValue1;
  floatValue1 = (long double)fptan((long double)0.5235987901687622);
  vectorView->fovY = (float)floatValue1;
  return;

}
