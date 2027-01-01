/*
 * Project I.G.I. (2000) - decompiled function 004105C0
 *
 * Name      : HumanPlayer_UpdateBodyInput
 * Module    : human
 * Signature : void HumanPlayer_UpdateBodyInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

void HumanPlayer_UpdateBodyInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x004105C0u, "HumanPlayer_UpdateBodyInput", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  igi_apply_human_parameters();
  int32_t stateMachine = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayerStateMachine)))));
  int32_t human = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayer)))));
  static uint32_t recovery_human;
  static uint64_t recovery_x, recovery_y, recovery_z;
  static int recovery_fall_frames;
  static int recovery_settle_frames;
  static int recovery_valid;
  if (recovery_human != (uint32_t)human) {
    recovery_human = (uint32_t)human;
    recovery_valid = 0;
    recovery_fall_frames = 0;
    recovery_settle_frames = 0;
  }
  int32_t recovery_state = *((int32_t *)igi_ptr((uintptr_t)(human + 0x2fc)));
  uint64_t current_x = *((uint64_t *)igi_ptr((uintptr_t)(human + 0x20)));
  uint64_t current_y = *((uint64_t *)igi_ptr((uintptr_t)(human + 0x28)));
  uint64_t current_z = *((uint64_t *)igi_ptr((uintptr_t)(human + 0x30)));
  float vertical_velocity = igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)(human + 0x66c))));
  int far_from_safe = recovery_valid &&
      (igi_bits_double(current_x) > igi_bits_double(recovery_x) + 1000000.0 ||
       igi_bits_double(current_x) < igi_bits_double(recovery_x) - 1000000.0 ||
       igi_bits_double(current_y) > igi_bits_double(recovery_y) + 1000000.0 ||
       igi_bits_double(current_y) < igi_bits_double(recovery_y) - 1000000.0 ||
       igi_bits_double(current_z) > igi_bits_double(recovery_z) + 1000000.0 ||
       igi_bits_double(current_z) < igi_bits_double(recovery_z) - 1000000.0);
  int airborne = recovery_state == 0x1c || recovery_state == 0x1d || vertical_velocity < -100.0f;
  if (airborne) {
    if (recovery_valid) {
      recovery_fall_frames++;
      if (recovery_fall_frames > 180) {
        *((uint64_t *)igi_ptr((uintptr_t)(human + 0x20))) = recovery_x;
        *((uint64_t *)igi_ptr((uintptr_t)(human + 0x28))) = recovery_y;
        *((uint64_t *)igi_ptr((uintptr_t)(human + 0x30))) = recovery_z;
        *((uint32_t *)igi_ptr((uintptr_t)(human + 0x664))) = 0u;
        *((uint32_t *)igi_ptr((uintptr_t)(human + 0x668))) = 0u;
        *((uint32_t *)igi_ptr((uintptr_t)(human + 0x66c))) = 0u;
        recovery_fall_frames = 0;
      }
    }
  } else if (!far_from_safe) {
    recovery_x = current_x;
    recovery_y = current_y;
    recovery_z = current_z;
    recovery_valid = 1;
    recovery_fall_frames = 0;
    recovery_settle_frames = 0;
  } else {
    recovery_settle_frames++;
    if (recovery_settle_frames > 60) {
      recovery_x = current_x;
      recovery_y = current_y;
      recovery_z = current_z;
      recovery_valid = 1;
      recovery_settle_frames = 0;
    }
  }
  uint32_t uintValue1;
  uint32_t uintValue2;

  uintValue1 = *((uint32_t *)igi_ptr((uintptr_t)((*((int32_t *)igi_ptr((uintptr_t)((human + 0x70)))) + 4))));
  uintValue2 = *((uint32_t *)igi_ptr((uintptr_t)((stateMachine + 8)))) & 0xfff7001c;
  if ((uintValue1 & 0x100) != 0) {
    uintValue2 = uintValue2 | 1;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue2 = uintValue2 | 2;
  }
  if (*((char *)igi_ptr((uintptr_t)((human + 0xd45)))) == '\0') {
    uintValue2 = uintValue2 & 0xfffbffff;
  }
  else {
    uintValue2 = uintValue2 | 0x40000;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1b8))))) != 0.0) {
    uintValue2 = uintValue2 | 0x20;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1bc))))) != 0.0) {
    uintValue2 = uintValue2 | 0x40;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1c0))))) != 0.0) {
    uintValue2 = uintValue2 | 0x80;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1c4))))) != 0.0) {
    uintValue2 = ((uint32_t)(((uint64_t)((int16_t)(uintValue2 >> 0x10)) << 16) | ((uint64_t)(((uint16_t)(((uint64_t)(1) << 8) | ((uint64_t)((char)uintValue2) & 0xFFULL)))) & 0xFFFFULL)));
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1c8))))) != 0.0) {
    uintValue2 = uintValue2 | 0x200;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1cc))))) != 0.0) {
    uintValue2 = uintValue2 | 0x400;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1d0))))) != 0.0) {
    uintValue2 = uintValue2 | 0x800;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1d4))))) != 0.0) {
    uintValue2 = uintValue2 | 0x1000;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1d8))))) != 0.0) {
    uintValue2 = uintValue2 | 0x2000;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1dc))))) != 0.0) {
    uintValue2 = uintValue2 | 0x4000;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x204))))) != 0.0) {
    uintValue2 = uintValue2 | 0x80000;
  }
  *((uint32_t *)igi_ptr((uintptr_t)((stateMachine + 8)))) = uintValue2;
  return;

}
