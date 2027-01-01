/*
 * Project I.G.I. (2000) - decompiled function 00486020
 *
 * Name      : StatusMessageScreen_Draw
 * Module    : menu
 * Signature : void StatusMessageScreen_Draw(StatusMessageScreen * statusMessageScreen)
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

void StatusMessageScreen_Draw(StatusMessageScreen * statusMessageScreen)
{
  /* Reversed Mods sandbox: the hud module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_HUD))
    return;
  GuestStatusMessageScreen *screen = (GuestStatusMessageScreen *)igi_ptr((uintptr_t)statusMessageScreen);
  float line_x;
  GuestDisplayMode *display_mode;
  GuestDisplayMode *display_mode2;
  int32_t width;
  int32_t height;
  int32_t slot_index;
  float line_y;

  Game_Get();
  Game_Get();
  display_mode = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  width = display_mode->width;
  display_mode2 = (GuestDisplayMode *)igi_ptr((uintptr_t)Display_GetMode());
  height = display_mode2->height;
  slot_index = 0;
  line_x = (float)width * 0.015625;
  line_y = (float)height * 0.020833334;
  do {
    if (screen->lines[slot_index].used != 0) {
      StatusMessage *message = StatusMessageScreen_GetMessage(statusMessageScreen, (int)(slot_index));
      /* Reversed Mods - Code below here updated to add mods to original game:
       * a HUD message whose task was deleted still has its screen entry
       * flagged live; drop that stale line through the game's own removal path
       * instead of dereferencing a null StatusMessage. */
      if (message == NULL) {
        StatusMessageScreen_RemoveLine(statusMessageScreen, (int)(slot_index));
      }
      else {
        GuestStatusMessage *message_view = (GuestStatusMessage *)igi_ptr((uintptr_t)message);
        if (message_view->plain == 0) {
          StatusMessageScreen_DrawLine(statusMessageScreen, (int)(slot_index), (float)(line_x), (float)(line_y));
        }
        else {
          StatusMessageScreen_DrawPlainLine(statusMessageScreen, (int)(slot_index), (float)(line_x), (float)((float)height * 0.8645833));
        }
        line_y = line_y + 42.0;
      }
    }
    slot_index = slot_index + 1;
  } while (slot_index < 0x18);
  return;

}
