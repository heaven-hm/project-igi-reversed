/*
 * Project I.G.I. (2000) - decompiled function 0040FBE0
 *
 * Name      : HumanPlayer_WeaponMedipackRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponMedipackRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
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

#define HUMAN_VIEW_OFFSET 0x4ECu
#define HUMAN_WEAPON_SLOTS_OFFSET 0x4C4u
#define HUMAN_AMMO_LIST_OFFSET 0x340u
#define HUMAN_MEDIPACK_COOLDOWN_OFFSET 0xD6Cu
#define HUMAN_DAMAGE_TOTAL_OFFSET 0x254u
#define HUMAN_DAMAGE_MAX_OFFSET 0x258u
#define HUMAN_WEAPON_USE_OFFSET 0x1C8u
#define WEAPON_TYPE_ANIM_OFFSET 0x68Cu
#define WEAPON_TYPE_HEAL_OFFSET 0x6E4u
#define WEAPON_TYPE_RATE_OFFSET 0x644u

void HumanPlayer_WeaponMedipackRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x0040FBE0u, "HumanPlayer_WeaponMedipackRun", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  /* The medipack heals by subtracting max damage times the weapon's heal factor
   * from the damage accumulator, stores the result before clamping it to
   * [0, max], then stores (60 / rate) * 30 rounded to an integer by the guest x87 rounding mode as cooldown ticks.  Retail
   * performs the arithmetic on the x87 stack; the C11 body uses bit-exact
   * float values so the comparisons and stores match the original instructions. */
  uint32_t stateMachine = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayerStateMachine)))));
  uint32_t human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayer)))));
  uint32_t view = *((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_VIEW_OFFSET)));
  uint32_t slots = human + HUMAN_WEAPON_SLOTS_OFFSET;
  uint32_t weapon = (uint32_t)WeaponSlots_Get(((Task **)igi_ptr((uintptr_t)(slots))), 0);
  uint32_t type = (uint32_t)Weapon_GetType(((void *)igi_ptr((uintptr_t)(weapon))));

  if (igi_x87_equal((__typeof__(0.0))igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_WEAPON_USE_OFFSET)))), 0.0)) {
    uint32_t wait_weapon = (uint32_t)WeaponSlots_Get(((Task **)igi_ptr((uintptr_t)(slots))), 0);
    uint32_t wait_type = (uint32_t)Weapon_GetType(((void *)igi_ptr((uintptr_t)(wait_weapon))));
    uint32_t anim_id = *((uint32_t *)igi_ptr((uintptr_t)(wait_type + WEAPON_TYPE_ANIM_OFFSET)));
    uint32_t anim_arguments[5] = { view + 0x68u, 0u, anim_id, 0u, 0u };
    (void)igi_call_guest(igi_guest_function("Anim_Play"), 5u, anim_arguments);
    *((uint32_t *)igi_ptr((uintptr_t)(stateMachine + 0x14u))) = igi_guest_function("HumanPlayer_WeaponWaitRun");
  }
  if (*((int32_t *)igi_ptr((uintptr_t)(human + HUMAN_MEDIPACK_COOLDOWN_OFFSET))) == 0) {
    int32_t medipack_id = Script_EvalConst(((const char *)igi_ptr((uintptr_t)((string_AMMO_ID_MEDIPACK_00538e2c)))));
    uint32_t ammo_entry = (uint32_t)AmmoList_Find(((AmmoList *)igi_ptr((uintptr_t)((human + HUMAN_AMMO_LIST_OFFSET)))), medipack_id);
    if (ammo_entry == 0)
      return;
    int32_t ammo_count = *((int32_t *)igi_ptr((uintptr_t)(ammo_entry + 4u)));
    if ((ammo_count == 0) ||
        igi_x87_equal((__typeof__(0.0))igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_TOTAL_OFFSET)))), 0.0)) {
      uint32_t wait_weapon = (uint32_t)WeaponSlots_Get(((Task **)igi_ptr((uintptr_t)(slots))), 0);
      uint32_t wait_type = (uint32_t)Weapon_GetType(((void *)igi_ptr((uintptr_t)(wait_weapon))));
      uint32_t anim_id = *((uint32_t *)igi_ptr((uintptr_t)(wait_type + WEAPON_TYPE_ANIM_OFFSET)));
      uint32_t anim_arguments[5] = { view + 0x68u, 0u, anim_id, 0u, 0u };
      (void)igi_call_guest(igi_guest_function("Anim_Play"), 5u, anim_arguments);
      *((uint32_t *)igi_ptr((uintptr_t)(stateMachine + 0x14u))) = igi_guest_function("HumanPlayer_WeaponWaitRun");
      return;
    }
    uint32_t heal_pointer = *((uint32_t *)igi_ptr((uintptr_t)(type + WEAPON_TYPE_HEAL_OFFSET)));
    uint32_t heal_bits = *((uint32_t *)igi_ptr((uintptr_t)heal_pointer));
    __typeof__(0.0) total = (__typeof__(0.0))igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_TOTAL_OFFSET))));
    __typeof__(0.0) max_damage = (__typeof__(0.0))igi_bits_float(*((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_MAX_OFFSET))));
    __typeof__(0.0) updated = total - max_damage * (__typeof__(0.0))igi_bits_float(heal_bits);
    *((int32_t *)igi_ptr((uintptr_t)(ammo_entry + 4u))) = ammo_count - 1;
    *((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_TOTAL_OFFSET))) = igi_float_bits((__typeof__(0.0f))updated);
    if (updated < 0.0) {
      *((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_TOTAL_OFFSET))) = 0u;
    }
    else if (updated > max_damage) {
      *((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_DAMAGE_TOTAL_OFFSET))) = igi_float_bits((__typeof__(0.0f))max_damage);
    }
    int32_t rate = *((int32_t *)igi_ptr((uintptr_t)(type + WEAPON_TYPE_RATE_OFFSET)));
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
    *((uint32_t *)igi_ptr((uintptr_t)(human + HUMAN_MEDIPACK_COOLDOWN_OFFSET))) = (uint32_t)cooldown_ticks;
    return;
  }
  *((int32_t *)igi_ptr((uintptr_t)(human + HUMAN_MEDIPACK_COOLDOWN_OFFSET))) = *((int32_t *)igi_ptr((uintptr_t)(human + HUMAN_MEDIPACK_COOLDOWN_OFFSET))) - 1;
  return;

}
