/*
 * Project I.G.I. (2000) - decompiled function 00491A90
 *
 * Name      : Display_SetMode
 * Module    : display
 * Signature : void Display_SetMode(DisplayMode * displayMode)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "display.h"
#include "../us_guest_types.h"

void Display_SetMode(DisplayMode * displayMode)
{
  int32_t mode = (int32_t)igi_guest_addr((const void *)(displayMode));
  GuestDisplayMode *mode_view = (GuestDisplayMode *)igi_ptr((uintptr_t)displayMode);
  uint8_t byteValue1;
  char charValue2;
  uint8_t * bytePtr3;
  HWND hWnd;
  DWORD windowStyle;
  int32_t fullscreen;
  uint32_t uintValue6;
  uint32_t uintValue7;
  int32_t intValue8;
  uint8_t * bytePtr9;
  char * charPtr10;
  uint8_t * bytePtr11;
  char * charPtr12;
  bool byteValue13;
  HWND windowHandle;
  LONG coordX;
  LONG coordY;
  BOOL hasMenu;
  UINT windowFlags;
  tagRECT windowRect;

  if (g_display_mode_set != '\0') {
    bytePtr3 = (uint8_t *)mode_view->name;
    fullscreen = -1;
    bytePtr9 = bytePtr3;
    do {
      if (fullscreen == 0) break;
      fullscreen = fullscreen + -1;
      byteValue1 = *bytePtr9;
      bytePtr9 = bytePtr9 + 1;
    } while (byteValue1 != 0);
    if (fullscreen == -2) {
      uintValue6 = 0xffffffff;
      charPtr10 = (char *)&globalData_005c9fa8;
      do {
        charPtr12 = charPtr10;
        if (uintValue6 == 0) break;
        uintValue6 = uintValue6 - 1;
        charPtr12 = charPtr10 + 1;
        charValue2 = *charPtr10;
        charPtr10 = charPtr12;
      } while (charValue2 != '\0');
      uintValue6 = ~uintValue6;
      bytePtr9 = (uint8_t *)(charPtr12 - uintValue6);
      bytePtr11 = bytePtr3;
      for (uintValue7 = uintValue6 >> 2; uintValue7 != 0; uintValue7 = uintValue7 - 1) {
        *(uint32_t *)bytePtr11 = *(uint32_t *)bytePtr9;
        bytePtr9 = bytePtr9 + 4;
        bytePtr11 = bytePtr11 + 4;
      }
      for (uintValue6 = uintValue6 & 3; uintValue6 != 0; uintValue6 = uintValue6 - 1) {
        *bytePtr11 = *bytePtr9;
        bytePtr9 = bytePtr9 + 1;
        bytePtr11 = bytePtr11 + 1;
      }
    }
    if ((((mode_view->width == globalData_00c28b44) && (mode_view->height == globalData_00c28b48)) &&
        (mode_view->depth == globalData_00c28b50)) &&
       ((mode_view->refreshRate == globalData_00c28b58 && (mode_view->fullscreen == globalData_00c28b56))))
    {
      bytePtr9 = &globalData_00c28b5c;
      do {
        byteValue1 = *bytePtr3;
        byteValue13 = byteValue1 < *bytePtr9;
        if (byteValue1 != *bytePtr9) {
label_00491b4e:
          fullscreen = (1 - (uint32_t)byteValue13) - (uint32_t)(byteValue13 != 0);
          goto label_00491b53;
        }
        if (byteValue1 == 0) break;
        byteValue1 = bytePtr3[1];
        byteValue13 = byteValue1 < bytePtr9[1];
        if (byteValue1 != bytePtr9[1]) goto label_00491b4e;
        bytePtr3 = bytePtr3 + 2;
        bytePtr9 = bytePtr9 + 2;
      } while (byteValue1 != 0);
      fullscreen = 0;
label_00491b53:
      if (fullscreen == 0) {
        return;
      }
    }
  }
  Display_RunCallbacks((DisplayCallback *)(uintptr_t)(g_display_set_mode_callbacks));
  if (g_display_mode_set != '\0') {
    Display_UnsetMode((DisplayMode *)(uintptr_t)(mode));
  }
  fullscreen = AppContext_IsFullscreen();
  if (fullscreen == 0) {
    intValue8 = GetSystemMetrics(0);
    fullscreen = mode_view->height;
    windowRect.left = (intValue8 - mode_view->width) / 2;
    intValue8 = GetSystemMetrics(1);
    windowRect.top = (intValue8 - fullscreen) / 2;
    windowRect.right = windowRect.left + mode_view->width;
    windowRect.bottom = fullscreen + windowRect.top;
  }
  else {
    windowRect.left = 0;
    windowRect.top = 0;
    windowRect.right = GetSystemMetrics(0);
    windowRect.bottom = GetSystemMetrics(1);
  }
  hasMenu = 0;
  fullscreen = -0x10;
  hWnd = (HWND)AppContext_GethWnd();
  windowStyle = GetWindowLongA(hWnd,fullscreen);
  AdjustWindowRect(&windowRect,windowStyle,hasMenu);
  fullscreen = windowRect.bottom - windowRect.top;
  windowFlags = 0x44;
  intValue8 = windowRect.right - windowRect.left;
  windowHandle = (HWND)0x0;
  coordX = windowRect.left;
  coordY = windowRect.top;
  hWnd = (HWND)AppContext_GethWnd();
  SetWindowPos(hWnd,windowHandle,coordX,coordY,intValue8,fullscreen,windowFlags);
  hWnd = (HWND)AppContext_GethWnd();
  UpdateWindow(hWnd);
  hWnd = (HWND)AppContext_GethWnd();
  SetFocus(hWnd);
  RenderMode_Select((int)(mode_view->refreshRate));
  fullscreen = Display_GetSetModeMethod();
  (*(CodePointer *)(uintptr_t)(int64_t)((&globalData_00a94e84)[fullscreen]))(mode);
  g_display_mode_set = 1;
  GuestDisplayMode *current_mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  uintValue6 = 0xffffffff;
  charPtr10 = current_mode->name;
  do {
    charPtr12 = charPtr10;
    if (uintValue6 == 0) break;
    uintValue6 = uintValue6 - 1;
    charPtr12 = charPtr10 + 1;
    charValue2 = *charPtr10;
    charPtr10 = charPtr12;
  } while (charValue2 != '\0');
  uintValue6 = ~uintValue6;
  charPtr10 = charPtr12 - uintValue6;
  charPtr12 = (char *)&globalData_005c9fa8;
  for (uintValue7 = uintValue6 >> 2; uintValue7 != 0; uintValue7 = uintValue7 - 1) {
    *(uint32_t *)charPtr12 = *(uint32_t *)charPtr10;
    charPtr10 = charPtr10 + 4;
    charPtr12 = charPtr12 + 4;
  }
  for (uintValue6 = uintValue6 & 3; uintValue6 != 0; uintValue6 = uintValue6 - 1) {
    *charPtr12 = *charPtr10;
    charPtr10 = charPtr10 + 1;
    charPtr12 = charPtr12 + 1;
  }
  return;

}
