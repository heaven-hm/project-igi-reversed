/*
 * Project I.G.I. (2000) - decompiled function 004B7C40
 *
 * Name      : Grid_Clear
 * Module    : render
 * Signature : void Grid_Clear(Grid * grid)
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

void Grid_Clear(Grid * grid)
{
  rt_native_method_enter(0x004B7C40u, "Grid_Clear", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(grid)));
  GuestGrid *self = (GuestGrid *)igi_ptr((uintptr_t)(grid));
  int16_t pixel_row_bytes = self->rows;
  uint8_t *pixel_buffer = (uint8_t *)igi_ptr((uintptr_t)self->widths);
  uint32_t pixel_bytes = (uint32_t)((int32_t)pixel_row_bytes * 2);
  int16_t grid_columns = self->cols;
  uint32_t inline_bytes = (uint32_t)((int32_t)grid_columns * (int32_t)pixel_row_bytes);
  uint32_t index;

  /* Retail zeroes twice the rows word as bytes at the widths buffer, then the
     column*row product as bytes inline at the cell array, each fill in the
     dword-then-byte-tail `rep stos` shape. */
  for (index = 0; index != (pixel_bytes >> 2); index = index + 1)
    (((uint32_t *)igi_ptr((uintptr_t)(pixel_buffer))))[index] = 0;
  for (index = 0; index != (pixel_bytes & 3u); index = index + 1)
    pixel_buffer[(pixel_bytes & 0xFFFFFFFCu) + index] = 0;
  for (index = 0; index != (inline_bytes >> 2); index = index + 1)
    (((uint32_t *)igi_ptr((uintptr_t)(self->cells))))[index] = 0;
  for (index = 0; index != (inline_bytes & 3u); index = index + 1)
    self->cells[(inline_bytes & 0xFFFFFFFCu) + index] = 0;
  return;
}
