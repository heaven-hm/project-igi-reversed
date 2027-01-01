/*
 * Project I.G.I. (2000) - decompiled function 0049D0B0
 *
 * Name      : Direct3DRender_DrawSortedFaceGroup_Spline
 * Module    : d3d
 * Signature : void Direct3DRender_DrawSortedFaceGroup_Spline(SplinePrim * splinePrim)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"

void Direct3DRender_DrawSortedFaceGroup_Spline(SplinePrim * splinePrim)
{
  double * param = (double *)igi_ptr((uintptr_t)(splinePrim));
  uint32_t * uintPtr1;
  int32_t intValue2;
  int32_t intValue3;
  float stackFloat_114;
  float stackFloat_110;
  int32_t * piStack_10c;
  float afStack_108 [2];
  int32_t * piStack_100;
  uint32_t stackUint_fc;
  float stackFloat_f8;
  int32_t * piStack_f4;
  double * stackDoublePtr_f0;
  uint32_t stackUint_ec;
  int32_t * piStack_e8;
  uint32_t stackUint_e4;
  uint32_t stackUint_e0;
  int32_t * piStack_dc;
  uint32_t stackUint_d8;
  uint32_t stackUint_d4;
  int32_t * piStack_d0;
  uint32_t stackUint_cc;
  uint32_t stackUint_c8;
  int32_t * piStack_c4;
  uint32_t stackUint_c0;
  uint32_t stackUint_bc;
  int32_t * piStack_b8;
  uint32_t stackUint_b4;
  uint32_t stackUint_b0;
  uint32_t stackUint_ac;
  int32_t * piStack_a8;
  double stackDouble_a4;

  uintPtr1 = *(uint32_t **)(param + 4);
  intValue2 = *(int32_t *)(uintptr_t)(int64_t)(((int32_t)param + 0x24));
  if (*(int32_t *)(g_d3_d_texture_states + 4) != g_tex_stage_idx) {
    *(int32_t *)(g_d3_d_texture_states + 4) = g_tex_stage_idx;
    stackDouble_a4 = 2.39009839117501e-317;
    (**(CodePointer **)(g_d3_d_texture_states + 0x14 + g_tex_stage_idx * 4))();
  }
  if (*(int32_t *)(g_d3_d_blend_states + 4) != g_opaque_blend_idx) {
    *(int32_t *)(g_d3_d_blend_states + 4) = g_opaque_blend_idx;
    stackDouble_a4 = 2.3901176597352e-317;
    (**(CodePointer **)(g_d3_d_blend_states + 0x14 + g_opaque_blend_idx * 4))();
  }
  if (*(int32_t *)(g_d3_d_render_states + 4) != g_lit_idx) {
    *(int32_t *)(g_d3_d_render_states + 4) = g_lit_idx;
    stackDouble_a4 = 2.39013742236103e-317;
    (**(CodePointer **)(g_d3_d_render_states + 0x14 + g_lit_idx * 4))();
  }
  if (*(int32_t *)(g_d3_d_clip_states + 4) != g_d3_d_clipping_on_index) {
    *(int32_t *)(g_d3_d_clip_states + 4) = g_d3_d_clipping_on_index;
    stackDouble_a4 = 2.39015669092122e-317;
    (**(CodePointer **)(g_d3_d_clip_states + 0x14 + g_d3_d_clipping_on_index * 4))();
  }
  *(uint32_t *)(g_d3_d_blend_states + 4) = 0xffffffff;
  *(uint32_t *)(g_d3_d_render_states + 4) = 0xffffffff;
  if ((*(uint8_t *)(intValue2 + 0x18) & 1) == 0) {
    stackDouble_a4 = 2.12199585865227e-314;
    piStack_a8 = g_d3_d_device;
    stackUint_ac = 0x49d1f4;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_ac = 4;
    stackUint_b0 = 1;
    stackUint_b4 = 0;
    piStack_b8 = g_d3_d_device;
    stackUint_bc = 0x49d208;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))();
    stackUint_bc = 1;
    stackUint_c0 = 0x1b;
    piStack_c4 = g_d3_d_device;
    stackUint_c8 = 0x49d217;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_c8 = 5;
    stackUint_cc = 0x13;
    piStack_d0 = g_d3_d_device;
    stackUint_d4 = 0x49d226;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_d4 = 6;
    stackUint_d8 = 0x14;
    piStack_dc = g_d3_d_device;
    stackUint_e0 = 0x49d235;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackDouble_a4 = (double)(*(float *)(uintptr_t)(int64_t)((*(int32_t *)igi_ptr((uintptr_t)(*(int32_t *)(*(int32_t *)((intptr_t)param + 0x1c) + 0xc) + 0xc)) +
                                   0x30)) + (float)*param);
    stackDoublePtr_f0 = &stackDouble_a4;
    stackUint_ec = *(uint32_t *)(uintptr_t)(int64_t)((*(int32_t *)igi_ptr((uintptr_t)(*(int32_t *)(*(int32_t *)((intptr_t)param + 0x1c) + 0xc) + 0xc)) + 0x3c));
    piStack_f4 = (int32_t *)0x49d27b;
    Fog_SetRange((const Vec3d *)(uintptr_t)((const Vec3d *)0), (float)((float)0));
  }
  else {
    stackDouble_a4 = 6.76869934802508e-322;
    piStack_a8 = g_d3_d_device;
    stackUint_ac = 0x49d194;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_ac = 2;
    stackUint_b0 = 1;
    stackUint_b4 = 0;
    piStack_b8 = g_d3_d_device;
    stackUint_bc = 0x49d1a8;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))();
    stackUint_bc = 1;
    stackUint_c0 = 0x1b;
    piStack_c4 = g_d3_d_device;
    stackUint_c8 = 0x49d1b7;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_c8 = 2;
    stackUint_cc = 0x13;
    piStack_d0 = g_d3_d_device;
    stackUint_d4 = 0x49d1c6;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_d4 = 2;
    stackUint_d8 = 0x14;
    piStack_dc = g_d3_d_device;
    stackUint_e0 = 0x49d1d5;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
    stackUint_e0 = 0;
    stackUint_e4 = 0x1c;
    piStack_e8 = g_d3_d_device;
    stackUint_ec = 0x49d1e4;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
  }
  stackUint_ec = 1;
  stackDoublePtr_f0 = (double *)0xf;
  piStack_f4 = g_d3_d_device;
  stackFloat_f8 = 6.779523e-39;
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
  stackFloat_f8 = 1.4013e-45;
  stackUint_fc = 0x18;
  piStack_100 = g_d3_d_device;
  afStack_108[1] = 6.779544e-39;
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
  afStack_108[1] = 7.00649e-45;
  afStack_108[0] = 3.50325e-44;
  piStack_10c = g_d3_d_device;
  stackFloat_110 = 6.779565e-39;
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))();
  stackFloat_110 = 0.0;
  stackFloat_114 = 1.96182e-44;
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device);
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x50))(g_d3_d_device,0x3c,(*(uint8_t *)(intValue2 + 0x1b) + 1) * -0x1000000);
  stackFloat_114 = (float)((long double)g_world_scale * ((long double)*param - (long double)_globalData_00bcab08));
  stackUint_e4 = 0;
  stackFloat_110 = g_world_scale * (float)((long double)param[1] - (long double)_globalData_00bcab10);
  piStack_10c = (int32_t *)(uintptr_t)(int64_t)((g_world_scale * (float)((long double)param[2] - (long double)_globalData_00bcab18)));
  afStack_108[0] = g_world_scale;
  afStack_108[1] = 0.0;
  piStack_100 = (int32_t *)0x0;
  stackUint_fc = 0;
  stackFloat_f8 = g_world_scale;
  piStack_f4 = (int32_t *)0x0;
  stackDoublePtr_f0 = (double *)0x0;
  stackUint_ec = 0;
  piStack_e8 = (int32_t *)g_world_scale;
  Direct3D_MakeMatrix((D3DMATRIX *)(uintptr_t)(&stackUint_c8), (const float *)(uintptr_t)(afStack_108), (const float *)(uintptr_t)(&stackFloat_114));
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x2c))(g_d3_d_device,1,&stackUint_c8);
  intValue3 = Direct3DRender_FillSplineVB(*(uint32_t *)(param + 4),*(uint32_t *)(param + 5));
  if (*(uint16_t *)(intValue2 + 0x10) == 0xffff) {
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,3);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))(g_d3_d_device,0,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x80))
              (g_d3_d_device,*uintPtr1,g_vb_normal,(uint32_t)*(uint16_t *)(intValue2 + 0x12) + intValue3,
               *(uint16_t *)(intValue2 + 0x14),intValue2 + 0x1c,*(uint16_t *)(intValue2 + 0xc),0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x94))(g_d3_d_device,0,1,4);
    return;
  }
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x8c))
            (g_d3_d_device,0,
             *(uint32_t *)(uintptr_t)(int64_t)((*(int32_t *)igi_ptr((uintptr_t)(*(int32_t *)(*(int32_t *)((intptr_t)param + 0x1c) + 0x10) +
                       (uint32_t)*(uint16_t *)(intValue2 + 0x10) * 4)) + 0x20)));
  (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d_device)) + 0x80))
            (g_d3_d_device,*uintPtr1,g_vb_normal,(uint32_t)*(uint16_t *)(intValue2 + 0x12) + intValue3,
             *(uint16_t *)(intValue2 + 0x14),intValue2 + 0x1c,*(uint16_t *)(intValue2 + 0xc),0);
  return;

}
