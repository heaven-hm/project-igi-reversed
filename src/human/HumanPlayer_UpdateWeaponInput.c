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
  /* Reversed Mods sandbox: the weapons module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_WEAPONS))
    return;
  rt_native_method_enter(0x00410700u, "HumanPlayer_UpdateWeaponInput", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  uint32_t uintValue1;
  uint32_t uintValue2;

  /* Reversed Mods: Add Weapon.  Go through the recovered WeaponGunPickup path
   * so the gun has the same model/material setup as a real pickup, then queue
   * the normal weapon-switch state instead of replacing slot 0 mid-update. */
  {
    int weapon_id = 0, weapon_amount = 0;
    if (igi_weapon_take(&weapon_id, &weapon_amount) && WeaponType_Find(weapon_id) != 0) {
      uint32_t pickup_message_address = scratch_alloc(8u, 4u);
      GuestWeaponGrantArg *pickup_message = (GuestWeaponGrantArg *)igi_ptr((uintptr_t)pickup_message_address);
      pickup_message->weaponId = weapon_id;
      pickup_message->amount = weapon_amount;
      uint32_t pickup_arguments[2] = { (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(humanPlayer)))), pickup_message_address };
      igi_call_guest(0x0045FFC0u, 2u, pickup_arguments);
      uint32_t find_arguments[2] = { (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(humanPlayer)))), (uint32_t)weapon_id };
      uint32_t weapon = igi_call_guest(0x00413CC0u, 2u, find_arguments);
      int loaded = 0, reserve = 0;
      if (weapon != 0) {
        GuestGun *picked_weapon = (GuestGun *)igi_ptr((uintptr_t)weapon);
        uint32_t ammo_type = picked_weapon->ammoType;
        uint32_t ammo_list = (uint32_t)igi_guest_addr(&self->human.ammoList);
        int ammo_entry_found = 0;
        for (uint32_t index = 0; index < (uint32_t)self->human.ammoList.count; index++) {
          GuestAmmoEntry *entry = &self->human.ammoList.entries[index];
          if ((uint32_t)entry->id == ammo_type) {
            entry->count = weapon_amount;
            ammo_entry_found = 1;
            break;
          }
        }
        if (!ammo_entry_found) {
          uint32_t ammo_arguments[3] = { ammo_list, ammo_type, (uint32_t)weapon_amount };
          igi_call_guest(0x0047CE00u, 3u, ammo_arguments);
        }
        self->nextWeapon = weapon_id;
        loaded = picked_weapon->rounds;
        reserve = 0;
        for (uint32_t index = 0; index < (uint32_t)self->human.ammoList.count; index++) {
          GuestAmmoEntry *entry = &self->human.ammoList.entries[index];
          if ((uint32_t)entry->id == ammo_type) {
            reserve = entry->count;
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
    uint32_t weapon = self->human.weapons[0];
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
