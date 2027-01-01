/*
 * Project I.G.I. (2000) - decompiled function 004438E0
 *
 * Name      : Terminal_Run
 * Module    : terminal
 * Signature : void Terminal_Run(Terminal * terminal_object)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "terminal.h"

void Terminal_Run(Terminal * terminal_object)
{
  int32_t terminal_address = (int32_t)igi_guest_addr((const void *)(terminal_object));
  GuestTerminal * self = (GuestTerminal *)(uintptr_t)terminal_address;
  char has_expression;
  uint32_t object_type;
  long double expression_value;
  uint8_t rounded_value;

  object_type = ExplodeObject_GetType();
  (**(CodePointer **)(&globalData_00a970e0 + (object_type & 0xffff) * 4))(terminal_address);
  if (self->field248 == '\0') {
    has_expression = VarString_HasExpr((VarString *)(uintptr_t)(terminal_address + 0x250));
    if (has_expression != '\0') {
      expression_value = (long double)VarString_EvalReal((VarString *)(uintptr_t)(terminal_address + 0x250), (Task *)(uintptr_t)(terminal_address));
      rounded_value = (uint8_t)(int64_t)ROUND(expression_value);
      self->on = rounded_value;
    }
  }
  else {
    self->on = 0;
  }
  if (self->use_tick + 2 < *(int32_t *)(g_level_flow + 0x68)) {
    self->in_use = 0;
  }
  self->last_in_use = self->in_use;
  if (self->hack_tick + 2 < *(int32_t *)(g_level_flow + 0x68)) {
    self->hacked_tick = 0;
  }
  return;

}
