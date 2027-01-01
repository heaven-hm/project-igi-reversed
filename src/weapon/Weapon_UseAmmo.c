/*
 * Project I.G.I. (2000) - decompiled function 004F2350
 *
 * Name      : Weapon_UseAmmo
 * Module    : weapon
 * Signature : uint32_t Weapon_UseAmmo(int32_t weight, char full)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385148104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

uint32_t Weapon_UseAmmo(int32_t weight, char full)
{
  rt_native_method_enter(0x004F2350u, "Weapon_UseAmmo", 2u, (uint64_t)(uint32_t)(weight), (uint64_t)(uint32_t)(full));
  uint32_t weapon = (uint32_t)igi_guest_addr((const void *)igi_ptr((uintptr_t)(weight)));
  uint32_t full_slot = scratch_alloc(4u, 4u);
  *(uint32_t *)igi_ptr((uintptr_t)full_slot) = (uint32_t)(uint8_t)full;
  uint32_t event = (uint32_t)Weapon_GetEvent3() & 0xffu;
  uint32_t type = (uint32_t)((GuestTask *)igi_ptr((uintptr_t)weapon))->type;
  GuestCodePointer handler = igi_guest_code_pointer(0x00a96ae0u + (type + event * 0x180u) * 4u);
  uint32_t arguments[2] = { weapon, full_slot };
  return igi_call_guest(handler, 2u, arguments);
}
