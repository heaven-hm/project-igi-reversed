/*
 * Project I.G.I. (2000) - decompiled function 00499CF0
 *
 * Name      : Rain_Update_00499CF0
 * Module    : fx
 * Signature : uint32_t Rain_Update_00499CF0(double result)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution+disambiguated (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

uint32_t Rain_Update_00499CF0(double result)
{
  int32_t intValue1;
  int32_t intValue2;
  float floatValue3;
  int32_t intValue4;
  float * floatPtr5;
  long double floatValue6;
  long double floatValue7;

  GuestRain *self = (GuestRain *)igi_ptr((uintptr_t)(int64_t)result);
  intValue1 = (int32_t)result;
  result = 2048.0;
  floatPtr5 = (float *)self->drops;
  if (self->isSnow != 0) {
    result = 204.8;
  }
  self->tickCounter = self->tickCounter + 3;
  if (self->isFalling == '\0') {
    floatValue3 = self->timer - 0.016666668;
    if (floatValue3 <= 0.0) {
      floatValue3 = 0.0;
    }
  }
  else {
    floatValue3 = self->timer + 0.016666668;
    if (1.0 <= floatValue3) {
      floatValue3 = 1.0;
    }
  }
  self->timer = floatValue3;
  if (self->timer != 0.0) {
    intValue4 = 0;
    if (0 < self->dropCount) {
      do {
        floatValue3 = floatPtr5[2] - result;
        floatPtr5[2] = floatValue3;
        if (floatValue3 < 0.0) {
          floatPtr5[2] = floatValue3 + 24576.0;
        }
        if (self->isSnow != 0) {
          floatValue3 = floatPtr5[3];
          floatPtr5[3] = (float)((int32_t)floatValue3 + -1);
          if ((int32_t)floatValue3 < 0) {
            intValue2 = Random_Int(&globalData_00c311d0,0x1e);
            floatPtr5[3] = (float)((int32_t)floatPtr5[3] + intValue2 + 0x1e);
            floatValue6 = (long double)Random_Float((Random *)(uintptr_t)(&globalData_00c311d0));
            floatPtr5[4] = (float)((floatValue6 - (long double)0.5) * (long double)136.53334);
            floatValue6 = (long double)Random_Float((Random *)(uintptr_t)(&globalData_00c311d0));
            floatPtr5[5] = (float)((floatValue6 - (long double)0.5) * (long double)136.53334);
          }
          floatValue3 = *floatPtr5;
          *floatPtr5 = floatPtr5[4] + floatValue3;
          floatPtr5[1] = floatPtr5[5] + floatPtr5[1];
          if (0.0 <= floatPtr5[4] + floatValue3) {
            if (10895.36 < *floatPtr5) {
              floatValue3 = *floatPtr5 - 10895.36;
              goto label_00499e71;
            }
          }
          else {
            floatValue3 = *floatPtr5 + 10895.36;
label_00499e71:
            *floatPtr5 = floatValue3;
            floatPtr5[6] = (float)((uint32_t)floatPtr5[6] ^ 1);
          }
          if (0.0 <= floatPtr5[1]) {
            if (floatPtr5[1] <= 10895.36) goto label_00499eae;
            floatValue3 = floatPtr5[1] - 10895.36;
          }
          else {
            floatValue3 = floatPtr5[1] + 10895.36;
          }
          floatPtr5[1] = floatValue3;
          floatPtr5[6] = (float)((uint32_t)floatPtr5[6] ^ 2);
        }
label_00499eae:
        floatPtr5 = floatPtr5 + 7;
        intValue4 = intValue4 + 1;
      } while (intValue4 < self->dropCount);
    }
    floatValue3 = result + self->spawnAccumulator;
    self->spawnAccumulator = floatValue3;
    while ((307.2 < floatValue3 && (self->dropCount != 0x50))) {
      floatPtr5 = (float *)((uint8_t *)self->drops + self->dropCount * 0x1c);
      floatValue6 = (long double)Random_Float((Random *)(uintptr_t)(&globalData_00c311d0));
      floatValue7 = (long double)Random_Float((Random *)(uintptr_t)(&globalData_00c311d0));
      *floatPtr5 = (float)(floatValue6 * (long double)10895.36);
      floatPtr5[3] = 0.0;
      floatPtr5[1] = (float)(floatValue7 * (long double)10895.36);
      floatPtr5[2] = 24576.0 - result;
      floatValue3 = (float)Random_Int(&globalData_00c311d0,4);
      floatPtr5[6] = floatValue3;
      floatValue3 = self->spawnAccumulator - 307.2;
      self->dropCount = self->dropCount + 1;
      self->spawnAccumulator = floatValue3;
    }
  }
  return 0;
}
