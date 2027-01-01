/*
 * Project I.G.I. (2000) - decompiled function 004D12C0
 *
 * Name      : QCube_DrawObjects
 * Module    : object
 * Signature : void QCube_DrawObjects(Terrain * terrain)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "object.h"

void QCube_DrawObjects(Terrain * terrain)
{
  uint32_t weight = (uint32_t)igi_guest_addr((const void *)(terrain));
  int32_t intValue1;
  bool byteValue2;
  uint8_t * bytePtr3;
  int32_t intValue4;
  long double floatValue5;
  float localVar_10;
  float localVar_c;
  uint8_t * localVar_8;
  float localVar_4;

  byteValue2 = true;
  TerrainMesh_SetUnusedTextures((Terrain *)(uintptr_t)(weight));
  Coll_SendEventAll(weight,0x11,0,&globalData_00bcab08,0x20000000);
  if (g_q_cube_enclosing == 0) {
    intValue4 = 0;
    bytePtr3 = g_q_cube_list;
    if (0 < g_q_cube_count) {
      do {
        intValue1 = *(int32_t *)(bytePtr3 + 4);
        (*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)*bytePtr3 * 0x180 + (uint32_t)*(uint16_t *)(intValue1 + 0x1c)])
                  (intValue1,*(uint32_t *)(intValue1 + 0x48));
        bytePtr3 = bytePtr3 + 8;
        intValue4 = intValue4 + 1;
      } while (intValue4 < g_q_cube_count);
    }
  }
  else {
    intValue4 = 0;
    bytePtr3 = g_q_cube_list;
    if (0 < g_q_cube_count) {
      do {
        if ((*(int16_t *)(*(int32_t *)(bytePtr3 + 4) + 0x1c) == g_q_cube_never_set_type) ||
           (floatValue5 = (long double)Vec3d_DistanceSq(&globalData_00b16c80,*(int32_t *)(bytePtr3 + 4) + 0x20),
           (long double)_globalData_00b04264 * (long double)_globalData_00b04264 < floatValue5)) {
          if (g_q_cube_draw_outside != 0) {
            if (byteValue2) {
              Scene_SetBounds((Scene *)(uintptr_t)(&g_scene), (const float *)(uintptr_t)(&globalData_00b12b78), (const float *)(uintptr_t)(&globalData_00b16c60));
            }
            intValue1 = *(int32_t *)(bytePtr3 + 4);
            (*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)*bytePtr3 * 0x180 + (uint32_t)*(uint16_t *)(intValue1 + 0x1c)])
                      (intValue1,*(uint32_t *)(intValue1 + 0x48));
            byteValue2 = false;
          }
        }
        else {
          if (!byteValue2) {
            localVar_10 = _globalData_00bcabc0 + (float)globalData_00bcabb8;
            localVar_8 = globalData_00bcabb8;
            localVar_c = _globalData_00bcabc4 + globalData_00bcabbc;
            localVar_4 = globalData_00bcabbc;
            Scene_SetBounds((Scene *)(uintptr_t)(&g_scene), (const float *)(uintptr_t)(&localVar_8), (const float *)(uintptr_t)(&localVar_10));
          }
          intValue1 = *(int32_t *)(bytePtr3 + 4);
          (*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)*bytePtr3 * 0x180 + (uint32_t)*(uint16_t *)(intValue1 + 0x1c)])
                    (intValue1,*(uint32_t *)(intValue1 + 0x48));
          byteValue2 = true;
        }
        bytePtr3 = bytePtr3 + 8;
        intValue4 = intValue4 + 1;
      } while (intValue4 < g_q_cube_count);
    }
  }
  Coll_SendEventAll(weight,0x12,0,&globalData_00bcab08,0x20000000);
  localVar_8 = g_q_cube_list;
  localVar_4 = (float)g_q_cube_count;
  QCube_RunCallbacks((QCallback *)(uintptr_t)(g_q_cube_callbacks), (void *)(uintptr_t)(&localVar_8));
  return;

}
