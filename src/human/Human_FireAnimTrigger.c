/*
 * Project I.G.I. (2000) - decompiled function 004613D0
 *
 * Name      : Human_FireAnimTrigger
 * Module    : human
 * Signature : void Human_FireAnimTrigger(Human * human2)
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

void Human_FireAnimTrigger(Human * human2)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(human2));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  double localVar_18;
  double localVar_10;
  double localVar_8;

  humanView->animEvent.sound = 0xffffffff;
  BoneObj_GetEvents(human + 0x534,human + 0x68);
  if (humanView->animEvent.sound != -1) {
    localVar_18 = (double)(humanView->matrix.m[0] * humanView->animEvent.offset[0] +
                        humanView->matrix.m[1] * humanView->animEvent.offset[1] +
                        humanView->matrix.m[2] * humanView->animEvent.offset[2] +
                       (float)humanView->pos.x);
    localVar_10 = (double)(humanView->matrix.m[3] * humanView->animEvent.offset[0] +
                        humanView->matrix.m[4] * humanView->animEvent.offset[1] +
                        humanView->matrix.m[5] * humanView->animEvent.offset[2] +
                       (float)humanView->pos.y);
    localVar_8 = (double)(humanView->matrix.m[6] * humanView->animEvent.offset[0] +
                       humanView->matrix.m[7] * humanView->animEvent.offset[1] +
                       humanView->matrix.m[8] * humanView->animEvent.offset[2] +
                      (float)humanView->pos.z);
    AnimTrigger_Fire((int)(humanView->animEvent.sound), (void *)(uintptr_t)(human), (void *)(uintptr_t)(&localVar_18));
  }
  return;

}
