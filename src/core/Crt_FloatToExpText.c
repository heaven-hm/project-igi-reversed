/*
 * Project I.G.I. (2000) - decompiled function 004A72CE
 *
 * Name      : Crt_FloatToExpText
 * Module    : core
 * Signature : uint8_t * Crt_FloatToExpText(uint64_t * number_bits, uint8_t * buffer, int32_t precision, int32_t caps)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

uint8_t * Crt_FloatToExpText(uint64_t * number_bits, uint8_t * buffer, int32_t precision, int32_t caps)
{
  int32_t * digits;
  uint8_t * uintPtr2;
  int32_t intValue3;

  digits = globalData_009361c0;
  if (globalData_009361c4 == '\0') {
    digits = (int32_t *)Unresolved_004ACBE9(*number_bits);
    Unresolved_004ACB72(buffer + (uint32_t)(0 < precision) + (uint32_t)(*digits == 0x2d),precision + 1,digits);
  }
  else {
    Unresolved_004A75E6(buffer + ((*(uint32_t *)igi_ptr((uintptr_t)globalData_009361c0)) == 0x2d));
  }
  uintPtr2 = buffer;
  if (*digits == 0x2d) {
    *buffer = 0x2d;
    uintPtr2 = buffer + 1;
  }
  if (0 < precision) {
    *uintPtr2 = uintPtr2[1];
    uintPtr2[1] = globalData_00544280;
  }
  uintPtr2 = (uint8_t *)Crt_StringCopy();
  if (caps != 0) {
    *uintPtr2 = 0x45;
  }
  if (*(char *)digits[3] != '0') {
    intValue3 = digits[1] + -1;
    if (intValue3 < 0) {
      intValue3 = -intValue3;
      uintPtr2[1] = 0x2d;
    }
    if (99 < intValue3) {
      uintPtr2[2] = uintPtr2[2] + (char)(intValue3 / 100);
      intValue3 = intValue3 % 100;
    }
    if (9 < intValue3) {
      uintPtr2[3] = uintPtr2[3] + (char)(intValue3 / 10);
      intValue3 = intValue3 % 10;
    }
    uintPtr2[4] = uintPtr2[4] + (char)intValue3;
  }
  return buffer;
}
