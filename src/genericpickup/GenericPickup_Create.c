/*
 * Project I.G.I. (2000) - decompiled function 0046C2B0
 *
 * Name      : GenericPickup_Create
 * Module    : genericpickup
 * Signature : void GenericPickup_Create(GenericPickup * genericPickup)
 * Evidence  : CFG gate PASS, structural score 0.5, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "genericpickup.h"

void GenericPickup_Create(GenericPickup * genericPickup)
{
  int32_t task = (int32_t)igi_guest_addr((const void *)(genericPickup));
  GuestGenericPickup * self = (GuestGenericPickup *)(uintptr_t)task;
  float floatValue1;
  uint32_t taskList2;
  long double radius;

  taskList2 = Game_GetTaskList2();
  QTaskList_Add((QTaskList *)(uintptr_t)((QTaskList *)(taskList2)), (void *)(uintptr_t)(genericPickup));
  self->bounds[0] = 0;
  self->bounds[2] = 0;
  self->bounds[4] = 0;
  self->bounds[1] = 0;
  self->bounds[3] = 0;
  self->bounds[5] = 0;
  taskList2 = Game_GetWorld(task,0);
  RigidDynCubeObj_Init(taskList2);
  if (self->rangeB <= self->rangeC) {
    floatValue1 = self->rangeC;
  }
  else {
    floatValue1 = self->rangeB;
  }
  if (self->rangeA <= floatValue1) {
    if (self->rangeB <= self->rangeC) {
      floatValue1 = self->rangeC;
    }
    else {
      floatValue1 = self->rangeB;
    }
  }
  else {
    floatValue1 = self->rangeA;
  }
  radius = (long double)VirModel_GetRadius(self->model,2);
  taskList2 = Game_GetWorld(task,(uint32_t *)(task + 0xf0),(float)(radius * (long double)floatValue1));
  DynCube_Add(taskList2);
  taskList2 = DynCubeObj_GetPosition(task);
  taskList2 = Game_GetWorld(task,taskList2);
  Sector_AddObject(taskList2);
  self->pickedUp = 0;
  self->actionRequested = 0;
  self->active = 1;
  self->modelPath[0] = 0;
  return;

}
