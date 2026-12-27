/*
 * Project I.G.I. (2000) - decompiled function 004A7595
 *
 * Name      : Crt_CvtFloatToText
 * Module    : core
 * Signature : errno_t Crt_CvtFloatToText(double * arg, char * buffer, size_t sizeInBytes, int32_t format, int32_t precision, int32_t caps)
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

errno_t Crt_CvtFloatToText(double * arg, char * buffer, size_t sizeInBytes, int32_t format, int32_t precision, int32_t caps)
{
  errno_t eVar1;

  if ((sizeInBytes == 0x65) || (sizeInBytes == 0x45)) {
    eVar1 = Crt_FloatToExpText(arg,buffer,format,precision);
  }
  else {
    if (sizeInBytes == 0x66) {
      eVar1 = Crt_FloatToFixedText(arg,buffer,format);
      return eVar1;
    }
    eVar1 = Crt_FloatToGeneralText(arg,buffer,format,precision);
  }
  return eVar1;
}
