/*
 * Project I.G.I. (2000) - decompiled function 0049F700
 *
 * Name      : Direct3DRender_DrawBoneMesh
 * Module    : d3d
 * Signature : void Direct3DRender_DrawBoneMesh(MeshDrawArg * meshDrawArg)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"

void Direct3DRender_DrawBoneMesh(MeshDrawArg * meshDrawArg)
{
  float * arg = (float *)igi_ptr((uintptr_t)(meshDrawArg));
  float floatValue1;
  int32_t boneMeshLOD;
  int32_t intValue3;
  int32_t intValue4;
  uint32_t unaffEBX;
  int32_t unaffEBP;
  float floatValue5;
  int32_t unaffESI;
  uint32_t * uintPtr6;
  uint32_t * uintPtr7;
  long double aspect;
  uint8_t stackBytes_1d0 [4];
  int32_t stackInt_1cc;
  float stackFloat_1c8;
  float stackFloat_1c4;
  float stackFloat_1c0;
  float stackFloat_1bc;
  float afStack_1b8 [5];
  uint32_t stackUint_1a4;
  uint32_t stackUint_1a0;
  uint32_t stackUint_19c;
  float stackFloat_198;
  uint32_t stackUint_194;
  uint32_t stackBytes_190 [16];
  float stackFloat_150;
  float stackFloat_14c;
  float stackFloat_148;
  float stackFloat_144;
  uint32_t stackUint_130;
  uint8_t stackBytes_e8 [52];
  uint8_t stackBytes_b4 [12];
  uint32_t stackBytes_a8 [42];

  floatValue5 = *arg;
  intValue4 = *(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0x74));
  if ((intValue4 != 0) &&
     (stackInt_1cc = intValue4, stackFloat_1bc = floatValue5, boneMeshLOD = Mesh3D_ExcludeBone((BoneMeshObj *)(uintptr_t)(floatValue5), (void *)(uintptr_t)(stackBytes_1d0)),
     boneMeshLOD == 0)) {
    boneMeshLOD = Mesh3D_GetBoneMeshLOD((BoneMeshObj *)(uintptr_t)(floatValue5));
    if (*(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0xd4)) == 0) {
      boneMeshLOD = 0;
    }
    else if (boneMeshLOD == -1) {
      return;
    }
    if (*(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0xd4)) == 0) {
      uintPtr6 = &g_trans_context;
      uintPtr7 = stackBytes_a8;
      for (intValue4 = 0x2a; intValue4 != 0; intValue4 = intValue4 + -1) {
        *uintPtr7 = *uintPtr6;
        uintPtr6 = uintPtr6 + 1;
        uintPtr7 = uintPtr7 + 1;
      }
      uintPtr6 = stackBytes_a8;
      uintPtr7 = stackBytes_190;
      for (intValue4 = 0x2a; intValue4 != 0; intValue4 = intValue4 + -1) {
        *uintPtr7 = *uintPtr6;
        uintPtr6 = uintPtr6 + 1;
        uintPtr7 = uintPtr7 + 1;
      }
      stackFloat_150 = (float)(&globalData_00b81700)[*(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0xd4))];
      floatValue1 = _globalData_00bcabc4 * (float)(&globalData_00b81700)[*(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0xd4))];
      aspect = (long double)Display_GetAspect();
      stackFloat_14c = (float)((long double)floatValue1 / (aspect * (long double)_globalData_00bcabc0));
      stackFloat_148 = _globalData_00bcabc8 / stackFloat_150;
      aspect = (long double)Display_GetAspect();
      stackUint_130 = 0;
      stackFloat_144 = (float)(aspect * (long double)stackFloat_148);
      TransContext_Select((TransContext *)(uintptr_t)(stackBytes_190));
      intValue4 = stackInt_1cc;
    }
    intValue4 = *(int32_t *)(*(int32_t *)(*(int32_t *)(intValue4 + boneMeshLOD * 4) + 0xc) + 0xc);
    stackFloat_1c8 = g_world_scale *
                 (float)((long double)*(double *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0x20)) - (long double)_globalData_00bcab08);
    stackUint_194 = 0;
    stackFloat_1c4 = g_world_scale *
                 (float)((long double)*(double *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0x28)) - (long double)_globalData_00bcab10);
    stackFloat_1c0 = (float)((long double)g_world_scale *
                        ((long double)*(double *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0x30)) - (long double)_globalData_00bcab18));
    afStack_1b8[0] = g_world_scale;
    afStack_1b8[1] = 0.0;
    afStack_1b8[2] = 0.0;
    afStack_1b8[3] = 0.0;
    afStack_1b8[4] = g_world_scale;
    stackUint_1a4 = 0;
    stackUint_1a0 = 0;
    stackUint_19c = 0;
    stackFloat_198 = g_world_scale;
    Direct3D_MakeMatrix((D3DMATRIX *)(uintptr_t)(stackBytes_e8), (const float *)(uintptr_t)(afStack_1b8), (const float *)(uintptr_t)(&stackFloat_1c8));
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x2c))(g_d3_d_device,1,stackBytes_e8);
    Fog_SetRange((const Vec3d *)(uintptr_t)((double *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0x20))), (float)(*(uint32_t *)(intValue4 + 0x3c)));
    if (*(int32_t *)(intValue4 + 0x20) == 1) {
      uintPtr6 = *(uint32_t **)(intValue4 + 0x24);
      intValue4 = uintPtr6[7];
      boneMeshLOD = BoneMesh_Skin(uintPtr6,unaffEBX,(int32_t)floatValue5 + 0x68,boneMeshLOD);
      if (*(int32_t *)(g_d3_d_texture_states + 4) != g_tex_stage_idx) {
        *(int32_t *)(g_d3_d_texture_states + 4) = g_tex_stage_idx;
        (**(CodePointer **)(g_d3_d_texture_states + 0x14 + g_tex_stage_idx * 4))(0);
      }
      if (*(int32_t *)(g_d3_d_blend_states + 4) != g_opaque_blend_idx) {
        *(int32_t *)(g_d3_d_blend_states + 4) = g_opaque_blend_idx;
        (**(CodePointer **)(g_d3_d_blend_states + 0x14 + g_opaque_blend_idx * 4))(0);
      }
      if (*(int32_t *)(g_d3_d_render_states + 4) != g_lit_idx) {
        *(int32_t *)(g_d3_d_render_states + 4) = g_lit_idx;
        (**(CodePointer **)(g_d3_d_render_states + 0x14 + g_lit_idx * 4))(0);
      }
      intValue3 = g_d3_d_clipping_off_index;
      if (unaffEBP == 0) {
        intValue3 = g_d3_d_clipping_on_index;
      }
      if (*(int32_t *)(g_d3_d_clip_states + 4) != intValue3) {
        intValue3 = g_d3_d_clipping_off_index;
        if (unaffEBP == 0) {
          intValue3 = g_d3_d_clipping_on_index;
        }
        *(int32_t *)(g_d3_d_clip_states + 4) = intValue3;
        intValue3 = g_d3_d_clipping_off_index;
        if (unaffEBP == 0) {
          intValue3 = g_d3_d_clipping_on_index;
        }
        (**(CodePointer **)(g_d3_d_clip_states + 0x14 + intValue3 * 4))(0);
      }
      while( true ) {
        if (*(uint16_t *)(intValue4 + 0x10) == 0xffff) {
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,3);
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))(g_d3_d_device,0,0);
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x80))
                    (g_d3_d_device,*uintPtr6,g_vb_normal,(uint32_t)*(uint16_t *)(intValue4 + 0x12) + boneMeshLOD,
                     *(uint16_t *)(intValue4 + 0x14),intValue4 + 0x1c,*(uint16_t *)(intValue4 + 0xc),0);
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,4);
        }
        else {
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))
                    (g_d3_d_device,0,
                     *(uint32_t *)
                      (*(int32_t *)(*(int32_t *)(unaffESI + 0x10) + (uint32_t)*(uint16_t *)(intValue4 + 0x10) * 4) +
                      0x20));
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x80))
                    (g_d3_d_device,*uintPtr6,g_vb_normal,(uint32_t)*(uint16_t *)(intValue4 + 0x12) + boneMeshLOD,
                     *(uint16_t *)(intValue4 + 0x14),intValue4 + 0x1c,*(uint16_t *)(intValue4 + 0xc),0);
          floatValue5 = stackFloat_1c8;
        }
        if (*(uint16_t *)(intValue4 + 0xe) == 0xffff) break;
        intValue4 = intValue4 + 0x1c + (uint32_t)*(uint16_t *)(intValue4 + 0xe);
      }
    }
    if (*(int32_t *)(uintptr_t)(int64_t)(((int32_t)floatValue5 + 0xd4)) == 0) {
      TransContext_Select((TransContext *)(uintptr_t)(stackBytes_b4));
    }
  }
  return;

}
