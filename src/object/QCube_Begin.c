/*
 * Project I.G.I. (2000) - decompiled function 004D2540
 *
 * Name      : QCube_Begin
 * Module    : object
 * Signature : void QCube_Begin(Terrain * terrain)
 * Evidence  : CFG gate PASS, structural score 0.5, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "object.h"

void QCube_Begin(Terrain * terrain)
{
  int32_t weight = (int32_t)igi_guest_addr((const void *)(terrain));
  long double floatValue1;
  long double extraOutST1;
  int32_t localVar_8;

  g_q_cube_out = g_q_cube_list;
  _globalData_00b97df0 = 0xffffffff;
  _globalData_00a538dc = 0;
  _globalData_00a538e0 = 0;
  g_q_cube_count = 0;
  _globalData_00b12b40 = 0;
  _globalData_00b16ca0 = weight;
  globalData_00b12bc0 = *(uint32_t *)(weight + 0xde0);
  globalData_00b12bc4 = *(uint32_t *)(weight + 0xde4);
  globalData_00b12bc8 = *(uint32_t *)(weight + 0xde8);
  _globalData_00b16c70 = (float)*(int32_t *)(weight + 0xde0);
  _globalData_00b16c74 = (float)*(int32_t *)(weight + 0xde4);
  _globalData_00b16c78 = (float)*(int32_t *)(weight + 0xde8);
  _globalData_00b12ba0 = (double)*(int32_t *)(weight + 0xde0);
  _globalData_00b12ba8 = (double)*(int32_t *)(weight + 0xde4);
  _globalData_00b12bb0 = (double)*(int32_t *)(weight + 0xde8);
  g_q_cube_unused0 = 0;
  if (globalData_00bcab20 <= 1.0) {
    floatValue1 = (long double)Unresolved_004A5760();
    localVar_8 = (int32_t)(int64_t)ROUND(extraOutST1 / floatValue1);
    g_q_cube_min_size = localVar_8;
  }
  else {
    g_q_cube_min_size = g_q_cube_detail;
  }
  if (g_q_cube_min_size < 0x46) {
    g_q_cube_min_size = 0x46;
  }
  QCube_Walk((Terrain *)(uintptr_t)(weight));
  return;

}
