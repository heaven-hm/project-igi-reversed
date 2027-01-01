/*
 * Project I.G.I. (2000) - decompiled function 00442070
 *
 * Name      : SCameraLens_Delete
 * Module    : scameralens
 * Signature : void SCameraLens_Delete(SCameraLens * sCameraLens)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scameralens.h"
#include "../us_guest_types.h"

void SCameraLens_Delete(SCameraLens * sCameraLens)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  uint32_t taskList3;

  if (lens->beep != 0) {
    TaskRef_Remove((Task **)(uintptr_t)(lens->beep));
    lens->beep = 0;
  }
  taskList3 = Game_GetTaskList3();
  QTaskList_Remove((QTaskList *)(uintptr_t)((QTaskList *)(taskList3)), (void *)(uintptr_t)((void *)0));
  QTaskList_Remove((QTaskList *)(uintptr_t)(g_lens_list), (void *)(uintptr_t)((int32_t)igi_guest_addr(lens)));
  Sector_RemoveObject((RigidDynCubeObj *)(uintptr_t)((int32_t)igi_guest_addr(lens)));
  DynCube_Remove(lens->object.world,(int32_t)igi_guest_addr(lens));
  AIDetection_RemoveRefs((AIDetection *)(uintptr_t)((int32_t)igi_guest_addr(lens) + 0x188));
  return;

}
