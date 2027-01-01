/*
 * Project I.G.I. (2000) - decompiled function 004426D0
 *
 * Name      : SCamera_Delete
 * Module    : scamera
 * Signature : void SCamera_Delete(SCamera * sCamera)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"
#include "../us_guest_types.h"

void SCamera_Delete(SCamera * sCamera)
{
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(sCamera));
  int32_t deactivateEvent;

  AIDetection_Remove((void *)(uintptr_t)((int32_t)igi_guest_addr(camera)));
  deactivateEvent = Task_GetId((Task *)(uintptr_t)((int32_t)igi_guest_addr(camera)));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    if ((CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)camera->object.task.type] != (CodePointer *)0x0) {
      (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)camera->object.task.type])((int32_t)igi_guest_addr(camera));
    }
  }
  VarString_Free((VarString *)(uintptr_t)((int32_t)igi_guest_addr(camera) + 0x174));
  Sector_RemoveObject((RigidDynCubeObj *)(uintptr_t)((int32_t)igi_guest_addr(camera)));
  DynCube_Remove(camera->object.world,(int32_t)igi_guest_addr(camera));
  return;

}
