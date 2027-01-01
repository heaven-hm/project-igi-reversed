/*
 * Project I.G.I. (2000) - decompiled function 00493830
 *
 * Name      : Direct3D_CreateVertexBuffers
 * Module    : d3d
 * Signature : void Direct3D_CreateVertexBuffers(void)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"

void Direct3D_CreateVertexBuffers(void)
{
  int32_t intValue1;
  uint32_t errorString;
  int32_t * piStack_43c;
  uint32_t ** stackUintPtrPtr_438;
  int32_t * piStack_434;
  char * stackCharPtr_430;
  int32_t * piStack_42c;
  uint32_t * stackUintPtr_428;
  uint32_t * stackUintPtr_424;
  int32_t stackInt_420;
  uint32_t localVar_414;
  int32_t localVar_410 [260];

  localVar_410[0] = (-(uint32_t)(g_d3_d_tn_l != 0) & 0xfffff800) + 0x10800;
  stackInt_420 = 0;
  stackUintPtr_428 = &localVar_414;
  localVar_414 = 0x10;
  localVar_410[1] = 0x112;
  localVar_410[2] = 4000;
  stackUintPtr_424 = &g_vb_normal;
  piStack_42c = g_d3_d;
  stackCharPtr_430 = (char *)0x49387f;
  intValue1 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d)) + 0x14))();
  if (intValue1 != 0) {
    piStack_434 = localVar_410;
    stackCharPtr_430 = string_Couldn_t_create_dynamic_vertex_b_005436b0;
    stackUintPtrPtr_438 = (uint32_t **)0x493894;
    Game_DataSymbolLoad();
    piStack_43c = (int32_t *)0x49389a;
    stackUintPtrPtr_438 = (uint32_t **)intValue1;
    piStack_43c = (int32_t *)DDraw_GetErrorString();
    Error_Show((const char *)(uintptr_t)(string_s_DirectX_error_message_s_005422a4), localVar_410);
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  globalData_00bcad94 = 4000;
  stackInt_420 = (-(uint32_t)(g_d3_d_tn_l != 0) & 0xfffff800) + 0x10800;
  stackCharPtr_430 = (char *)0x0;
  stackUintPtrPtr_438 = &stackUintPtr_424;
  stackUintPtr_424 = (uint32_t *)0x10;
  piStack_434 = &g_vb_lit;
  piStack_43c = g_d3_d;
  intValue1 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d)) + 0x14))();
  if (intValue1 != 0) {
    Game_DataSymbolLoad(&stackInt_420,string_Couldn_t_create_dynamic_vertex_b_005436b0);
    errorString = DDraw_GetErrorString(intValue1);
    Error_Show((const char *)(uintptr_t)(string_s_DirectX_error_message_s_005422a4), &stackInt_420, errorString);
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  globalData_00bcad84 = 1000;
  stackCharPtr_430 = (char *)((-(uint32_t)(g_d3_d_tn_l != 0) & 0xfffff800) + 0x10800);
  piStack_434 = (int32_t *)0x10;
  piStack_42c = (int32_t *)0x144;
  stackUintPtr_428 = (uint32_t *)(uintptr_t)(int64_t)(0x3e8);
  intValue1 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d3_d)) + 0x14))(g_d3_d,&piStack_434,&g_vbtl,0);
  if (intValue1 == 0) {
    globalData_00bcad04 = 1000;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 4))(g_vbtl);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 8))(g_vbtl);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0xc))(g_vbtl,0,&piStack_43c,0);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 4))(g_vbtl);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 8))(g_vbtl);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_vbtl)) + 0x10))(g_vbtl);
    return;
  }
  Game_DataSymbolLoad(&stackCharPtr_430,string_Couldn_t_create_dynamic_vertex_b_005436b0);
  errorString = DDraw_GetErrorString(intValue1);
  Error_Show((const char *)(uintptr_t)(string_s_DirectX_error_message_s_005422a4), &stackCharPtr_430, errorString);
  do {
                    // WARNING: Do nothing block with infinite loop
  } while( true );

}
