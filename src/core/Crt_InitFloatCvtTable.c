/*
 * Project I.G.I. (2000) - decompiled function 004A537B
 *
 * Name      : Crt_InitFloatCvtTable
 * Module    : core
 * Signature : uint32_t Crt_InitFloatCvtTable(void)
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

uint32_t Crt_InitFloatCvtTable(void)
{
  globalPointer_Unresolved_004AD0A5_00544054 = MathSys_Invoke25;
  globalPointer_Unresolved_004AD0A5_00544050 = Crt_CvtFloatToText;
  globalPointer_Unresolved_004AD0A5_00544058 = Unresolved_004A7290;
  globalPointer_Unresolved_004AD0A5_0054405c = Unresolved_004A71D0;
  globalPointer_Unresolved_004AD0A5_00544060 = Unresolved_004A7278;
  globalPointer_Unresolved_004AD0A5_00544064 = Crt_CvtFloatToText;
  return 0;
}
