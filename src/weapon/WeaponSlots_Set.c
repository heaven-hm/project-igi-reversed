/*
 * Project I.G.I. (2000) - decompiled function 004F2070
 *
 * Name      : WeaponSlots_Set
 * Module    : weapon
 * Signature : void WeaponSlots_Set(Task ** taskPtr, int intValue, Task * task)
 * Evidence  : CFG gate PASS, structural score 0.333, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

void WeaponSlots_Set(Task ** taskPtr, int intValue, Task * task)
{
  rt_native_method_enter(0x004F2070u, "WeaponSlots_Set", 3u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(taskPtr)), (uint64_t)(uint32_t)(intValue), (uint64_t)(uint32_t)igi_guest_addr((const void *)(task)));
  uint32_t slots = (uint32_t)igi_guest_addr((const void *)igi_ptr((uintptr_t)(taskPtr)));
  int32_t index = (int32_t)intValue;
  uint32_t new_weapon = (uint32_t)igi_guest_addr((const void *)igi_ptr((uintptr_t)(task)));
  Task * old_task = WeaponSlots_Get(((Task **)igi_ptr((uintptr_t)((slots)))), (int)(index));
  uint32_t state_slot = scratch_alloc(4u, 4u);
  uint32_t *state_slot_value = (uint32_t *)igi_ptr((uintptr_t)state_slot);

  if (old_task != 0) {
    /* Retail deselects the task leaving the slot: the weapon state handler returns
     * the WeaponState pointer, the byte at its start is cleared, then the deselect
     * handler (when registered) runs on the weapon. */
    uint32_t old_weapon = (uint32_t)igi_guest_addr((const void *)igi_ptr((uintptr_t)(old_task)));
    uint32_t state_event = (uint32_t)Weapon_GetStateEvent() & 0xffu;
    uint32_t type = ((GuestTask *)igi_ptr((uintptr_t)old_weapon))->type;
    GuestCodePointer state_handler = igi_guest_code_pointer(0x00a96ae0u + (type + state_event * 0x180u) * 4u);
    uint32_t state_arguments[2] = { old_weapon, state_slot };
    (void)igi_call_guest(state_handler, 2u, state_arguments);
    GuestWeaponState *weapon_state = (GuestWeaponState *)igi_ptr((uintptr_t)(*state_slot_value));
    weapon_state->selected = 0u;
    uint32_t deselect_event = Weapon_GetDeselectEvent();
    GuestCodePointer deselect_handler = igi_guest_code_pointer(0x00a96ae0u + (type + deselect_event * 0x180u) * 4u);
    if (deselect_handler != 0u) {
      uint32_t deselect_arguments[1] = { old_weapon };
      (void)igi_call_guest(deselect_handler, 1u, deselect_arguments);
    }
  }
  if (new_weapon != 0) {
    /* The incoming weapon is selected through the same state handler (the byte is
     * set to 1) and the select handler; retail calls the latter unconditionally. */
    uint32_t state_event = (uint32_t)Weapon_GetStateEvent() & 0xffu;
    uint32_t type = ((GuestTask *)igi_ptr((uintptr_t)new_weapon))->type;
    GuestCodePointer state_handler = igi_guest_code_pointer(0x00a96ae0u + (type + state_event * 0x180u) * 4u);
    uint32_t state_arguments[2] = { new_weapon, state_slot };
    (void)igi_call_guest(state_handler, 2u, state_arguments);
    GuestWeaponState *weapon_state = (GuestWeaponState *)igi_ptr((uintptr_t)(*state_slot_value));
    weapon_state->selected = 1u;
    uint32_t select_event = Weapon_GetSelectEvent();
    GuestCodePointer select_handler = igi_guest_code_pointer(0x00a96ae0u + (type + select_event * 0x180u) * 4u);
    uint32_t select_arguments[1] = { new_weapon };
    (void)igi_call_guest(select_handler, 1u, select_arguments);
  }
  uint32_t *slot_array = (uint32_t *)igi_ptr((uintptr_t)slots);
  slot_array[index] = new_weapon;
}
