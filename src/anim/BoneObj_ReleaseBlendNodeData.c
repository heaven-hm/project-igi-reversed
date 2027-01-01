/*
 * Project I.G.I. (2000) - decompiled function 004D36E0
 *
 * Name      : BoneObj_ReleaseBlendNodeData
 * Module    : anim
 * Signature : void BoneObj_ReleaseBlendNodeData(BlendNode * blendNode)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"
#include "../us_guest_types.h"
void BoneObj_ReleaseBlendNodeData(BlendNode * blendNode)
{
  rt_native_method_enter(0x004D36E0u, "BoneObj_ReleaseBlendNodeData", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(blendNode)));
  GuestBlendNode *self = (GuestBlendNode *)igi_ptr((uintptr_t)blendNode);
  Task_Nothing();
  if (self->freeFn != 0u) {
    GuestCodePointer handler = self->freeFn;
    uint32_t arguments[1] = { self->data };
    (void)igi_call_guest(handler, 1u, arguments);
  }
  self->data = 0;
  self->freeFn = 0;
  self->unk0C = 0;
  self->unk14 = 0;
  return;
}
