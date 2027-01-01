/*
 * Project I.G.I. (2000) - decompiled function 004974A0
 *
 * Name      : SoundParams_Init
 * Module    : sound
 * Signature : void SoundParams_Init(SoundParams * soundParams)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"
#include "../us_guest_types.h"

void SoundParams_Init(SoundParams * soundParams)
{
  rt_native_method_enter(0x004974A0u, "SoundParams_Init", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(soundParams)));
  int32_t param = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((soundParams)))));
  GuestSoundParams *self = (GuestSoundParams *)igi_ptr((uintptr_t)(soundParams));
  SoundParams_InitBasic((SoundParams *)igi_ptr((uintptr_t)(param)));
  self->field20[0] = 0;
  self->field20[2] = 0;
  self->field20[4] = 0;
  self->field20[6] = 0;
  self->field20[8] = 0;
  self->field20[10] = 0;
  self->field20[1] = 0;
  self->field20[3] = 0;
  self->field20[5] = 0;
  self->field20[7] = 0;
  self->field20[9] = 0;
  self->field20[11] = 0;
  self->field20[12] = 0;
  return;

}
