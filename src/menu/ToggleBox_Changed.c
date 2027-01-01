/*
 * Project I.G.I. (2000) - decompiled function 0041DF30
 *
 * Name      : ToggleBox_Changed
 * Module    : menu
 * Signature : void ToggleBox_Changed(ToggleBox * toggleBox, void * dataPtr)
 * Evidence  : CFG gate PASS, structural score 0.857, confidence 5/6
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

void ToggleBox_Changed(ToggleBox * toggleBox, void * dataPtr)
{
  GuestToggleBox *self = (GuestToggleBox *)igi_ptr((uintptr_t)toggleBox);
  int32_t textBox = (int32_t)igi_guest_addr((const void *)(toggleBox));
  uint32_t arg = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  int32_t font;
  uint32_t string;
  uint32_t string2;
  uint32_t changedEvent;
  uint32_t type;

  font = MenuManager_FindFont((MenuManager *)igi_ptr((uintptr_t)self->window.menu), (const char *)(uintptr_t)(string_font4_fnt_0053b550));
  string2 = self->window.menu;
  if (self->yes != 0) {
    Text_Free((Text *)igi_ptr((uintptr_t)self->yes));
  }
  if (self->no != 0) {
    Text_Free((Text *)igi_ptr((uintptr_t)self->no));
  }
  if (font != 0) {
    string = MenuManager_GetString((MenuManager *)igi_ptr((uintptr_t)string2), (const char *)(uintptr_t)(&globalPointer_globalData_0053b688));
    string = (uint32_t)(uintptr_t)Text_New((Sprite *)igi_ptr((uintptr_t)font), (float)(0), (float)(0), (const char *)(uintptr_t)(string));
    self->yes = string;
    string2 = MenuManager_GetString((MenuManager *)igi_ptr((uintptr_t)string2), (const char *)(uintptr_t)(&globalData_0053b684));
    string2 = (uint32_t)(uintptr_t)Text_New((Sprite *)igi_ptr((uintptr_t)font), (float)(0), (float)(0), (const char *)(uintptr_t)(string2));
    self->no = string2;
    ((GuestText *)igi_ptr((uintptr_t)self->yes))->unk20 = 0;
    ((GuestText *)igi_ptr((uintptr_t)self->no))->unk20 = 0;
  }
  VarString_Bind((VarString *)&self->value, (Task *)self);
  VarString_Bind((VarString *)&self->forward, (Task *)self);
  changedEvent = Param_GetChangedEvent();
  type = MenuWindow_GetType();
  (*(CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (type & 0xffff)])(textBox,arg);
  return;

}
