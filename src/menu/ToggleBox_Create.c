/*
 * Project I.G.I. (2000) - decompiled function 0041DDD0
 *
 * Name      : ToggleBox_Create
 * Module    : menu
 * Signature : void ToggleBox_Create(ToggleBox * toggleBox, void * dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void ToggleBox_Create(ToggleBox * toggleBox, void * dataPtr)
{
  GuestToggleBox *self = (GuestToggleBox *)igi_ptr((uintptr_t)toggleBox);
  GuestMenuWindow *left_window;
  GuestMenuWindow *right_window;
  int32_t textBox = (int32_t)igi_guest_addr((const void *)(toggleBox));
  uint32_t arg = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  uint32_t type;
  uint32_t type2;

  type = MenuWindow_GetType();
  (*(CodePointer *)(&globalData_00a96ae0)[type & 0xffff])(textBox,arg);
  type2 = MenuWindow_GetType(0);
  type2 = Task_New(0,type2);
  self->left = type2;
  type2 = MenuWindow_GetType(0);
  type2 = Task_New(0,type2);
  self->right = type2;
  left_window = (GuestMenuWindow *)igi_ptr((uintptr_t)self->left);
  right_window = (GuestMenuWindow *)igi_ptr((uintptr_t)self->right);
  left_window->menu = self->window.menu;
  right_window->menu = self->window.menu;
  self->label[0] = 0;
  right_window->centreY = 0;
  left_window->centreY = 0;
  right_window->centreX = 0;
  left_window->centreX = 0;
  self->isOn = 1;
  self->window.w = 0x32;
  self->window.h = 0xf;
  self->yes = 0;
  self->no = 0;
  self->window.centreX = 1;
  self->window.centreY = 1;
  VarString_Init((VarString *)&self->value);
  VarString_Init((VarString *)&self->forward);
  self->registered = 0;
  return;

}
