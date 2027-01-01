/*
 * Project I.G.I. (2000) - decompiled function 004E6C30
 *
 * Name      : Sound_SetPos
 * Module    : sound
 * Signature : void Sound_SetPos(Task * task2, Vec3d * pos)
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

void Sound_SetPos(Task * task2, Vec3d * pos)
{
  int32_t task = (int32_t)igi_guest_addr((const void *)(task2));
  GuestTask *taskView = (GuestTask *)(uintptr_t)task;
  uint32_t position = (uint32_t)igi_guest_addr((const void *)(pos));
  (*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)g_sound_set_pos_event * 0x180 + (uint32_t)taskView->type])
            (task,position);
  return;

}
