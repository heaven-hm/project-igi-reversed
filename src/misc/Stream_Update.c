/*
 * Project I.G.I. (2000) - decompiled function 00495DF0
 *
 * Name      : Stream_Update
 * Module    : misc
 * Signature : void Stream_Update(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "misc.h"

void Stream_Update(void)
{
  int32_t intValue1;
  int32_t * ptrVal2;
  uint8_t localVar_4 [4];

  if ((g_stream_ready != '\0') && (g_stream_file != 0)) {
    ptrVal2 = g_stream_buffer;
    (**(CodePointer **)((*(uint32_t *)igi_ptr((uintptr_t)g_stream_buffer)) + 0x10))(g_stream_buffer,localVar_4,0);
    if (ptrVal2 < g_stream_half_size) {
      if (g_stream_half == 0) {
        return;
      }
    }
    else if (g_stream_half != 0) {
      return;
    }
    intValue1 = Stream_Fill((IDirectSoundBuffer *)(uintptr_t)(g_stream_buffer), (DWORD)(g_stream_half), (DWORD)(g_stream_half_size));
    if ((intValue1 != 0) && (g_stream_loop == 0)) {
      Stream_Stop();
    }
    g_stream_half = g_stream_half ^ (uint32_t)g_stream_half_size;
  }
  return;

}
