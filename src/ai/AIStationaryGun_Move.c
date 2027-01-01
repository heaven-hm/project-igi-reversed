/*
 * Project I.G.I. (2000) - decompiled function 0046FBA0
 *
 * Name      : AIStationaryGun_Move
 * Module    : ai
 * Signature : void AIStationaryGun_Move(AIStationaryGun * aiStationaryGun, PartMoveArg * partMoveArg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AIStationaryGun_Move(AIStationaryGun * aiStationaryGun, PartMoveArg * partMoveArg)
{
  GuestAIStationaryGun *self = (GuestAIStationaryGun *)igi_ptr((uintptr_t)(aiStationaryGun));
  uint32_t * valueA = (uint32_t *)igi_ptr((uintptr_t)(partMoveArg));
  float floatValue1;
  double * doublePtr2;
  int32_t * ptrVal3;
  float floatValue4;
  float floatValue5;
  float floatValue6;
  float floatValue7;
  float floatValue8;
  uint32_t moveEvent;
  int32_t intValue10;
  uint64_t * uintPtr11;
  float * floatPtr12;
  float * floatPtr13;
  uint32_t * uintPtr14;
  double * doublePtr15;
  float * floatPtr16;
  long double radius;
  uint64_t stackUint_94;
  uint64_t stackUint_8c;
  uint64_t stackUint_84;
  float stackFloat_7c;
  float stackFloat_78;
  float stackFloat_74;
  int32_t stackInt_70;
  float stackFloat_6c;
  float afStack_68 [4];
  float stackFloat_58;
  float stackFloat_54;
  float stackFloat_50;
  float stackFloat_4c;
  float stackFloat_48;
  int32_t stackInt_44;
  double stackDouble_40;
  double stackDouble_38;
  double stackDouble_30;
  float afStack_28 [4];
  float stackFloat_18;
  float stackFloat_14;
  float stackFloat_10;
  float stackFloat_c;
  float stackFloat_8;
  int32_t stackInt_4;

  floatPtr13 = (float *)valueA[1];
  stackUint_94 = (double)(*floatPtr13 * (float)self->baseX +
                      floatPtr13[1] * (float)self->baseY +
                      floatPtr13[2] * (float)self->baseZ);
  stackUint_8c = (double)(floatPtr13[3] * (float)self->baseX +
                      floatPtr13[4] * (float)self->baseY +
                      floatPtr13[5] * (float)self->baseZ);
  doublePtr2 = (double *)*valueA;
  stackUint_84 = (double)(floatPtr13[6] * (float)self->baseX +
                      floatPtr13[7] * (float)self->baseY +
                      floatPtr13[8] * (float)self->baseZ);
  uintPtr11 = &stackUint_94;
  doublePtr15 = &stackDouble_40;
  for (intValue10 = 6; intValue10 != 0; intValue10 = intValue10 + -1) {
    *(uint32_t *)doublePtr15 = *(uint32_t *)uintPtr11;
    uintPtr11 = (uint64_t *)((int32_t)uintPtr11 + 4);
    doublePtr15 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr15 + 4));
  }
  stackDouble_40 = stackUint_94 + *doublePtr2;
  stackDouble_38 = stackDouble_38 + doublePtr2[1];
  stackDouble_30 = stackDouble_30 + doublePtr2[2];
  if (self->unk9C <= self->unkA0) {
    floatValue1 = self->unkA0;
  }
  else {
    floatValue1 = self->unk9C;
  }
  if (self->unk98 <= floatValue1) {
    if (self->unk9C <= self->unkA0) {
      stackFloat_6c = self->unkA0;
    }
    else {
      stackFloat_6c = self->unk9C;
    }
  }
  else {
    stackFloat_6c = self->unk98;
  }
  radius = (long double)VirModel_GetRadius(self->unk6C);
  DynCube_Move
            (self->unk68,(int32_t)igi_guest_addr(self),&stackDouble_40,(float)(radius * (long double)stackFloat_6c)
            );
  Matrix_SetRotZ((Matrix *)(uintptr_t)(afStack_68), (float)(*(uint32_t *)((int32_t)igi_guest_addr(self) + 0x1c0)));
  floatValue1 = afStack_68[3] * self->baseM1 +
          afStack_68[0] * self->baseM0 + stackFloat_50 * self->baseM2;
  floatValue4 = stackFloat_58 * self->baseM1 +
          afStack_68[1] * self->baseM0 + stackFloat_4c * self->baseM2;
  stackUint_94 = (double)((uint64_t)(((uint64_t)(floatValue4) << 32) | ((uint64_t)(floatValue1) & 0xFFFFFFFFULL)));
  floatValue5 = stackFloat_54 * self->baseM1 +
          afStack_68[2] * self->baseM0 + stackFloat_48 * self->baseM2;
  floatValue6 = afStack_68[3] * self->baseM4 +
          afStack_68[0] * self->baseM3 + stackFloat_50 * self->baseM5;
  stackUint_8c = (double)((uint64_t)(((uint64_t)(floatValue6) << 32) | ((uint64_t)(floatValue5) & 0xFFFFFFFFULL)));
  floatValue7 = stackFloat_58 * self->baseM4 +
          afStack_68[1] * self->baseM3 + stackFloat_4c * self->baseM5;
  floatValue8 = stackFloat_54 * self->baseM4 +
          afStack_68[2] * self->baseM3 + stackFloat_48 * self->baseM5;
  stackUint_84 = (double)((uint64_t)(((uint64_t)(floatValue8) << 32) | ((uint64_t)(floatValue7) & 0xFFFFFFFFULL)));
  stackInt_70 = self->unk12C + 1 + stackInt_44;
  floatPtr13 = (float *)valueA[1];
  stackFloat_7c = afStack_68[3] * self->baseM7 +
              afStack_68[0] * self->baseM6 + stackFloat_50 * self->baseM8;
  stackFloat_78 = stackFloat_58 * self->baseM7 +
              afStack_68[1] * self->baseM6 + stackFloat_4c * self->baseM8;
  stackFloat_74 = stackFloat_54 * self->baseM7 +
              afStack_68[2] * self->baseM6 + stackFloat_48 * self->baseM8;
  floatPtr12 = (float *)&stackUint_94;
  floatPtr16 = afStack_68;
  for (intValue10 = 10; intValue10 != 0; intValue10 = intValue10 + -1) {
    *floatPtr16 = *floatPtr12;
    floatPtr12 = floatPtr12 + 1;
    floatPtr16 = floatPtr16 + 1;
  }
  afStack_28[0] = stackFloat_7c * floatPtr13[2] + floatValue1 * *floatPtr13 + floatValue6 * floatPtr13[1];
  afStack_28[1] = stackFloat_78 * floatPtr13[2] + floatValue4 * *floatPtr13 + floatValue7 * floatPtr13[1];
  afStack_28[2] = stackFloat_74 * floatPtr13[2] + floatValue5 * *floatPtr13 + floatValue8 * floatPtr13[1];
  afStack_28[3] = floatValue1 * floatPtr13[3] + stackFloat_7c * floatPtr13[5] + floatValue6 * floatPtr13[4];
  stackInt_4 = (int32_t)floatPtr13[9] + 1 + stackInt_70;
  stackFloat_18 = floatValue4 * floatPtr13[3] + stackFloat_78 * floatPtr13[5] + floatValue7 * floatPtr13[4];
  stackFloat_14 = floatValue5 * floatPtr13[3] + stackFloat_74 * floatPtr13[5] + floatValue8 * floatPtr13[4];
  stackFloat_10 = floatValue1 * floatPtr13[6] + stackFloat_7c * floatPtr13[8] + floatValue6 * floatPtr13[7];
  stackFloat_c = floatValue4 * floatPtr13[6] + stackFloat_78 * floatPtr13[8] + floatValue7 * floatPtr13[7];
  stackFloat_8 = floatValue5 * floatPtr13[6] + stackFloat_74 * floatPtr13[8] + floatValue8 * floatPtr13[7];
  floatPtr13 = afStack_28;
  floatPtr12 = (float *)&self->pad70[0];
  for (intValue10 = 10; intValue10 != 0; intValue10 = intValue10 + -1) {
    *floatPtr12 = *floatPtr13;
    floatPtr13 = floatPtr13 + 1;
    floatPtr12 = floatPtr12 + 1;
  }
  AIStationaryGun_PlaceWeapon((AIStationaryGun *)(uintptr_t)((int32_t)igi_guest_addr(self)));
  uintPtr14 = *(uint32_t **)((int32_t)igi_guest_addr(self) + 8);
  if ((((*uintPtr14 != 0) && (uintPtr14 != (uint32_t *)0x0)) &&
      (stackUint_94 = (double)((uint64_t)(((uint64_t)((float *)&self->pad70[0]) << 32) | ((uint64_t)((int32_t)igi_guest_addr(self) + 0x20) & 0xFFFFFFFFULL))), *uintPtr14 != 0)) &&
     (uintPtr14 != (uint32_t *)0x0)) {
    do {
      ptrVal3 = (int32_t *)*uintPtr14;
      if (ptrVal3 == (int32_t *)0x0) {
        moveEvent = 0;
      }
      else {
        moveEvent = -(uint32_t)(*ptrVal3 != 0) & (uint32_t)ptrVal3;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = moveEvent;
      g_task_stack_top = g_task_stack_top + 1;
      moveEvent = MagicObj_GetMoveEvent();
      if ((CodePointer *)(&globalData_00a96ae0)[(moveEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr14[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(moveEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr14[7]])
                  (uintPtr14,&stackUint_94);
      }
      g_task_stack_top = g_task_stack_top + -1;
      uintPtr14 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
    } while (uintPtr14 != (uint32_t *)0x0);
  }
  return;

}
