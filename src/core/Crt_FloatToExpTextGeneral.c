/*
 * Project I.G.I. (2000) - decompiled function 004A754B
 *
 * Name      : Crt_FloatToExpTextGeneral
 * Module    : core
 * Signature : uint32_t Crt_FloatToExpTextGeneral(uint32_t number_bits, uint32_t buffer, uint32_t precision, uint32_t caps)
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

uint32_t Crt_FloatToExpTextGeneral(uint32_t number_bits, uint32_t buffer, uint32_t precision, uint32_t caps)
{
  globalData_009361c4 = 1;
  Crt_FloatToExpText(number_bits,buffer,precision,caps);
  globalData_009361c4 = 0;
  return 0;
}
