/*
 * Project I.G.I. (2000) - decompiled function 004952F0
 *
 * Name      : Sound_InitDirectSound
 * Module    : sound
 * Signature : void Sound_InitDirectSound(void)
 * Evidence  : CFG gate PASS, structural score 0.8, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"

void Sound_InitDirectSound(void)
{
  int64_t longValue1;
  long double floatValue2;
  uint16_t uintValue3;
  uint16_t uintValue4;
  int32_t intValue5;
  int32_t * ptrVal6;
  uint32_t uintValue7;
  int32_t index;
  uint32_t * uintPtr9;
  uint16_t stackUint_ec;
  int16_t stackShort_ea;
  uint16_t stackUint_e8;
  uint16_t stackUint_e6;
  int32_t * piStack_e4;
  uint32_t stackUint_e0;
  int32_t * piStack_dc;
  uint32_t hWnd;
  uint32_t stackUint_d4;
  uint32_t stackUint_d0;
  uint32_t * stackUintPtr_cc;
  uint8_t * stackUintPtr_c8;
  int32_t localVar_b8;
  uint32_t stackBytes_a4 [4];
  uint32_t stackUint_94;
  int64_t localVar_8c;
  uint32_t stackUint_7c;
  uint32_t stackBytes_78 [30];

  stackUintPtr_c8 = &globalData_005ca1b8;
  g_sound_ready = 0;
  stackUintPtr_cc = (uint32_t *)0x49530a;
  Sound_InitLists((SoundList *)(uintptr_t)((SoundList *)0));
  _globalData_0067a4a0 = 0xffffd8f0;
  localVar_b8 = 10000;
  ptrVal6 = &globalData_006840e0;
  do {
    floatValue2 = (long double)log2((long double)localVar_b8 * (long double)0.0001);
    longValue1 = (int64_t)ROUND((long double)0.6931471805599453 * floatValue2 * (long double)1442.6950408888495);
    igi_store_subpiece32((void *)&((__typeof__((const void *)&(localVar_8c))){(const void *)&(localVar_8c)}), 0, (int32_t)longValue1);
    if ((int32_t)localVar_8c < -10000) {
      igi_store_subpiece32((void *)&((__typeof__((const void *)&(localVar_8c))){(const void *)&(localVar_8c)}), 0, -10000);
    }
    else if (0 < (int32_t)localVar_8c) {
      igi_store_subpiece32((void *)&((__typeof__((const void *)&(localVar_8c))){(const void *)&(localVar_8c)}), 0, 0);
    }
    *ptrVal6 = (int32_t)localVar_8c;
    ptrVal6 = ptrVal6 + -1;
    localVar_b8 = localVar_b8 + -1;
  } while (0x67a4a0 < (int32_t)ptrVal6);
  stackUintPtr_c8 = (uint8_t *)0x0;
  stackUintPtr_cc = &g_d_sound;
  stackUint_d0 = 0;
  stackUint_d4 = 0x49537a;
  localVar_8c = longValue1;
  intValue5 = ImportThunk_DirectSoundCreate();
  if (intValue5 == 0) {
    stackUint_d4 = 3;
    intValue5 = (*(uint32_t *)igi_ptr((uintptr_t)g_d_sound));
    hWnd = 0x495390;
    hWnd = AppContext_GethWnd();
    piStack_dc = g_d_sound;
    stackUint_e0 = (int32_t *)0x49539b;
    intValue5 = (**(CodePointer **)(intValue5 + 0x18))();
    if (intValue5 == 0) {
      stackUint_e0 = stackBytes_78;
      stackBytes_78[0] = 0x60;
      piStack_e4 = g_d_sound;
      stackUint_e8 = 0x53bb;
      stackUint_e6 = 0x49;
      intValue5 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 0x10))();
      if (intValue5 != 0) {
        stackUint_e8 = igi_subpiece32((const void *)&(g_d_sound), 0);
        stackUint_e6 = (uint16_t)((uint32_t)g_d_sound >> 0x10);
        stackUint_ec = 0x53ca;
        stackShort_ea = 0x49;
        (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 8))();
        g_d_sound = (int32_t *)0x0;
        return;
      }
      uintPtr9 = stackBytes_a4;
      for (intValue5 = 9; intValue5 != 0; intValue5 = intValue5 + -1) {
        *uintPtr9 = 0;
        uintPtr9 = uintPtr9 + 1;
      }
      g_sound_stereo = (uint8_t)(stackUint_7c >> 1) & 1;
      g_sound3_d = 0;
      uintPtr9 = stackBytes_a4;
      for (intValue5 = 9; intValue5 != 0; intValue5 = intValue5 + -1) {
        *uintPtr9 = 0;
        uintPtr9 = uintPtr9 + 1;
      }
      stackUint_e8 = 0;
      stackUint_e6 = 0;
      stackBytes_a4[0] = 0x24;
      stackBytes_a4[1] = 9;
      stackUint_ec = 0xa154;
      stackShort_ea = 0x5c;
      intValue5 = (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 0xc))(g_d_sound,stackBytes_a4);
      if (intValue5 != 0) {
        (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 8))(g_d_sound);
        g_d_sound = (int32_t *)0x0;
        return;
      }
      stackUint_d0 = 0x14;
      stackUintPtr_cc = (uint32_t *)0x0;
      stackUintPtr_c8 = (uint8_t *)0x0;
      intValue5 = (**(CodePointer **)(*g_ds_primary + 0xc))(g_ds_primary,&stackUint_d0);
      if (intValue5 == 0) {
        stackUint_e8 = 0x5622;
        stackUint_e6 = 0;
        stackShort_ea = (g_sound_stereo != 0) + 1;
        _globalData_00676e50 = 1;
        g_sound_voice_count = 0x20;
        piStack_dc = (int32_t *)((uint32_t)(((uint64_t)(igi_subpiece16((const void *)&(piStack_dc), 2)) << 16) | ((uint64_t)(0x12) & 0xFFFFULL)));
        stackUint_ec = 1;
        uintValue3 = (-(uint16_t)((stackUint_94 & 8) != 0) & 8) + 8;
        uintValue4 = (uintValue3 >> 3) * stackShort_ea;
        stackUint_e0 = (int32_t *)((uint32_t)(((uint64_t)(uintValue3) << 16) | ((uint64_t)(uintValue4) & 0xFFFFULL)));
        piStack_e4 = (int32_t *)((uint32_t)uintValue4 * 0x5622);
        intValue5 = (**(CodePointer **)(*g_ds_primary + 0x38))(g_ds_primary,&stackUint_ec);
        if (intValue5 != 0) {
          (**(CodePointer **)(*g_ds_primary + 8))(g_ds_primary);
          (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 8))(g_d_sound);
          g_d_sound = (int32_t *)0x0;
          return;
        }
        intValue5 = (**(CodePointer **)(*g_ds_primary + 0x30))(g_ds_primary,0,0,1);
        if (intValue5 == 0) {
          g_sound_voices = (uint32_t *)Mem_Alloc(g_sound_voice_count * 0x4c,4);
          intValue5 = 0;
          uintPtr9 = g_sound_voices;
          for (uintValue7 = (uint32_t)(g_sound_voice_count * 0x4c) >> 2; uintValue7 != 0; uintValue7 = uintValue7 - 1) {
            *uintPtr9 = 0;
            uintPtr9 = uintPtr9 + 1;
          }
          for (index = 0; index != 0; index = index + -1) {
            *(uint8_t *)uintPtr9 = 0;
            uintPtr9 = (uint32_t *)((int32_t)uintPtr9 + 1);
          }
          if (0 < g_sound_voice_count) {
            index = 0;
            do {
              Sound_ListPush((SoundNode *)(uintptr_t)((uint8_t *)(index + (int32_t)g_sound_voices)), (SoundNode **)(uintptr_t)(&g_free_voices));
              intValue5 = intValue5 + 1;
              index = index + 0x4c;
            } while (intValue5 < g_sound_voice_count);
          }
          _globalData_006840f4 = 0;
          g_sound_ready = 1;
          return;
        }
      }
      (**(CodePointer **)(*g_ds_primary + 8))(g_ds_primary);
    }
    stackUint_e0 = g_d_sound;
    piStack_e4 = (int32_t *)0x49555b;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 8))();
  }
  g_d_sound = (int32_t *)0x0;
  return;

}
