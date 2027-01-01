/*
 * Project I.G.I. (2000) - decompiled function 0048B780
 *
 * Name      : AICombat_TryCell
 * Module    : ai
 * Signature : char AICombat_TryCell(HumanAI * humanAI, NodeGrid * grid, GraphNode * node, int intValue, int intValue3)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph-weak)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

char AICombat_TryCell(HumanAI * humanAI, NodeGrid * grid, GraphNode * node, int intValue, int intValue3)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestNodeGrid *self = (GuestNodeGrid *)igi_ptr((uintptr_t)(grid));
  uint32_t * param3 = (uint32_t *)igi_ptr((uintptr_t)(node));
  int32_t param4 = (int32_t)(intValue);
  int32_t param5 = (int32_t)(intValue3);
  double * doublePtr1;
  int32_t intValue2;
  float floatValue3;
  float floatValue4;
  float floatValue5;
  uint32_t uintValue6;
  int32_t intValue7;
  double * doublePtr8;
  double * doublePtr9;
  double localVar_60;
  double localVar_58;
  double localVar_50;
  double localVar_48;
  double localVar_40;
  double localVar_38;
  float localVar_30;
  float localVar_2c;
  float localVar_24;
  float localVar_20;
  float localVar_18;
  float localVar_14;

  if (0x18 < *(int32_t *)((int32_t)igi_guest_addr(self) + 0x20 + (param5 + param4 * 0x14) * 4)) {
    return (char)(0);
  }
  intValue2 = self->w;
  intValue7 = self->h;
  Graph_GetNodeMatrix(&localVar_30,param3,1);
  Graph_GetNodePos((Vec3d *)(uintptr_t)(&localVar_48), (GraphNode *)(uintptr_t)(param3));
  doublePtr1 = (double *)&ai->pad3EAC[4];
  *(uint32_t *)((int32_t)igi_guest_addr(ai) + 0x3ec0) = 0;
  *(uint32_t *)((int32_t)igi_guest_addr(ai) + 0x3ec4) = 0;
  floatValue3 = (float)(param4 - intValue2 / 2) * 8192.0;
  *doublePtr1 = (double)floatValue3;
  floatValue5 = (float)(param5 - intValue7 / 2) * 8192.0;
  ai->coverY = (double)floatValue5;
  floatValue4 = (float)param3[9] * -4096.0;
  if ((floatValue3 < floatValue4) || (floatValue4 = (float)param3[9] * 4096.0, floatValue4 < floatValue3)) {
    *doublePtr1 = (double)floatValue4;
  }
  if ((float)param3[9] * -4096.0 <= floatValue5) {
    if ((float)param3[9] * 4096.0 < floatValue5) {
      ai->coverY = (double)((float)param3[9] * 4096.0);
    }
  }
  else {
    ai->coverY = (double)((float)param3[9] * -4096.0);
  }
  intValue2 = ai->grid;
  localVar_60 = (double)(localVar_30 * (float)*doublePtr1 + localVar_2c * (float)ai->coverY);
  localVar_58 = (double)(localVar_24 * (float)*doublePtr1 + localVar_20 * (float)ai->coverY);
  localVar_50 = (double)(localVar_18 * (float)*doublePtr1 + localVar_14 * (float)ai->coverY);
  doublePtr8 = &localVar_60;
  doublePtr9 = doublePtr1;
  for (intValue7 = 6; intValue7 != 0; intValue7 = intValue7 + -1) {
    *(uint32_t *)doublePtr9 = *(uint32_t *)doublePtr8;
    doublePtr8 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr8 + 4));
    doublePtr9 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr9 + 4));
  }
  *doublePtr1 = localVar_48 + *doublePtr1;
  ai->coverY = localVar_40 + ai->coverY;
  ai->coverZ = localVar_38 + ai->coverZ;
  if (intValue2 != 0) {
    NodeGrid_Release((NodeGrid *)(uintptr_t)(intValue2), (int)(ai->gridX), (int)(ai->gridY));
    ai->grid = 0;
  }
  uintValue6 = NodeGrid_Acquire((Graph *)(uintptr_t)(ai->graph), (int)(*param3), (int)(param4), (int)(param5));
  ai->grid = uintValue6;
  ai->gridX = param4;
  ai->gridY = param5;
  return (char)(1);

}
