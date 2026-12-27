/*
 * Project I.G.I. (2000) - decompiled function 0045D360
 *
 * Name      : Soldier_EnsureWeapon
 * Module    : human
 * Signature : void Soldier_EnsureWeapon(Human * human2)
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

void Soldier_EnsureWeapon(Human * human2)
{
  rt_native_method_enter(0x0045D360u, "Soldier_EnsureWeapon", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human2)));
  /* Retail reads the equipped weapon at human+0x4c4 and, when the slot is empty, walks
   * every weapon id (1..WeaponType_GetMaxId(), wrapping to 0) looking for a weapon in the
   * human's task list (0x00413CC0) and equipping the first one it finds (0x004F2070).
   * Task_FindWeapon and WeaponSlots_Set are not active natives, so the recovered bodies
   * for them are guest-translation shapes, not callable C: the calls go through the guest
   * dispatch. */
  rt_native_method_enter(0x0045D360u, "Soldier_EnsureWeapon", 1u, (uint64_t)(uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2))))));
  int32_t human = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2)))));
  int32_t slots = human + 0x4c4;
  uint32_t arguments[3];
  int32_t remaining;
  int32_t weapon_id = 0;
  uint32_t weapon;

  if (WeaponSlots_Get((Task **)igi_ptr((uintptr_t)(slots)), 0) != 0) {
    return;
  }
  remaining = WeaponType_GetMaxId() + 1;
  while (remaining != 0) {
    weapon_id = weapon_id + 1;
    if (remaining <= weapon_id) {
      weapon_id = 0;
    }
    arguments[0] = (uint32_t)human;
    arguments[1] = (uint32_t)weapon_id;
    weapon = igi_call_guest(igi_guest_function("Task_FindWeapon"), 2u, arguments);
    if (weapon != 0) {
      arguments[0] = (uint32_t)slots;
      arguments[1] = 0u;
      arguments[2] = weapon;
      (void)igi_call_guest(igi_guest_function("WeaponSlots_Set"), 3u, arguments);
    }
    remaining = remaining - 1;
  }
  return;
}
