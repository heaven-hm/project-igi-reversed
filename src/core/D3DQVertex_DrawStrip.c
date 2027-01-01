/*
 * Project I.G.I. (2000) - decompiled function 0050D7E0
 *
 * Name      : D3DQVertex_DrawStrip
 * Module    : core
 * Signature : void D3DQVertex_DrawStrip(StripNode * stripNode)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

void D3DQVertex_DrawStrip(StripNode * stripNode)
{
  int32_t num = (int32_t)igi_guest_addr((const void *)(stripNode));
  int32_t index;
  int32_t intValue2;
  uint32_t uintValue3;
  uint32_t * uintPtr4;
  uint32_t * uintPtr5;
  uint32_t * uintPtr6;
  uint32_t uintValue7;
  int32_t intValue8;
  uint32_t * stackUintPtr_c;
  uint32_t stackUint_8;
  int32_t stackInt_4;

  intValue2 = num;
  stackUint_8 = *(uint32_t *)(num + 0x14);
  stackInt_4 = *(int32_t *)(num + 0xc);
  uintPtr4 = *(uint32_t **)(num + 0x24);
  if ((((g_qv_last_flags & 0x8000003c) == 0) != ((stackUint_8 & 0x8000003c) == 0)) ||
     (((g_qv_last_flags ^ stackUint_8) & 0x60000) != 0)) {
    *(uint32_t *)(g_d3_d_render_states + 4) = 0xffffffff;
  }
  if (((g_qv_last_flags ^ stackUint_8) & 0x8000003c) != 0) {
    *(uint32_t *)(g_d3_d_blend_states + 4) = 0xffffffff;
  }
  if (((g_qv_last_texture == 0) != (stackInt_4 == 0)) || (((g_qv_last_flags ^ stackUint_8) & 0x1400000) != 0)) {
    *(uint32_t *)(g_d3_d_texture_states + 4) = 0xffffffff;
  }
  g_qv_last_flags = stackUint_8;
  g_qv_last_texture = stackInt_4;
  if (*(int32_t *)(g_d3_d_texture_states + 4) != g_qv_texture_states_index) {
    *(int32_t *)(g_d3_d_texture_states + 4) = g_qv_texture_states_index;
    (**(CodePointer **)(g_d3_d_texture_states + 0x14 + g_qv_texture_states_index * 4))(&stackUint_8);
  }
  if (*(int32_t *)(g_d3_d_blend_states + 4) != g_qv_blend_states_index) {
    *(int32_t *)(g_d3_d_blend_states + 4) = g_qv_blend_states_index;
    (**(CodePointer **)(g_d3_d_blend_states + 0x14 + g_qv_blend_states_index * 4))(&stackUint_8);
  }
  if (*(int32_t *)(g_d3_d_render_states + 4) != g_qv_render_states_index) {
    *(int32_t *)(g_d3_d_render_states + 4) = g_qv_render_states_index;
    (**(CodePointer **)(g_d3_d_render_states + 0x14 + g_qv_render_states_index * 4))(&stackUint_8);
  }
  if (*(int32_t *)(g_d3_d_clip_states + 4) != g_d3_d_clipping_on_index) {
    *(int32_t *)(g_d3_d_clip_states + 4) = g_d3_d_clipping_on_index;
    (**(CodePointer **)(g_d3_d_clip_states + 0x14 + g_d3_d_clipping_on_index * 4))(&stackUint_8);
  }
  if (stackInt_4 != 0) {
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))
              (g_d3_d_device,0,*(uint32_t *)(*(int32_t *)(intValue2 + 0xc) + 0x20));
  }
  index = *(int32_t *)(intValue2 + 0x1c);
  if (*(int32_t *)(intValue2 + 0x20) == 0) {
    if (index < 3) {
      if (globalData_00bcad04 < globalData_00bcad08 + 4) {
        intValue2 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x2020,&num,0);
        globalData_00bcad08 = 4;
        intValue8 = 0;
      }
      else {
        intValue2 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x20);
        stackUintPtr_c = stackUintPtr_c + globalData_00bcad08 * 7;
        intValue8 = globalData_00bcad08;
        globalData_00bcad08 = globalData_00bcad08 + 4;
      }
      if (intValue2 != 0) {
        return;
      }
      if (stackUintPtr_c == (uint32_t *)0x0) {
        return;
      }
      uintPtr5 = uintPtr4;
      uintPtr6 = stackUintPtr_c;
      for (intValue2 = 7; intValue2 != 0; intValue2 = intValue2 + -1) {
        *uintPtr6 = *uintPtr5;
        uintPtr5 = uintPtr5 + 1;
        uintPtr6 = uintPtr6 + 1;
      }
      uintPtr5 = uintPtr4 + 7;
      uintPtr6 = stackUintPtr_c + 0x15;
      for (intValue2 = 7; intValue2 != 0; intValue2 = intValue2 + -1) {
        *uintPtr6 = *uintPtr5;
        uintPtr5 = uintPtr5 + 1;
        uintPtr6 = uintPtr6 + 1;
      }
      uintPtr5 = uintPtr4;
      uintPtr6 = stackUintPtr_c + 7;
      for (intValue2 = 7; intValue2 != 0; intValue2 = intValue2 + -1) {
        *uintPtr6 = *uintPtr5;
        uintPtr5 = uintPtr5 + 1;
        uintPtr6 = uintPtr6 + 1;
      }
      stackUintPtr_c[7] = uintPtr4[7];
      stackUintPtr_c[0xc] = uintPtr4[0xc];
      uintPtr5 = uintPtr4;
      uintPtr6 = stackUintPtr_c + 0xe;
      for (intValue2 = 7; intValue2 != 0; intValue2 = intValue2 + -1) {
        *uintPtr6 = *uintPtr5;
        uintPtr5 = uintPtr5 + 1;
        uintPtr6 = uintPtr6 + 1;
      }
      stackUintPtr_c[0xf] = uintPtr4[8];
      stackUintPtr_c[0x14] = uintPtr4[0xd];
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0x10))(g_vbtl);
      uintValue7 = 4;
      intValue2 = (*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device));
    }
    else {
      intValue8 = 0;
      if (globalData_00bcad04 < index + globalData_00bcad08) {
        index = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x2020,&num,0);
        globalData_00bcad08 = *(int32_t *)(intValue2 + 0x1c);
        if (index != 0) {
          return;
        }
      }
      else {
        index = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x20);
        stackUintPtr_c = stackUintPtr_c + globalData_00bcad08 * 7;
        globalData_00bcad08 = globalData_00bcad08 + *(int32_t *)(intValue2 + 0x1c);
        if (index != 0) {
          return;
        }
      }
      if (stackUintPtr_c == (uint32_t *)0x0) {
        return;
      }
      for (uintValue3 = (uint32_t)(*(int32_t *)(intValue2 + 0x1c) * 0x1c) >> 2; uintValue3 != 0; uintValue3 = uintValue3 - 1) {
        *stackUintPtr_c = *uintPtr4;
        uintPtr4 = uintPtr4 + 1;
        stackUintPtr_c = stackUintPtr_c + 1;
      }
      for (index = 0; index != 0; index = index + -1) {
        *(uint8_t *)stackUintPtr_c = *(uint8_t *)uintPtr4;
        uintPtr4 = (uint32_t *)((int32_t)uintPtr4 + 1);
        stackUintPtr_c = (uint32_t *)((int32_t)stackUintPtr_c + 1);
      }
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0x10))(g_vbtl);
      uintValue7 = *(uint32_t *)(intValue2 + 0x1c);
      intValue2 = (*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device));
    }
    (**(CodePointer **)(intValue2 + 0x7c))(g_d3_d_device,5,g_vbtl,intValue8,uintValue7,0);
  }
  else {
    uintValue7 = 0;
    if (globalData_00bcad04 < index + globalData_00bcad08) {
      index = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x2020,&num,0);
      globalData_00bcad08 = *(int32_t *)(intValue2 + 0x1c);
      if (index != 0) {
        return;
      }
    }
    else {
      index = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0x20);
      stackUintPtr_c = stackUintPtr_c + globalData_00bcad08 * 7;
      globalData_00bcad08 = globalData_00bcad08 + *(int32_t *)(intValue2 + 0x1c);
      if (index != 0) {
        return;
      }
    }
    if (stackUintPtr_c != (uint32_t *)0x0) {
      for (uintValue3 = (uint32_t)(*(int32_t *)(intValue2 + 0x1c) * 0x1c) >> 2; uintValue3 != 0; uintValue3 = uintValue3 - 1) {
        *stackUintPtr_c = *uintPtr4;
        uintPtr4 = uintPtr4 + 1;
        stackUintPtr_c = stackUintPtr_c + 1;
      }
      for (index = 0; index != 0; index = index + -1) {
        *(uint8_t *)stackUintPtr_c = *(uint8_t *)uintPtr4;
        uintPtr4 = (uint32_t *)((int32_t)uintPtr4 + 1);
        stackUintPtr_c = (uint32_t *)((int32_t)stackUintPtr_c + 1);
      }
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0x10))(g_vbtl);
      (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x7c))
                (g_d3_d_device,3,g_vbtl,uintValue7,*(uint32_t *)(intValue2 + 0x1c),0);
      return;
    }
  }
  return;

}
