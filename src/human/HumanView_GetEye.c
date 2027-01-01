/*
 * Project I.G.I. (2000) - decompiled function 00465800
 *
 * Name      : HumanView_GetEye
 * Module    : human
 * Signature : void HumanView_GetEye(double * doublePtr, HumanView * humanView)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanView_GetEye(double * doublePtr, HumanView * humanView)
{
  rt_native_method_enter(0x00465800u, "HumanView_GetEye", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(doublePtr)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanView)));
  uint32_t * out = (uint32_t *)igi_ptr((uintptr_t)(doublePtr));
  uint32_t view = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanView)))));
  GuestHumanView *viewView = (GuestHumanView *)igi_ptr((uintptr_t)(view));

  out[0] = viewView->eyeBits[0];
  out[1] = viewView->eyeBits[1];
  out[2] = viewView->eyeBits[2];
  out[3] = viewView->eyeBits[3];
  out[4] = viewView->eyeBits[4];
  out[5] = viewView->eyeBits[5];
  return;

}
