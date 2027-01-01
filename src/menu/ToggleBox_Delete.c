/*
 * Project I.G.I. (2000) - decompiled function 0041DEB0
 *
 * Name      : ToggleBox_Delete
 * Module    : menu
 * Signature : void ToggleBox_Delete(ToggleBox * toggleBox)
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

void ToggleBox_Delete(ToggleBox * toggleBox)
{
  GuestToggleBox *self = (GuestToggleBox *)igi_ptr((uintptr_t)toggleBox);
  int32_t textBox = (int32_t)igi_guest_addr((const void *)(toggleBox));
  int32_t deactivateEvent;

  if (self->yes != 0) {
    Text_Free((Text *)igi_ptr((uintptr_t)self->yes));
  }
  if (self->no != 0) {
    Text_Free((Text *)igi_ptr((uintptr_t)self->no));
  }
  Task_Delete((Task *)igi_ptr((uintptr_t)self->left));
  Task_Delete((Task *)igi_ptr((uintptr_t)self->right));
  VarString_Free((VarString *)&self->value);
  VarString_Free((VarString *)&self->forward);
  deactivateEvent = Level_GetDeactivateEvent();
  (*(CodePointer *)(&globalData_00a96ae0)[deactivateEvent * 0x180 + (uint32_t)self->window.task.type])(textBox);
  return;

}
