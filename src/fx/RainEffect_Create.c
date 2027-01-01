/*
 * Project I.G.I. (2000) - decompiled function 00436950
 *
 * Name      : RainEffect_Create
 * Module    : fx
 * Signature : void RainEffect_Create(RainEffect * rainEffect)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

void RainEffect_Create(RainEffect * rainEffect)
{
  rt_native_method_enter(0x00436950u, "RainEffect_Create", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rainEffect)));
  GuestRainEffect *self = (GuestRainEffect *)igi_ptr((uintptr_t)(rainEffect));
  /* Reversed Mods: Weather toggle.  A new effect defaults to the selected
   * precipitation (Is Rain 1 = rain, 0 = snow); the retail default is rain. */
  int32_t weather_mode = igi_weather_mode();
  self->rain = 0;
  self->isRain = (uint8_t)(weather_mode != 2);
  self->extentX = igi_bits_float(0x42480000u);
  self->extentY = igi_bits_float(0x41a00000u);
  self->alpha = igi_bits_float(0x3ea00000u);
  self->alphaApplied = igi_bits_float(0x3ea00000u);
  VarString_Init(((void *)igi_ptr((uintptr_t)((VarString *)&self->condition))));
  return;

}
