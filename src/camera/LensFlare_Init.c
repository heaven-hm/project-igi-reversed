/*
 * Project I.G.I. (2000) - decompiled function 00518260
 *
 * Name      : LensFlare_Init
 * Module    : camera
 * Signature : void LensFlare_Init(void)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void LensFlare_Init(void)
{
  Pool_Init(&g_glow_pool,0x1000,10,0);
  Pool_Init(&g_flare_pool,0x24,10,4);
  Glow_Init();
  return;

}
