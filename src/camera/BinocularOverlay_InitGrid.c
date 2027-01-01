/*
 * Project I.G.I. (2000) - decompiled function 00471280
 *
 * Name      : BinocularOverlay_InitGrid
 * Module    : camera
 * Signature : void BinocularOverlay_InitGrid(char * text, int intValue)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void BinocularOverlay_InitGrid(char * text, int intValue)
{
  rt_native_method_enter(0x00471280u, "BinocularOverlay_InitGrid", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(text)), (uint64_t)(uint32_t)(intValue));
  GuestBinocularGrid *grid = (GuestBinocularGrid *)igi_ptr((uintptr_t)(text));
  uint32_t *template = (uint32_t *)igi_ptr((uintptr_t)0x00534038u);
  int32_t row_index;
  int32_t word_index;

  for (row_index = 0; row_index < 0x40; row_index = row_index + 1) {
    for (word_index = 0; word_index < 0x0E; word_index = word_index + 1) {
      grid->cells[2][row_index][word_index] = template[word_index];
      grid->cells[1][row_index][word_index] = template[word_index];
      grid->cells[0][row_index][word_index] = template[word_index];
    }
  }
  grid->mode = intValue;
  return;
}
