/*
 * Project I.G.I. (2000) - decompiled function 004113C0
 *
 * Name      : HumanPlayer_UpdateFenceTimer
 * Module    : human
 * Signature : void HumanPlayer_UpdateFenceTimer(HumanPlayer * human)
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

void HumanPlayer_UpdateFenceTimer(HumanPlayer * human)
{
  rt_native_method_enter(0x004113C0u, "HumanPlayer_UpdateFenceTimer", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human)));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  if (self->fenceTimer != 0) {
    self->fenceTimer = self->fenceTimer - 1;
  }
  /* Reversed Mods: teleport.  HumanPlayer_Update runs this native every frame
   * with the local player's pointer, so the armed target is written into the
   * player's position vector (+0x20, three doubles in 1/4096 world units).
   * The jump/fall state (0x2fc == 0x1c) leaves the target armed until grounded. */
  uint32_t human_address = (uint32_t)igi_guest_addr(igi_ptr((uintptr_t)human));
  int32_t player_state = *(int32_t *)igi_ptr((uintptr_t)(human_address + 0x2fc));
  uint64_t teleport_x, teleport_y, teleport_z;
  if (player_state != 0x1c &&
      igi_teleport_take_scaled_bits(&teleport_x, &teleport_y, &teleport_z)) {
    *(uint64_t *)igi_ptr((uintptr_t)(human_address + 0x20)) = teleport_x;
    *(uint64_t *)igi_ptr((uintptr_t)(human_address + 0x28)) = teleport_y;
    *(uint64_t *)igi_ptr((uintptr_t)(human_address + 0x30)) = teleport_z;
    igi_note_teleport_scaled_bits(teleport_x, teleport_y, teleport_z);
  }
  /* Reversed Mods (advanced edition): apply any armed LevelFlow mission
   * clock / world hour change.  The helper is a no-op in the basic build. */
  igi_world_clock_tick();
  return;

}
