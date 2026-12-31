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

void HumanPlayer_UpdateWeaponInput(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x00410700u, "HumanPlayer_UpdateWeaponInput", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  int32_t stateMachine = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayerStateMachine)))));
  int32_t human = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayer)))));
  uint32_t uintValue1;
  uint32_t uintValue2;

  /* Reversed Mods: Add Weapon.  Go through the recovered WeaponGunPickup path
   * so the gun has the same model/material setup as a real pickup, then queue
   * the normal weapon-switch state instead of replacing slot 0 mid-update. */
  {
    int weapon_id = 0, weapon_amount = 0;
    if (igi_weapon_take(&weapon_id, &weapon_amount) && WeaponType_Find(weapon_id) != 0) {
      uint32_t pickup_message = scratch_alloc(8u, 4u);
      *((uint32_t *)igi_ptr((uintptr_t)pickup_message)) = (uint32_t)weapon_id;
      *((uint32_t *)igi_ptr((uintptr_t)(pickup_message + 4u))) = (uint32_t)weapon_amount;
      uint32_t pickup_arguments[2] = { (uint32_t)human, pickup_message };
      igi_call_guest(0x0045FFC0u, 2u, pickup_arguments);
      uint32_t find_arguments[2] = { (uint32_t)human, (uint32_t)weapon_id };
      uint32_t weapon = igi_call_guest(0x00413CC0u, 2u, find_arguments);
      int loaded = 0, reserve = 0;
      if (weapon != 0) {
        uint32_t ammo_type = *((uint32_t *)igi_ptr((uintptr_t)(weapon + 300)));
        uint32_t ammo_list = (uint32_t)(human + 0x340);
        uint32_t ammo_count = *((uint32_t *)igi_ptr((uintptr_t)ammo_list));
        int ammo_entry_found = 0;
        for (uint32_t index = 0; index < ammo_count; index++) {
          uint32_t entry = ammo_list + 4u + index * 12u;
          if (*((uint32_t *)igi_ptr((uintptr_t)entry)) == ammo_type) {
            *((uint32_t *)igi_ptr((uintptr_t)(entry + 4u))) = (uint32_t)weapon_amount;
            ammo_entry_found = 1;
            break;
          }
        }
        if (!ammo_entry_found) {
          uint32_t ammo_arguments[3] = { ammo_list, ammo_type, (uint32_t)weapon_amount };
          igi_call_guest(0x0047CE00u, 3u, ammo_arguments);
        }
        *((int32_t *)igi_ptr((uintptr_t)(human + 0xd4c))) = weapon_id;
        loaded = (int)*((uint32_t *)igi_ptr((uintptr_t)(weapon + 0x144)));
        reserve = 0;
        ammo_count = *((uint32_t *)igi_ptr((uintptr_t)ammo_list));
        for (uint32_t index = 0; index < ammo_count; index++) {
          uint32_t entry = ammo_list + 4u + index * 12u;
          if (*((uint32_t *)igi_ptr((uintptr_t)entry)) == ammo_type) {
            reserve = (int)*((uint32_t *)igi_ptr((uintptr_t)(entry + 4u)));
            break;
          }
        }
      }
      igi_note_weapon_applied(weapon_id, weapon_amount, weapon != 0);
      igi_note_weapon_ammo(weapon_id, loaded, reserve);
    }
  }
  /* Reversed Mods: Magz keeps the loaded magazine at capacity in the active
   * per-frame player weapon body, so firing never runs the clip dry. */
  if (igi_magz_mode()) {
    uint32_t weapon = *((uint32_t *)igi_ptr((uintptr_t)(human + 0x4c4)));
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

  uintValue1 = *((uint32_t *)igi_ptr((uintptr_t)((*((int32_t *)igi_ptr((uintptr_t)((*((int32_t *)igi_ptr((uintptr_t)((human + 0x4ec)))) + 0x70)))) + 4))));
  uintValue2 = *((uint32_t *)igi_ptr((uintptr_t)((stateMachine + 8)))) & 0xfff7001c;
  if ((uintValue1 & 0x100) != 0) {
    uintValue2 = uintValue2 | 1;
  }
  if ((uintValue1 & 0x10000) != 0) {
    uintValue2 = uintValue2 | 2;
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
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x1e0))))) != 0.0) {
    uintValue2 = uintValue2 | 0x8000;
  }
  if (igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)((human + 0x204))))) != 0.0) {
    uintValue2 = uintValue2 | 0x80000;
  }
  *((uint32_t *)igi_ptr((uintptr_t)((stateMachine + 8)))) = uintValue2;
  return;

}
