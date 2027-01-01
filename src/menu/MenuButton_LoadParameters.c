/*
 * Project I.G.I. (2000) - decompiled function 00421600
 *
 * Name      : MenuButton_LoadParameters
 * Module    : menu
 * Signature : uint32_t MenuButton_LoadParameters(double param1)
 * Evidence  : CFG gate PASS, structural score 0.6, confidence 5/6
 * Naming    : catalog (catalog-only)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

uint32_t MenuButton_LoadParameters(double param1)
{
  int32_t intValue1;
  int32_t intValue2;
  uint16_t type;
  int32_t fade;
  int32_t mode;

  GuestMenuButton *button = (GuestMenuButton *)igi_ptr((uintptr_t)(int32_t)param1);
  intValue2 = (int32_t)param1;
  fade = MenuManager_GetFade((MenuManager *)igi_ptr((uintptr_t)button->window.menu));
  param1 = (float)(fade + -8) * 0.125;
  if (param1 <= 0.0) {
    param1 = 0.0;
  }
  type = MenuWindow_GetType();
  fade = Screen_GetDrawEvent();
  (*(CodePointer *)(&globalData_00a96ae0)[(uint32_t)type + fade * 0x180])(intValue2);
  if (button->image != 0) {
    GuestDisplayMode *display_mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
    intValue1 = button->window.x;
    GuestDisplayMode *display_mode2 = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
    QVertex_DrawFrame((Sprite *)igi_ptr((uintptr_t)button->image), (float)((float)((display_mode->width >> 1) + -0x140 + intValue1)), (float)((float)((display_mode2->height >> 1) + -0xf0 + button->window.y)), (float)(0x43000000), (float)(0x43000000), (float)(0x43000000), (float)(param1), (float)(0x3f800000), (int)(0), (unsigned int)(0x80000), (int)(0));
  }
  return 0;
}
