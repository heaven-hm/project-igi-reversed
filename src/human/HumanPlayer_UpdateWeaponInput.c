/*
 * Project I.G.I. (2000) - decompiled function 00410700
 *
 * Name      : HumanPlayer_UpdateWeaponInput
 * Module    : human
 * Signature : void HumanPlayer_UpdateWeaponInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanPlayer_UpdateWeaponInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x00410700u, "HumanPlayer_UpdateWeaponInput", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  uint32_t uintValue1;
  uint32_t uintValue2;

  GuestHumanView *view = (GuestHumanView *)igi_ptr((uintptr_t)self->human.view);
  GuestHumanMotion *motion = (GuestHumanMotion *)igi_ptr((uintptr_t)view->motion);
  uintValue1 = motion->flags;
  uintValue2 = stateMachine->input & 0xfff7001c;
  if ((uintValue1 & 0x100) != 0) {
    uintValue2 = uintValue2 | 1;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue2 = uintValue2 | 2;
  }
  if (self->human.input[2] != 0.0) {
    uintValue2 = uintValue2 | 0x20;
  }
  if (self->human.input[3] != 0.0) {
    uintValue2 = uintValue2 | 0x40;
  }
  if (self->human.input[4] != 0.0) {
    uintValue2 = uintValue2 | 0x80;
  }
  if (self->human.input[5] != 0.0) {
    uintValue2 = ((uint32_t)(((uint64_t)((int16_t)(uintValue2 >> 0x10)) << 16) | ((uint64_t)(((uint16_t)(((uint64_t)(1) << 8) | ((uint64_t)((char)uintValue2) & 0xFFULL)))) & 0xFFFFULL)));
  }
  if (self->human.input[6] != 0.0) {
    uintValue2 = uintValue2 | 0x200;
  }
  if (self->human.input[7] != 0.0) {
    uintValue2 = uintValue2 | 0x400;
  }
  if (self->human.input[8] != 0.0) {
    uintValue2 = uintValue2 | 0x800;
  }
  if (self->human.input[9] != 0.0) {
    uintValue2 = uintValue2 | 0x1000;
  }
  if (self->human.input[10] != 0.0) {
    uintValue2 = uintValue2 | 0x2000;
  }
  if (self->human.input[11] != 0.0) {
    uintValue2 = uintValue2 | 0x4000;
  }
  if (self->human.input[12] != 0.0) {
    uintValue2 = uintValue2 | 0x8000;
  }
  if (self->human.input[21] != 0.0) {
    uintValue2 = uintValue2 | 0x80000;
  }
  stateMachine->input = uintValue2;
  return;

}
