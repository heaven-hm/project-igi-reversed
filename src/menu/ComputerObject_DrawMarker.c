/*
 * Project I.G.I. (2000) - decompiled function 00467F30
 *
 * Name      : ComputerObject_DrawMarker
 * Module    : menu
 * Signature : void ComputerObject_DrawMarker(MapQuery * mapQuery)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void ComputerObject_DrawMarker(MapQuery * mapQuery)
{
  GuestMapQuery *query = (GuestMapQuery *)igi_ptr((uintptr_t)(mapQuery));
  int32_t entryOffset;
  float floatValue2;
  float floatValue3;
  float floatValue4;
  int32_t markerIndex;
  double * targetPosition;
  double * fromPosition;
  float * orientation;
  uint32_t * limit;
  float localVar_34;
  uint8_t localVar_30 [4];
  uint8_t localVar_2c [4];
  float localVar_28;
  float localVar_24;
  uint32_t localVar_20;
  uint32_t localVar_1c;
  float localVar_18;
  float localVar_14;
  float localVar_10;
  float localVar_c;
  float localVar_8;
  float localVar_4;

  markerIndex = query->markerIndex;
  if (markerIndex != -1) {
    limit = (uint32_t *)(uintptr_t)query->limit;
    if (igi_pointer_float(limit) < 3072.0) {
      limit = (uint32_t *)0x45400000;
    }
    targetPosition = (double *)igi_ptr((uintptr_t)query->to);
    fromPosition = (double *)igi_ptr((uintptr_t)query->from);
    floatValue2 = (float)((long double)*targetPosition - (long double)*fromPosition);
    floatValue3 = (float)((long double)targetPosition[1] - (long double)fromPosition[1]);
    floatValue4 = (float)((long double)targetPosition[2] - (long double)fromPosition[2]);
    orientation = (float *)igi_ptr((uintptr_t)query->orientation);
    localVar_18 = floatValue2 * *orientation + floatValue3 * orientation[3] + floatValue4 * orientation[6];
    localVar_14 = floatValue2 * orientation[1] + floatValue3 * orientation[4] + floatValue4 * orientation[7];
    localVar_10 = floatValue2 * orientation[2] + floatValue3 * orientation[5] + floatValue4 * orientation[8];
    entryOffset = query->colorIndex * 0xc;
    localVar_c = localVar_18;
    localVar_8 = localVar_14;
    localVar_4 = localVar_10;
    ComputerObject_Project((float *)(uintptr_t)(&localVar_18), (float *)(uintptr_t)(&localVar_c), (MapQuery *)(uintptr_t)(query));
    localVar_28 = igi_pointer_float(limit);
    localVar_24 = igi_pointer_float(limit);
    TransContext_ScaleSize((float *)(uintptr_t)(&localVar_20), (const float *)(uintptr_t)(&localVar_28), (float)(localVar_4));
    Matrix_GetEuler((const Matrix *)igi_ptr((uintptr_t)query->rotation), (float *)(uintptr_t)(localVar_2c), (float *)(uintptr_t)(localVar_30), (float *)(uintptr_t)(&localVar_34));
    QVertex_DrawPolyline
              ((const float *)(uintptr_t)((&globalPointer_globalData_0053f5f0)[markerIndex * 2]), (int)(*(uint32_t *)(&globalData_0053f5f4 + markerIndex * 8)), (float)(localVar_18), (float)(localVar_14), (float)(0x44051eb8), (float)(*(uint32_t *)(&globalData_0053f608 + entryOffset)), (float)(*(uint32_t *)(&globalData_0053f60c + entryOffset)), (float)(*(uint32_t *)(&globalData_0053f610 + entryOffset)), (float)(0x3f400000), (float)(-localVar_34), (float)(localVar_20), (float)(localVar_1c), (unsigned int)(0x400c0000), (int)(0xffffffff));
  }
  return;

}
