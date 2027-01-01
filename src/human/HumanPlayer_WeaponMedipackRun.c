/*
 * Project I.G.I. (2000) - decompiled function 0040FBE0
 *
 * Name      : HumanPlayer_WeaponMedipackRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponMedipackRun(HumanPlayerSM * state, HumanPlayer * human)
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

void HumanPlayer_WeaponMedipackRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x0040FBE0u, "HumanPlayer_WeaponMedipackRun", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  /* The medipack heals by subtracting max damage times the weapon's heal factor
   * from the damage accumulator, stores the result before clamping it to
   * [0, max], then stores (60 / rate) * 30 rounded to an integer by the guest x87 rounding mode as cooldown ticks.  Retail
   * performs the arithmetic on the x87 stack; the C11 body uses bit-exact
   * float values so the comparisons and stores match the original instructions. */
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));
  uint32_t view = self->human.view;
  uint32_t slots = (uint32_t)igi_guest_addr(&self->human.weapons);
  uint32_t weapon = (uint32_t)WeaponSlots_Get((Task **)igi_ptr((uintptr_t)slots), 0);
  GuestWeaponType *weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)Weapon_GetType((void *)igi_ptr((uintptr_t)weapon)));

  if (igi_x87_equal((__typeof__(0.0))self->human.input[6], 0.0)) {
    uint32_t wait_weapon = (uint32_t)WeaponSlots_Get((Task **)igi_ptr((uintptr_t)slots), 0);
    GuestWeaponType *wait_type = (GuestWeaponType *)igi_ptr((uintptr_t)Weapon_GetType((void *)igi_ptr((uintptr_t)wait_weapon)));
    uint32_t anim_id = (uint32_t)wait_type->anim[4];
    uint32_t anim_arguments[5] = { view + 0x68u, 0u, anim_id, 0u, 0u };
    (void)igi_call_guest(igi_guest_function("Anim_Play"), 5u, anim_arguments);
    stateMachine->run = igi_guest_function("HumanPlayer_WeaponWaitRun");
  }
  if (self->medipackDelay == 0) {
    int32_t medipack_id = Script_EvalConst((const char *)igi_ptr((uintptr_t)(string_AMMO_ID_MEDIPACK_00538e2c)));
    uint32_t ammo_list = (uint32_t)igi_guest_addr(&self->human.ammoList);
    uint32_t ammo_entry_address = (uint32_t)AmmoList_Find((AmmoList *)igi_ptr((uintptr_t)ammo_list), medipack_id);
    if (ammo_entry_address == 0)
      return;
    GuestAmmoEntry *ammo_entry = (GuestAmmoEntry *)igi_ptr((uintptr_t)ammo_entry_address);
    int32_t ammo_count = ammo_entry->count;
    if ((ammo_count == 0) ||
        igi_x87_equal((__typeof__(0.0))self->human.damageTotal, 0.0)) {
      uint32_t wait_weapon = (uint32_t)WeaponSlots_Get((Task **)igi_ptr((uintptr_t)slots), 0);
      GuestWeaponType *wait_type = (GuestWeaponType *)igi_ptr((uintptr_t)Weapon_GetType((void *)igi_ptr((uintptr_t)wait_weapon)));
      uint32_t anim_id = (uint32_t)wait_type->anim[4];
      uint32_t anim_arguments[5] = { view + 0x68u, 0u, anim_id, 0u, 0u };
      (void)igi_call_guest(igi_guest_function("Anim_Play"), 5u, anim_arguments);
      stateMachine->run = igi_guest_function("HumanPlayer_WeaponWaitRun");
      return;
    }
    uint32_t heal_pointer = weapon_type->data2;
    __typeof__(0.0f) heal_factor = *(const __typeof__(0.0f) *)igi_ptr((uintptr_t)heal_pointer);
    __typeof__(0.0) total = (__typeof__(0.0))self->human.damageTotal;
    __typeof__(0.0) max_damage = (__typeof__(0.0))self->human.damageMax;
    __typeof__(0.0) updated = total - max_damage * (__typeof__(0.0))heal_factor;
    ammo_entry->count = ammo_count - 1;
    self->human.damageTotal = (__typeof__(0.0f))updated;
    if (updated < 0.0) {
      self->human.damageTotal = 0.0f;
    }
    else if (updated > max_damage) {
      self->human.damageTotal = (__typeof__(0.0f))max_damage;
    }
    int32_t rate = weapon_type->rate;
    __typeof__(0.0) cooldown_raw = 60.0 / (__typeof__(0.0))rate * 30.0;
    uint32_t rounding_mode = (igi_x87_control() >> 10) & 3u;
    int64_t cooldown_ticks = (int64_t)cooldown_raw;
    /* fistpll rounds the cooldown (a positive value) by the guest control word's RC
     * bits: 0 nearest-even, 1 down, 2 up, 3 truncate. */
    if (rounding_mode == 0u) {
      cooldown_ticks = (int64_t)ROUND(cooldown_raw);
    }
    else if (rounding_mode == 1u) {
      if (cooldown_raw < (__typeof__(0.0))cooldown_ticks)
        cooldown_ticks -= 1;
    }
    else if (rounding_mode == 2u) {
      if (cooldown_raw > (__typeof__(0.0))cooldown_ticks)
        cooldown_ticks += 1;
    }
    self->medipackDelay = (int32_t)cooldown_ticks;
    return;
  }
  self->medipackDelay = self->medipackDelay - 1;
  return;

}
