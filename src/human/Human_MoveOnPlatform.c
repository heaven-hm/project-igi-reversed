/*
 * Project I.G.I. (2000) - decompiled function 00462CF0
 *
 * Name      : Human_MoveOnPlatform
 * Module    : human
 * Signature : void Human_MoveOnPlatform(Human * human2)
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

void Human_MoveOnPlatform(Human * human2)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(human2));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  float floatValue1;
  float floatValue2;
  float floatValue3;
  int32_t intValue4;
  GuestHumanAI *intValue4View = (GuestHumanAI *)igi_ptr((uintptr_t)(intValue4));
  float floatValue5;
  float floatValue6;
  uint32_t world;
  int32_t intValue8;
  double * doublePtr9;
  double * doublePtr10;
  double localVar_30;
  double localVar_28;
  double localVar_20;
  double localVar_18;
  double localVar_10;
  double localVar_8;

  intValue4 = humanView->attach;
  floatValue1 = intValue4View->view.view[2];
  floatValue2 = intValue4View->view.body[9];
  floatValue3 = intValue4View->view.view[5];
  floatValue6 = humanView->delta[2] * intValue4View->view.view[6] +
          intValue4View->view.view[0] * humanView->delta[0] +
          humanView->delta[1] * intValue4View->view.view[3];
  localVar_28 = (double)((uint64_t)(((uint64_t)(igi_subpiece32((const void *)&(localVar_28), 4)) << 32) | ((uint64_t)(floatValue6) & 0xFFFFFFFFULL)));
  floatValue5 = humanView->delta[2] * intValue4View->view.view[4] +
          humanView->delta[1] * intValue4View->view.view[1] +
          intValue4View->view.body[8] * humanView->delta[0] +
          (float)humanView->attachPos.x;
  humanView->attachPos.x = (double)floatValue5;
  floatValue1 = floatValue3 * humanView->delta[2] +
          floatValue2 * humanView->delta[0] + humanView->delta[1] * floatValue1 +
          (float)humanView->attachPos.y;
  humanView->attachPos.y = (double)floatValue1;
  floatValue6 = floatValue6 + (float)humanView->attachPos.z;
  humanView->attachPos.z = (double)floatValue6;
  localVar_18 = (double)(intValue4View->view.view[0] * floatValue6 +
                     intValue4View->view.body[8] * floatValue5 + intValue4View->view.body[9] * floatValue1);
  localVar_10 = (double)(intValue4View->view.view[2] * floatValue1 +
                     intValue4View->view.view[1] * floatValue5 + intValue4View->view.view[3] * floatValue6);
  localVar_8 = (double)(intValue4View->view.view[5] * floatValue1 +
                    intValue4View->view.view[4] * floatValue5 + intValue4View->view.view[6] * floatValue6);
  doublePtr9 = &localVar_18;
  doublePtr10 = &localVar_30;
  for (intValue8 = 6; intValue8 != 0; intValue8 = intValue8 + -1) {
    *(uint32_t *)doublePtr10 = *(uint32_t *)doublePtr9;
    doublePtr9 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr9 + 4));
    doublePtr10 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr10 + 4));
  }
  localVar_30 = localVar_18 + intValue4View->view.pos.x;
  localVar_28 = localVar_28 + intValue4View->view.pos.y;
  localVar_20 = localVar_20 + intValue4View->view.pos.z;
  world = Game_GetWorld(human,&localVar_30,humanView->radiusBits);
  DynCube_Move(world);
  return;

}
