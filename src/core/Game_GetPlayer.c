/*
 * Project I.G.I. (2000) - decompiled function 00416A70
 *
 * Name      : Game_GetPlayer
 * Module    : core
 * Signature : uint32_t Game_GetPlayer(int32_t index)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

uint32_t Game_GetPlayer(int32_t player_index)
{
  rt_native_method_enter(0x00416A70u, "Game_GetPlayer", 1u, (uint64_t)(uint32_t)(player_index));
  uint32_t * player_slot;
  uint32_t player_handle;

  /* The player table lives at globalData_0057babc + 0xc0, four bytes per slot; a null slot reads as 0. */
  player_slot = (uint32_t *)igi_ptr((uintptr_t)(*((uint32_t *)igi_ptr((uintptr_t)((globalData_0057babc + 0xc0 + player_index * 4))))));
  player_handle = 0;
  if (player_slot != (uint32_t *)0x0) {
    player_handle = *player_slot;
  }
  /* Reversed Mods: Ammo and Magz.  The player handle is where the weapon
   * slots live (+0x4c4); keep the loaded magazine at the capacity carried by
   * the weapon type (+0x648), because the guest fire handler still spends it. */
  if (player_handle != 0 && (igi_magz_unlimited() || igi_unlimited_ammo())) {
    uint32_t weapon = *((uint32_t *)igi_ptr((uintptr_t)(player_handle + 0x4c4)));
    if (weapon != 0) {
      int32_t type = *((int32_t *)igi_ptr((uintptr_t)(weapon + 0x128)));
      if (type != 0) {
        int32_t capacity = *((int32_t *)igi_ptr((uintptr_t)(type + 0x648)));
        int32_t magazine = *((int32_t *)igi_ptr((uintptr_t)(weapon + 0x144)));
        if ((capacity > 0) && (magazine < capacity))
          *((int32_t *)igi_ptr((uintptr_t)(weapon + 0x144))) = capacity;
      }
    }
  }
  return player_handle;
}
