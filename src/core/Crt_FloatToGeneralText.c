/*
 * Project I.G.I. (2000) - decompiled function 004A74B0
 *
 * Name      : Crt_FloatToGeneralText
 * Module    : core
 * Signature : uint32_t Crt_FloatToGeneralText(uint64_t * number_bits, int32_t buffer, int32_t precision, uint32_t caps)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-crt-instruction (disassembly)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

uint32_t Crt_FloatToGeneralText(uint64_t * number_bits, int32_t buffer, int32_t precision, uint32_t caps)
{
  char * text_cursor;
  char * charPtr2;

  globalData_009361c0 = (int32_t *)Unresolved_004ACBE9(*number_bits);
  globalData_009361c8 = ((uint32_t *)igi_ptr((uintptr_t)globalData_009361c0))[1] + -1;
  text_cursor = (char *)((uint32_t)((*(uint32_t *)igi_ptr((uintptr_t)globalData_009361c0)) == 0x2d) + buffer);
  Unresolved_004ACB72(text_cursor,precision,globalData_009361c0);
  globalData_009361cc = globalData_009361c8 < ((uint32_t *)igi_ptr((uintptr_t)globalData_009361c0))[1] + -1;
  globalData_009361c8 = ((uint32_t *)igi_ptr((uintptr_t)globalData_009361c0))[1] + -1;
  if ((globalData_009361c8 < -4) || (precision <= globalData_009361c8)) {
    Crt_FloatToExpTextGeneral(number_bits,buffer,precision,caps);
  }
  else {
    if ((bool)globalData_009361cc) {
      do {
        charPtr2 = text_cursor;
        text_cursor = charPtr2 + 1;
      } while (*charPtr2 != '\0');
      charPtr2[-1] = '\0';
    }
    Crt_FloatToFixedTextGeneral(number_bits,buffer,precision);
  }
  return 0;
}
