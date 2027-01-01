/*
 * Project I.G.I. (2000) - decompiled function 00421550
 *
 * Name      : MenuButton_Changed
 * Module    : menu
 * Signature : void MenuButton_Changed(MenuButton * menuButton, void * dataPtr)
 * Evidence  : CFG gate PASS, structural score 0.8, confidence 5/6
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

void MenuButton_Changed(MenuButton * menuButton, void * dataPtr)
{
  GuestMenuButton *button = (GuestMenuButton *)igi_ptr((uintptr_t)menuButton);
  uint32_t arg = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  int32_t sprite;
  uint32_t uintValue2;
  uint32_t changedEvent;
  uint32_t type;

  if (button->window.menu != 0) {
    sprite = MenuManager_FindSprite((MenuManager *)igi_ptr((uintptr_t)button->window.menu), (const char *)button->sprite);
    button->image = (uint32_t)sprite;
    if (sprite == 0) {
      button->window.w = 0;
      button->window.h = 0;
    }
    else {
      uintValue2 = Sprite_Width((Sprite *)igi_ptr((uintptr_t)sprite));
      button->window.w = (int32_t)uintValue2;
      uintValue2 = Sprite_Height((Sprite *)igi_ptr((uintptr_t)sprite));
      button->window.h = (int32_t)uintValue2;
    }
  }
  changedEvent = Param_GetChangedEvent();
  type = MenuWindow_GetType();
  (*(CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (type & 0xffff)])((uint32_t)igi_guest_addr(button),arg);
  return;

}
