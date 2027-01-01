/*
 * Project I.G.I. (2000) - decompiled function 0041F6C0
 *
 * Name      : SlideBar_Delete
 * Module    : menu
 * Signature : void SlideBar_Delete(SlideBar * slideBar2)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void SlideBar_Delete(SlideBar * slideBar2)
{
  GuestSlideBar *self = (GuestSlideBar *)igi_ptr((uintptr_t)slideBar2);
  int32_t slideBar = (int32_t)igi_guest_addr((const void *)(slideBar2));
  int32_t deactivateEvent;

  VarString_Free((VarString *)&self->loadExpr);
  VarString_Free((VarString *)&self->changeExpr);
  VarString_Free((VarString *)&self->updateExpr);
  VarString_Free((VarString *)&self->stepExpr);
  VarString_Free((VarString *)&self->valueExpr);
  MenuManager_Free((void *)(uintptr_t)self->minButton);
  MenuManager_Free((void *)(uintptr_t)self->maxButton);
  deactivateEvent = Level_GetDeactivateEvent();
  (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->task.type])(slideBar);
  return;

}
