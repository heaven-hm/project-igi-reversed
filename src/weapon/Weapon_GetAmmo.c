/*
 * Project I.G.I. (2000) - decompiled function 004F23D0
 *
 * Name      : Weapon_GetAmmo
 * Module    : weapon
 * Signature : void Weapon_GetAmmo(Task * task, int * intPtr)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

void Weapon_GetAmmo(Task * task, int * intPtr)
{
  rt_native_method_enter(0x004F23D0u, "Weapon_GetAmmo", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(task)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(intPtr)));
  uint32_t weapon = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((task)))));
  uint32_t output = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((intPtr)))));
  uint32_t event = (uint32_t)Weapon_GetEvent4() & 0xffu;
  uint32_t type = (uint32_t)((GuestTask *)igi_ptr((uintptr_t)weapon))->type;
  GuestCodePointer handler = igi_guest_code_pointer(0x00a96ae0u + (type + event * 0x180u) * 4u);
  uint32_t arguments[2] = { weapon, output };
  (void)igi_call_guest(handler, 2u, arguments);
  return;
}
