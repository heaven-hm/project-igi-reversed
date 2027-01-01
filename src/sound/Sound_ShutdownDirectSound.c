/*
 * Project I.G.I. (2000) - decompiled function 00495AE0
 *
 * Name      : Sound_ShutdownDirectSound
 * Module    : sound
 * Signature : void Sound_ShutdownDirectSound(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"

void Sound_ShutdownDirectSound(void)
{
  if (g_sound_voices != 0) {
    Mem_Free((void *)(uintptr_t)(g_sound_voices));
    g_sound_voices = 0;
    g_free_voices = 0;
    _globalData_006840f4 = 0;
  }
  if (g_d_sound != (int32_t *)0x0) {
    if (g_sound3_d != '\0') {
      (**(CodePointer **)(*g_ds_listener + 8))(g_ds_listener);
    }
    (**(CodePointer **)(*g_ds_primary + 0x48))(g_ds_primary);
    (**(CodePointer **)(*g_ds_primary + 8))(g_ds_primary);
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_d_sound)) + 8))(g_d_sound);
  }
  return;

}
