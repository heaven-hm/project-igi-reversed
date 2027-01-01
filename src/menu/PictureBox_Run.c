/*
 * Project I.G.I. (2000) - decompiled function 0041B590
 *
 * Name      : PictureBox_Run
 * Module    : menu
 * Signature : void PictureBox_Run(PictureBox * pictureBox)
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

void PictureBox_Run(PictureBox * pictureBox)
{
  GuestPictureBox *self = (GuestPictureBox *)igi_ptr((uintptr_t)(pictureBox));
  int32_t progressBar = (int32_t)igi_guest_addr((const void *)(pictureBox));
  char expr;
  int32_t index;
  long double floatValue4;
  int32_t stackInt_8;

  expr = VarString_HasExpr((VarString *)&self->valueExpr);
  if (expr != '\0') {
    floatValue4 = (long double)VarString_EvalReal((VarString *)&self->valueExpr, (Task *)(uintptr_t)(progressBar));
    stackInt_8 = (int32_t)(int64_t)ROUND(floatValue4);
    index = 0;
    if (0 < self->count) {
      GuestPictureBoxItem *item = &self->items[0];
      while (stackInt_8 != item->value) {
        index = index + 1;
        item = item + 1;
        if (self->count <= index) {
          return;
        }
      }
      self->selected = index;
    }
  }
  return;

}
