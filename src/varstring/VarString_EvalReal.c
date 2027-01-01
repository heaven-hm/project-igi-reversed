/*
 * Project I.G.I. (2000) - decompiled function 004F16E0
 *
 * Name      : VarString_EvalReal
 * Module    : varstring
 * Signature : long double VarString_EvalReal(VarString * varString, Task * task2)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "varstring.h"
#include "../us_guest_types.h"

long double VarString_EvalReal(VarString * varString, Task * task2)
{
  uint32_t task = (uint32_t)igi_guest_addr((const void *)(task2));
  GuestVarString *self = (GuestVarString *)igi_ptr((uintptr_t)(varString));
  long double floatValue1;

  if (self->expanded != 0) {
    VarString_CheckRefs(varString);
    if (self->expanded != 0) goto label_004f171d;
  }
  VarString_Bind(varString, task2);
label_004f171d:
  if (self->expr == 0) {
    return (long double)((long double)0.0);
  }
  floatValue1 = (long double)Expr_EvalReal((Expr *)igi_ptr((uintptr_t)self->expr));
  return (long double)(floatValue1);

}
