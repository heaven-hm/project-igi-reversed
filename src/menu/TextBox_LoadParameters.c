/*
 * Project I.G.I. (2000) - decompiled function 0041AE20
 *
 * Name      : TextBox_LoadParameters
 * Module    : menu
 * Signature : uint32_t TextBox_LoadParameters(int32_t param1)
 * Evidence  : CFG gate PASS, structural score 0.667, confidence 5/6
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

uint32_t TextBox_LoadParameters(int32_t param1)
{
  GuestTextBox *self = (GuestTextBox *)igi_ptr((uintptr_t)(param1));
  char expr;
  int32_t index;
  uint32_t type;
  long double floatValue5;
  int32_t stackInt_8;

  expr = VarString_HasExpr((VarString *)&self->valueExpr);
  if (expr != '\0') {
    floatValue5 = (long double)VarString_EvalReal((VarString *)&self->valueExpr, (Task *)(uintptr_t)(param1));
    stackInt_8 = (int32_t)(int64_t)ROUND(floatValue5);
    index = 0;
    if (0 < self->count) {
      GuestTextBoxItem *item = (GuestTextBoxItem *)self->items;
      do {
        if (stackInt_8 == item->value) {
          self->selected = index;
          break;
        }
        index = index + 1;
        item = item + 1;
      } while (index < self->count);
    }
  }
  type = MenuWindow_GetType();
  (**(CodePointer **)(&globalData_00a970e0 + (type & 0xffff) * 4))(param1);
  return 0;
}
