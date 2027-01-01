/*
 * Project I.G.I. (2000) - decompiled function 004798C0
 *
 * Name      : Gun_Reload
 * Module    : weapon
 * Signature : uint32_t Gun_Reload(int32_t param1, char * param2)
 * Evidence  : CFG gate PASS, structural score 0.5, confidence 5/6
 * Naming    : catalog (catalog-only)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

uint32_t Gun_Reload(int32_t param1, char * param2)
{
  uint32_t event;
  int32_t find;
  int32_t ammo_needed;

  int32_t gun_address = param1;
  GuestGun *gun = (GuestGun *)igi_ptr((uintptr_t)gun_address);
  if (*param2 != '\0') {
    gun->rounds = ((GuestWeaponType *)igi_ptr((uintptr_t)gun->wt))->clipSize;
    return 0;
  }
  find = (int32_t)gun->object.task.parent;
  event = AmmoList_GetEvent();
  if ((CodePointer *)(&globalData_00a96ae0)[(event & 0xff) * 0x180 + (uint32_t)((GuestTask *)igi_ptr((uintptr_t)find))->type] !=
      (CodePointer *)0x0) {
    (*(CodePointer *)(&globalData_00a96ae0)[(event & 0xff) * 0x180 + (uint32_t)((GuestTask *)igi_ptr((uintptr_t)find))->type])
              (find,&param1);
  }
  uint32_t ammo_entry_address = (uint32_t)(uintptr_t)AmmoList_Find((AmmoList *)(uintptr_t)(param1), (int)((GuestAmmoType *)igi_ptr((uintptr_t)gun->ammoType))->id);
  if (ammo_entry_address != 0) {
    GuestAmmoEntry *ammo_entry = (GuestAmmoEntry *)igi_ptr((uintptr_t)ammo_entry_address);
    GuestWeaponType *weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)gun->wt);
    ammo_needed = weapon_type->clipSize - gun->rounds;
    /* Reversed Mods: Magz Unlimited refills the magazine to its full capacity
     * without drawing reserve ammo, even when the reserve is empty. */
    if (igi_magz_mode()) {
      if (ammo_needed != 0)
        gun->rounds = gun->rounds + ammo_needed;
      return 0;
    }
    if ((ammo_entry->count != 0) && ammo_needed != 0) {
      if (ammo_needed <= ammo_entry->count) {
        if (!igi_ammo_mode())
          ammo_entry->count = ammo_entry->count - ammo_needed;
        gun->rounds = gun->rounds + ammo_needed;
        return 0;
      }
      gun->rounds = gun->rounds + ammo_entry->count;
      if (!igi_ammo_mode())
        ammo_entry->count = 0;
    }
  }
  return 0;
}
