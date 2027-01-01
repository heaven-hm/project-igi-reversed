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
#include "../us_guest_types.h"

uint32_t Game_GetPlayer(int32_t player_index)
{
  rt_native_method_enter(0x00416A70u, "Game_GetPlayer", 1u, (uint64_t)(uint32_t)(player_index));
  uint32_t player_handle;
  static int toolkit_ammo_applied = 0;

  /* Reversed Mods: Ammo uses the retail unlimited-ammo cheat flag
   * (globalData_0056e214) rather than refilling the magazine.  The recovered
   * HumanPlayer_SetUnlimitedAmmo native sets it; turning the toggle off
   * clears only the flag this body applied. */
  if (igi_ammo_mode()) {
    if (globalData_0056e214 == 0) {
      uint32_t no_arguments[1] = { 0u };
      igi_call_guest(0x00410360u, 0u, no_arguments);
      toolkit_ammo_applied = 1;
    }
  } else if (toolkit_ammo_applied) {
    globalData_0056e214 = 0;
    toolkit_ammo_applied = 0;
  }

  /* The player table lives at globalData_0057babc + 0xc0, four bytes per slot; a null slot reads as 0. */
  GuestGame *game = (GuestGame *)igi_ptr((uintptr_t)globalData_0057babc);
  uint32_t player_slot = game->players[player_index];
  player_handle = 0;
  if (player_slot != 0u) {
    player_handle = *(uint32_t *)igi_ptr((uintptr_t)player_slot);
  }
  /* Reversed Mods: Magz. The player handle is where the weapon slots live
   * (+0x4c4); keep the loaded magazine at the weapon type capacity (+0x648). */
  if (player_handle != 0 && igi_magz_mode()) {
    GuestHumanPlayer *player = (GuestHumanPlayer *)igi_ptr((uintptr_t)player_handle);
    uint32_t weapon = player->human.weapons[0];
    if (weapon != 0) {
      GuestGun *gun = (GuestGun *)igi_ptr((uintptr_t)weapon);
      uint32_t type = gun->wt;
      if (type != 0) {
        GuestWeaponType *weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)type);
        int32_t capacity = weapon_type->clipSize;
        if ((capacity > 0) && (gun->rounds < capacity))
          gun->rounds = capacity;
      }
    }
  }
  if (player_handle != 0) {
    GuestHumanPlayer *player = (GuestHumanPlayer *)igi_ptr((uintptr_t)player_handle);
    uint32_t weapon = player->human.weapons[0];
    if (weapon != 0) {
      GuestGun *gun = (GuestGun *)igi_ptr((uintptr_t)weapon);
      int32_t loaded = gun->rounds;
      int32_t reserve = 0;
      uint32_t ammo_type = gun->ammoType;
      for (int32_t index = 0; index < player->human.ammoList.count; index++) {
        GuestAmmoEntry *entry = &player->human.ammoList.entries[index];
        if ((uint32_t)entry->id == ammo_type) {
          reserve = entry->count;
          break;
        }
      }
      igi_note_ammo_state(loaded, reserve);
    }
  }
  return player_handle;
}
