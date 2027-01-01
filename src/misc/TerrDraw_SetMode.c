/*
 * Project I.G.I. (2000) - decompiled function 00516640
 *
 * Name      : TerrDraw_SetMode
 * Module    : misc
 * Signature : void TerrDraw_SetMode(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "misc.h"

void TerrDraw_SetMode(void)
{
  uint32_t stackUint_10;
  uint32_t stackUint_c;
  uint32_t stackUint_8;
  uint32_t stackUint_4;

  stackUint_10 = 0x10;
  stackUint_c = 0x10000;
  if (g_d3_d_tn_l == 0) {
    stackUint_c = 0x10800;
  }
  stackUint_8 = 0x1c4;
  stackUint_4 = 0x8000;
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d)) + 0x14))(g_d3_d,&stackUint_10,&g_terrain_vb,0);
  Pool_Init(&g_terrain_chunk_pool,0x2ef4,0x80,0);
  return;

}
