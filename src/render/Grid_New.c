/*
 * Project I.G.I. (2000) - decompiled function 004B7630
 *
 * Name      : Grid_New
 * Module    : render
 * Signature : Grid * Grid_New(int intValue, int intValue2, Sprite * sprite)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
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

Grid * Grid_New(int intValue, int intValue2, Sprite * sprite)
{
  int32_t cols = (int32_t)(intValue);
  int32_t rows = (int32_t)(intValue2);
  uint32_t text = (uint32_t)igi_guest_addr((const void *)(sprite));
  GuestGrid *self;
  int32_t fixed;
  uint32_t alloc_size;
  uint32_t uintValue5;
  int16_t *widths;

  uintValue5 = cols * rows;
  alloc_size = uintValue5 + 0x13;
  self = (GuestGrid *)igi_ptr((uintptr_t)Mem_Alloc(alloc_size,4));
  memset(self, 0, alloc_size);
  fixed = Sprite_IsFixed(sprite);
  self->proportional = (int32_t)(fixed == 0);
  self->cols = (int16_t)cols;
  self->rows = (int16_t)rows;
  self->sprite = text;
  self->widths = Mem_Alloc(rows * 2,4);
  widths = (int16_t *)igi_ptr((uintptr_t)self->widths);
  for (fixed = 0; fixed < rows; fixed++) {
    widths[fixed] = 0;
  }
  return (Grid *)self;

}
