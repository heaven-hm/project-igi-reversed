/*
 * Project I.G.I. (2000) - decompiled function 00437D50
 *
 * Name      : Smoke_Delete
 * Module    : fx
 * Signature : void Smoke_Delete(Smoke * smoke)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void Smoke_Delete(Smoke * smoke)
{
  rt_native_method_enter(0x00437D50u, "Smoke_Delete", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(smoke)));
  GuestSmoke *self = (GuestSmoke *)igi_ptr((uintptr_t)smoke);
  uint32_t task = (uint32_t)igi_guest_addr(smoke);
  int32_t deactivateEvent;

  deactivateEvent = Task_GetId(((Task *)self));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    uint32_t handler_slot = 0x00a96ae0u + ((deactivateEvent * 0x180 + (uint32_t)self->task.type) * 4u);
    if (igi_guest_code_pointer(handler_slot) != 0u) {
      GuestCodePointer handler = igi_guest_code_pointer(handler_slot);
      uint32_t arguments[1] = { task };
      (void)igi_call_guest(handler, 1u, arguments);
    }
  }
  VarString_Free(((VarString *)&self->condition));
  return;

}
