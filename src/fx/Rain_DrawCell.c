/*
 * Project I.G.I. (2000) - decompiled function 00499430
 *
 * Name      : Rain_DrawCell
 * Module    : fx
 * Signature : void Rain_DrawCell(RainDrawItem * rainDrawItem)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"

void Rain_DrawCell(RainDrawItem * rainDrawItem)
{
  int32_t * item = (int32_t *)igi_ptr((uintptr_t)(rainDrawItem));
  double doubleValue1;
  double * doublePtr2;
  int32_t intValue3;
  long double floatValue4;
  float * floatPtr5;
  uint32_t uintValue6;
  uint32_t uintValue7;
  float floatValue8;
  long double floatValue9;
  int32_t intValue10;
  int32_t * inStackfffffeac;
  float * inStackfffffeb0;
  int32_t intValue11;
  int32_t intValue12;
  uint32_t stackUint_8;

  doublePtr2 = (double *)item[1];
  intValue3 = *item;
  floatValue9 = (long double)crt_floor((double)(doublePtr2[1] * 9.178218688807207e-05));
  stackUint_8 = (uint32_t)(int64_t)ROUND(floatValue9);
  uintValue6 = stackUint_8 & 1;
  floatValue9 = (long double)crt_floor((double)(*doublePtr2 * 9.178218688807207e-05));
  stackUint_8 = (uint32_t)(int64_t)ROUND(floatValue9);
  if (g_rain_enabled != 0) {
    *(uint32_t *)(g_d3_d_texture_states + 4) = 0xffffffff;
    *(uint32_t *)(g_d3_d_blend_states + 4) = 0xffffffff;
    *(uint32_t *)(g_d3_d_render_states + 4) = 0xffffffff;
    *(uint32_t *)(g_d3_d_clip_states + 4) = 0xffffffff;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x1b,1);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x13,5);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x14,6);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x1c,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,7,g_d3_dz_enable);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x2f,0);
    uintValue7 = 2;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x17,2);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0xe,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x16,1);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x1d,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x89,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x1a,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0xf,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x88,1);
    if (*(int32_t *)(intValue3 + 0x5650) == 1) {
      if (*(int32_t *)(intValue3 + 0x5654) == 0) {
        (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,3);
        uintValue7 = 3;
        intValue11 = (*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device));
      }
      else {
        (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))
                  (g_d3_d_device,0,*(uint32_t *)(*(int32_t *)(intValue3 + 0x5654) + 0x20));
        (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,4);
        uintValue7 = 4;
        intValue11 = (*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device));
      }
      (**(CodePointer **)(intValue11 + 0x94))(g_d3_d_device,0,4,uintValue7);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,2,2);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,3,0);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,5,2);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,6,0);
      intValue11 = 0;
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,0x10,2);
      inStackfffffeb0 = (float *)0x0;
      inStackfffffeac = g_d3_d_device;
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,0x11,1);
      uintValue7 = 4;
    }
    else {
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))(g_d3_d_device,0,0);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,3);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,4,3);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,2,2);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,3,0);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,5,2);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,6,0);
      intValue11 = 1;
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,1,1,1);
    }
    intValue10 = 1;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,1,1,1);
    intValue12 = 3;
    *(float *)(intValue3 + 0x5688) =
         (float)(((long double)*doublePtr2 - (long double)_globalData_00bcab08) * (long double)g_world_scale);
    *(float *)(intValue3 + 0x568c) =
         (float)(((long double)doublePtr2[1] - (long double)_globalData_00bcab10) * (long double)g_world_scale);
    doubleValue1 = *(double *)(intValue11 + 8);
    floatValue4 = (long double)_globalData_00bcab18;
    floatValue9 = (long double)g_world_scale;
    *(uint32_t *)(intValue3 + 0x5694) = 0x3f800000;
    *(float *)(intValue3 + 0x5690) = (float)((((long double)doubleValue1 - floatValue4) + (long double)73728.0) * floatValue9);
    do {
      *(float *)(intValue3 + 0x5690) = *(float *)(intValue3 + 0x5690) - g_world_scale * 24576.0;
      inStackfffffeac = (int32_t *)(uintptr_t)(int64_t)((igi_pointer_float(inStackfffffeac) + 24576.0));
      if (0.0 <= igi_pointer_float(inStackfffffeac)) {
        if (igi_pointer_float(inStackfffffeac) <= 24576.0) {
          floatValue8 = 0.0;
          floatPtr5 = inStackfffffeb0;
          if (0 < (int32_t)*inStackfffffeb0) {
            do {
              floatPtr5 = floatPtr5 + 1;
              if (*floatPtr5 <= igi_pointer_float(inStackfffffeac)) break;
              floatValue8 = (float)((int32_t)floatValue8 + 1);
            } while ((int32_t)floatValue8 < (int32_t)*inStackfffffeb0);
            goto label_004998ac;
          }
        }
      }
      else {
        floatValue8 = *inStackfffffeb0;
label_004998ac:
        if (floatValue8 != 0.0) {
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x2c))(g_d3_d_device,1,intValue3 + 0x5658);
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x7c))
                    (g_d3_d_device,uintValue7,*(uint32_t *)(intValue3 + 0x56cc),
                     (uintValue6 << 1 | stackUint_8 & 1) * 0x1e0,(int32_t)floatValue8 * intValue10,0);
        }
      }
      intValue12 = intValue12 + -1;
    } while (intValue12 != 0);
  }
  return;

}
