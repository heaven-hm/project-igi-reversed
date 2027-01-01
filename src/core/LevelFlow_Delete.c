/*
 * Project I.G.I. (2000) - decompiled function 00489200
 *
 * Name      : LevelFlow_Delete
 * Module    : core
 * Signature : void LevelFlow_Delete(LevelFlow * levelFlow)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void LevelFlow_Delete(LevelFlow * levelFlow)
{
  int32_t left = (int32_t)igi_guest_addr((const void *)(levelFlow));
  GuestLevelFlow *flow = (GuestLevelFlow *)igi_ptr((uintptr_t)left);
  int32_t deactivateEvent;

  g_level_flow = 0;
  Game_ClearPlayers();
  deactivateEvent = Task_GetId((Task *)(uintptr_t)(left));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    if ((CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + flow->task.type] != (CodePointer *)0x0) {
      (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + flow->task.type])(left);
    }
  }
  VarString_Free((VarString *)(uintptr_t)igi_guest_addr(flow->completeVarString));
  VarString_Free((VarString *)(uintptr_t)igi_guest_addr(flow->failedVarString));
  MenuManager_Free((void *)(uintptr_t)flow->menu);
  flow->menu = 0;
  return;

}
