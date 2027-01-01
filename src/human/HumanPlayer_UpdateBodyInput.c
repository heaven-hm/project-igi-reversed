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
#include "../us_guest_types.h"

void HumanPlayer_UpdateBodyInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  /* Reversed Mods sandbox: the human switch runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_HUMAN))
    return;
  rt_native_method_enter(0x004105C0u, "HumanPlayer_UpdateBodyInput", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  igi_apply_human_parameters();
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  static uint32_t recovery_human;
  static __typeof__(0.0) recovery_x, recovery_y, recovery_z;
  static int recovery_fall_frames;
  static int recovery_settle_frames;
  static int recovery_valid;
  if (recovery_human != (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(humanPlayer))))) {
    recovery_human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(humanPlayer))));
    recovery_valid = 0;
    recovery_fall_frames = 0;
    recovery_settle_frames = 0;
  }
  int32_t recovery_state = self->human.state;
  __typeof__(0.0) current_x = self->human.pos.x;
  __typeof__(0.0) current_y = self->human.pos.y;
  __typeof__(0.0) current_z = self->human.pos.z;
  __typeof__(0.0f) vertical_velocity = self->human.vel[2];
  int far_from_safe = recovery_valid &&
      (current_x > recovery_x + 1000000.0 || current_x < recovery_x - 1000000.0 ||
       current_y > recovery_y + 1000000.0 || current_y < recovery_y - 1000000.0 ||
       current_z > recovery_z + 1000000.0 || current_z < recovery_z - 1000000.0);
  int airborne = recovery_state == 0x1c || recovery_state == 0x1d || vertical_velocity < -100.0f;
  if (airborne) {
    if (recovery_valid) {
      recovery_fall_frames++;
      if (recovery_fall_frames > 90) {
        self->human.pos.x = recovery_x;
        self->human.pos.y = recovery_y;
        self->human.pos.z = recovery_z;
        self->human.vel[0] = 0.0f;
        self->human.vel[1] = 0.0f;
        self->human.vel[2] = 0.0f;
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

  uintValue1 = ((GuestHumanMotion *)igi_ptr((uintptr_t)self->human.motion))->flags;
  uintValue2 = stateMachine->input & 0xfff7001c;
  if ((uintValue1 & 0x100) != 0) {
    uintValue2 = uintValue2 | 1;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue2 = uintValue2 | 2;
  }
  if (self->weaponToggle == '\0') {
    uintValue2 = uintValue2 & 0xfffbffff;
  }
  else {
    uintValue2 = uintValue2 | 0x40000;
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
  if (self->human.input[21] != 0.0) {
    uintValue2 = uintValue2 | 0x80000;
  }
  stateMachine->input = uintValue2;
  return;

}
