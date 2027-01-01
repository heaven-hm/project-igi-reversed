/*
 * Project I.G.I. (2000) - decompiled function 004B7730
 *
 * Name      : Grid_UpdateRow
 * Module    : render
 * Signature : void Grid_UpdateRow(Grid * grid, int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"
#include "../us_guest_types.h"

void Grid_UpdateRow(Grid * grid, int intValue)
{
  rt_native_method_enter(0x004B7730u, "Grid_UpdateRow", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(grid)), (uint64_t)(uint32_t)(intValue));
  GuestGrid *grid_view = (GuestGrid *)igi_ptr((uintptr_t)(grid));
  GuestSprite *sprite_view = (GuestSprite *)igi_ptr((uintptr_t)grid_view->sprite);
  int32_t row = (int32_t)(intValue);
  uint8_t byteValue2;
  int32_t intValue3;
  int16_t shortValue4;
  int32_t intValue5;
  int16_t shortValue6;
  int16_t shortValue7;
  int16_t shortValue8;
  int32_t intValue9;

  intValue9 = (int32_t)grid_view->cols;
  intValue3 = (int32_t)sprite_view->frames;
  shortValue8 = 0;
  shortValue6 = 0;
  if (grid_view->proportional == 0) {
    shortValue4 = Sprite_Width(((Sprite *)igi_ptr((uintptr_t)grid_view->sprite)));
    shortValue7 = 0;
    if (0 < intValue9) {
      for (intValue5 = 0; intValue5 < intValue9; intValue5++) {
        shortValue6 = shortValue7;
        if (grid_view->cells[intValue9 * row + intValue5] != '\0') {
          shortValue6 = shortValue8 + shortValue4;
        }
        shortValue8 = shortValue8 + shortValue4;
        shortValue7 = shortValue6;
      }
    }
    *((int16_t *)igi_ptr((uintptr_t)grid_view->widths + (uint32_t)row * 2u)) = shortValue6;
    return;
  }
  if (grid_view->proportional == 1) {
    shortValue4 = Sprite_Advance(((Sprite *)igi_ptr((uintptr_t)grid_view->sprite)));
    shortValue7 = 0;
    if (0 < intValue9) {
      for (intValue5 = 0; intValue5 < intValue9; intValue5++) {
        byteValue2 = grid_view->cells[intValue9 * row + intValue5];
        if (byteValue2 == 0) {
          shortValue8 = shortValue8 + shortValue4;
          shortValue6 = shortValue7;
        }
        else {
          shortValue8 = shortValue8 + *((int16_t *)igi_ptr((uintptr_t)((intValue3 + -0x14 + (uint32_t)byteValue2 * 0x24))));
          shortValue6 = shortValue8;
        }
        shortValue7 = shortValue6;
      }
    }
    *((int16_t *)igi_ptr((uintptr_t)grid_view->widths + (uint32_t)row * 2u)) = shortValue6;
  }
  return;

}
