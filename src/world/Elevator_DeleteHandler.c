/*
 * Project I.G.I. (2000) - decompiled function 0043DCF0
 *
 * Name      : Elevator_DeleteHandler
 * Module    : world
 * Signature : void Elevator_DeleteHandler(Elevator * elevator)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Elevator_DeleteHandler(Elevator * elevator)
{
  int32_t entry = (int32_t)igi_guest_addr((const void *)(elevator));
  GuestElevator *self = (GuestElevator *)igi_ptr((uintptr_t)(elevator));
  int32_t deactivateEvent;
  int32_t intValue2;

  if (self->moving != 0) {
    Sound_Stop(self->moving);
    self->moving = 0;
  }
  deactivateEvent = Task_GetId((Task *)(uintptr_t)(entry));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    if ((CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->obj.task.type] != (CodePointer *)0x0) {
      (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->obj.task.type])(entry);
    }
  }
  for (intValue2 = 0; intValue2 < 10; intValue2 = intValue2 + 1) {
    VarString_Free((VarString *)&self->wantedFloor[intValue2]);
  }
  VarString_Free((VarString *)&self->down);
  VarString_Free((VarString *)&self->up);
  VarString_Free((VarString *)&self->move);
  DynCube_Remove(self->obj.world,entry);
  return;

}
