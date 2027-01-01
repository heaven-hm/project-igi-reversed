/*
 * Project I.G.I. (2000) - decompiled function 004494D0
 *
 * Name      : Siren_Run
 * Module    : world
 * Signature : void Siren_Run(Siren * siren)
 * Evidence  : CFG gate PASS, structural score 0.75, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Siren_Run(Siren * siren)
{
  int32_t text = (int32_t)igi_guest_addr((const void *)(siren));
  uint32_t type;
  uint32_t uintValue2;
  long double floatValue3;
  char stackChar_8;
  GuestSiren *self = (GuestSiren *)igi_ptr((uintptr_t)(siren));

  type = ExplodeObject_GetType();
  (**(CodePointer **)(&globalData_00a970e0 + (type & 0xffff) * 4))(text);
  self->isLastOn = self->isOn;
  floatValue3 = (long double)VarString_EvalReal((VarString *)(uintptr_t)(self->condition), (Task *)(uintptr_t)(text));
  stackChar_8 = (char)(int64_t)ROUND(floatValue3);
  self->isOn = stackChar_8;
  if (((stackChar_8 == '\0') && (self->isActive == '\0')) && (self->onSound != 0)
     ) {
    Sound_Stop(self->onSound);
    self->onSound = 0;
  }
  if (self->isOn == '\0') {
    if ((self->isActive != '\0') && (self->offSound != 0)) {
      Sound_Stop(self->offSound);
      self->offSound = 0;
    }
    if (self->isOn == '\0') {
      return;
    }
  }
  if ((self->isActive == '\0') && (self->onSound == 0)) {
    uintValue2 = Sound_Play(text,text + 0x238);
    self->onSound = uintValue2;
  }
  if ((self->isOn != '\0') && (self->isActive != '\0')) {
    if (self->onSound != 0) {
      Sound_Stop(self->onSound);
      self->onSound = 0;
    }
    if (self->offSound == 0) {
      uintValue2 = Sound_Play(text,text + 600);
      self->offSound = uintValue2;
    }
  }
  return;

}
