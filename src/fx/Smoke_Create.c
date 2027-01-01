/*
 * Project I.G.I. (2000) - decompiled function 00437B90
 *
 * Name      : Smoke_Create
 * Module    : fx
 * Signature : void Smoke_Create(Smoke * smoke)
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

void Smoke_Create(Smoke * smoke)
{
  rt_native_method_enter(0x00437B90u, "Smoke_Create", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(smoke)));
  GuestSmoke *self = (GuestSmoke *)igi_ptr((uintptr_t)smoke);
  self->position = (GuestVec3d){0.0, 0.0, 0.0};
  self->origin = (GuestVec3d){0.0, 0.0, 0.0};
  self->field98 = 0;
  self->registered = 0;
  self->fieldf4 = 0;
  self->field7c = 0;
  self->field80 = 0;
  self->field88 = igi_bits_float(0x40900000u);
  self->field8c = igi_bits_float(0x40c00000u);
  self->field90 = igi_bits_float(0x3f490fdbu);
  self->field9c = igi_bits_float(0x403e0000u);
  self->fielda0 = 0.0f;
  self->fieldf8 = 100;
  self->field100 = igi_bits_float(0x3f800000u);
  self->fieldfc = igi_bits_float(0x3f000000u);
  self->field104 = igi_bits_float(0x40000000u);
  self->field108 = igi_bits_float(0x40000000u);
  self->field10c = igi_bits_float(0x40000000u);
  self->field110 = 0.0f;
  self->field114 = igi_bits_float(0x402aaaabu);
  self->field84 = igi_bits_float(0x3f000000u);
  self->field118 = 3;
  self->field11c = 0;
  self->field120 = 0;
  self->field124 = igi_bits_float(0x3f800000u);
  self->field128 = igi_bits_float(0x3f800000u);
  self->field170 = 0;
  self->field171 = 0;
  VarString_Init(((VarString *)&self->condition));
  Random_Init(((Random *)igi_ptr((uintptr_t)((&globalData_0057bde8)))));
  return;

}
