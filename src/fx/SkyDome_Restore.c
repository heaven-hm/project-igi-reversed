/*
 * Project I.G.I. (2000) - decompiled function 0052D370
 *
 * Name      : SkyDome_Restore
 * Module    : fx
 * Signature : void SkyDome_Restore(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"

void SkyDome_Restore(void)
{
  uint32_t * uintPtr1;
  int32_t * ptrVal2;
  int32_t intValue3;
  uint8_t stackBytes_e [14];

  intValue3 = g_sky_dome;
  if (g_sky_dome != 0) {
    uintPtr1 = (uint32_t *)(g_sky_dome + 0x50);
    ptrVal2 = (int32_t *)*uintPtr1;
    (**(CodePointer **)(*ptrVal2 + 8))(ptrVal2);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d)) + 0x14))(g_d3_d,stackBytes_e + -6,uintPtr1,0);
    SkyDome_Fill((SkyDome *)(uintptr_t)(intValue3));
  }
  return;

}
