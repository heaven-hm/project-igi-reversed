/*
 * Project I.G.I. (2000) - decompiled function 00446AC0
 *
 * Name      : Door_DeleteHandler
 * Module    : world
 * Signature : void Door_DeleteHandler(Door * door)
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

void Door_DeleteHandler(Door * door)
{
  int32_t data = (int32_t)igi_guest_addr((const void *)(door));
  GuestDoor *self = (GuestDoor *)igi_ptr((uintptr_t)(door));
  uint32_t taskList0;
  int32_t deactivateEvent;

  taskList0 = Game_GetTaskList0();
  QTaskList_Remove((QTaskList *)(uintptr_t)((QTaskList *)(taskList0)), (void *)(uintptr_t)(door));
  if (self->obj.attached != 0) {
    Task_Delete((Task *)(uintptr_t)(self->obj.attached));
  }
  deactivateEvent = Task_GetId((Task *)(uintptr_t)(data));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    if ((CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->obj.task.type] != (CodePointer *)0x0) {
      (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->obj.task.type])(data);
    }
  }
  VarString_Free((VarString *)&self->openExpr);
  VarString_Free((VarString *)&self->closeExpr);
  VarString_Free((VarString *)&self->lockExpr);
  DynCube_Remove(self->obj.world,data);
  return;

}
