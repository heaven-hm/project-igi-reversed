/*
 * Project I.G.I. (2000) - decompiled function 004248A0
 *
 * Name      : MenuWindow_HitTest
 * Module    : menu
 * Signature : void MenuWindow_HitTest(MenuWindow * menuWindow, int intValue, int intValue2, int intValue3, int intValue4, int * intPtr, int * intPtr2)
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

void MenuWindow_HitTest(MenuWindow * menuWindow, int intValue, int intValue2, int intValue3, int intValue4, int * intPtr, int * intPtr2)
{
  GuestMenuWindow *window = (GuestMenuWindow *)igi_ptr((uintptr_t)(menuWindow));
  int32_t coordX = (int32_t)(intValue);
  int32_t coordY = (int32_t)(intValue2);
  int32_t width = (int32_t)(intValue3);
  int32_t height = (int32_t)(intValue4);
  uint32_t * matrixX = (uint32_t *)igi_ptr((uintptr_t)(intPtr));
  uint32_t * matrixY = (uint32_t *)igi_ptr((uintptr_t)(intPtr2));
  bool byteValue1;
  uint8_t uintValue2;
  GuestMenuInput * input;
  char charValue4;
  uint8_t uintValue5;
  uint8_t uintValue6;

  if (window->menu == 0) {
    input = NULL;
  }
  else {
    input = (GuestMenuInput *)igi_ptr((uintptr_t)MenuManager_GetInput((MenuManager *)igi_ptr((uintptr_t)window->menu)));
  }
  if (coordX < input->x) {
    if (((coordY < input->y) && (input->x < coordX + width)) &&
       (input->y < coordY + height)) {
      byteValue1 = true;
      goto label_004248ee;
    }
  }
  byteValue1 = false;
label_004248ee:
  if (((input->button != '\0') && (window->held != '\0')) || ((input->pressed != '\0' && (byteValue1)))
     ) {
    charValue4 = '\x01';
  }
  else {
    charValue4 = '\0';
  }
  if (((window->held == '\0') || (input->released == '\0')) || (!byteValue1)) {
    uintValue2 = 0;
  }
  else {
    uintValue2 = 1;
  }
  if (((input->button == '\0') || (charValue4 != '\0')) && (byteValue1)) {
    uintValue6 = 1;
  }
  else {
    uintValue6 = 0;
  }
  window->held = (uint8_t)charValue4;
  if ((window->hover == '\0') && (input->entered == '\0')) {
    uintValue5 = 0;
  }
  else {
    uintValue5 = 1;
  }
  window->wasHover = uintValue5;
  window->hover = uintValue6;
  window->clicked = uintValue2;
  if (matrixX != (uint32_t *)0x0) {
    *matrixX = (uint32_t)input->x;
  }
  if (matrixY != (uint32_t *)0x0) {
    *matrixY = (uint32_t)input->y;
  }
  return;

}
