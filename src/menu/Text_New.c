/*
 * Project I.G.I. (2000) - decompiled function 004B6EC0
 *
 * Name      : Text_New
 * Module    : menu
 * Signature : Text * Text_New(Sprite * sprite, float floatValue, float floatValue2, const char * str)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

Text * Text_New(Sprite * sprite, float floatValue, float floatValue2, const char * str)
{
  uint32_t coordX = (uint32_t)(floatValue);
  uint32_t coordY = (uint32_t)(floatValue2);
  GuestText *self;
  uint32_t uintValue2;

  self = (GuestText *)igi_ptr((uintptr_t)(Mem_Alloc(0x28,4)));
  memset(self, 0, sizeof *self);
  uintValue2 = (uint32_t)(uintptr_t)Grid_New((int)(0x100), (int)(1), sprite);
  self->grid = uintValue2;
  self->color[0] = 0x43000000;
  self->color[1] = 0x43000000;
  self->color[2] = 0x43000000;
  self->unk20 = 0;
  self->flags = 0;
  self->alpha = 0x3f800000;
  self->x = coordX;
  self->y = coordY;
  Text_SetString((Text *)self, (const char *)igi_ptr((uintptr_t)str));
  return (Text *)self;

}
