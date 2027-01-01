/*
 * Project I.G.I. (2000) - decompiled function 004F7960
 *
 * Name      : RainObj_QueueDraw
 * Module    : fx
 * Signature : void RainObj_QueueDraw(RainObj * rainObj)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void RainObj_QueueDraw(RainObj * rainObj)
{
  rt_native_method_enter(0x004F7960u, "RainObj_QueueDraw", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rainObj)));
  uint32_t result = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((rainObj)))));
  int32_t alloc;

  alloc = Frame_Alloc((int)(0x10));
  GuestGlowFrame *frame = (GuestGlowFrame *)igi_ptr((uintptr_t)alloc);
  frame->context = globalData_00a76c8c;
  frame->values[0] = result;
  RenderQueue_Add((int)(0), ((void *)frame));
  return;

}
