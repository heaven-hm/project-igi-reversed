/*
 * Project I.G.I. (2000) - decompiled function 00495C80
 *
 * Name      : Stream_Close
 * Module    : misc
 * Signature : void Stream_Close(void)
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

void Stream_Close(void)
{
  rt_native_method_enter(0x00495C80u, "Stream_Close", 0u);
  if (g_stream_file != 0) {
    File_Close(((File *)igi_ptr((uintptr_t)((g_stream_file)))));
    uint32_t stream = g_stream_buffer;
    uint32_t vtable = *(uint32_t *)igi_ptr((uintptr_t)stream);
    GuestCodePointer close_handler = igi_guest_code_pointer(vtable + 0x48u);
    uint32_t arguments[1] = { stream };
    (void)igi_call_guest(close_handler, 1u, arguments);
    stream = g_stream_buffer;
    vtable = *(uint32_t *)igi_ptr((uintptr_t)stream);
    GuestCodePointer release_handler = igi_guest_code_pointer(vtable + 8u);
    arguments[0] = stream;
    (void)igi_call_guest(release_handler, 1u, arguments);
  }
  return;

}
