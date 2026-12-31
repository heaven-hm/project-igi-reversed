/*
 * Project I.G.I. (2000) - decompiled function 0044E5E0
 *
 * Name      : AIFunction_GetGunnerStatus
 * Module    : ai
 * Signature : uint32_t AIFunction_GetGunnerStatus(int32_t * param1)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"

uint32_t AIFunction_GetGunnerStatus(int32_t * param1)
{
  rt_native_method_enter(0x0044E5E0u, "AIFunction_GetGunnerStatus", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(param1)));
  uint32_t * out = (uint32_t *)igi_ptr((uintptr_t)(param1));
  int32_t gunner_id = *(int32_t *)igi_ptr((uintptr_t)(globalData_005bda58 + 0x3AC8u));
  union ScriptNumber { __typeof__(1.0) number; uint64_t bits; } converted;

  if (gunner_id == -1) {
    out[0] = 0u;
    out[1] = 0u;
    out[2] = 0u;
    out[3] = 0u;
    out[4] = 0x00567C74u;
    out[5] = 0u;
    return igi_guest_addr(((const void *)igi_ptr((uintptr_t)(param1))));
  }
  StatGun *gun = ((StatGun *)igi_ptr((uintptr_t)(Task_FindById(gunner_id))));
  if (gun == NULL) {
    Warning_Show(((const char *)igi_ptr((uintptr_t)((string_StationaryGun_ID_d_not_defined_0053da20)))),
                 (uint32_t)gunner_id);
    out[0] = 0u;
    out[1] = 0u;
    out[2] = 0u;
    out[3] = 0u;
    out[4] = 0x00567C74u;
    out[5] = 0u;
    return igi_guest_addr(((const void *)igi_ptr((uintptr_t)(param1))));
  }
  char is_used = StationaryGun_IsUsed(((void *)igi_ptr((uintptr_t)(gun))));
  converted.number = (__typeof__(1.0))(int32_t)is_used;
  out[0] = (uint32_t)(int32_t)is_used;
  out[1] = 0u;
  out[2] = (uint32_t)converted.bits;
  out[3] = (uint32_t)(converted.bits >> 32);
  out[4] = 0x00567C74u;
  out[5] = 0u;
  return igi_guest_addr(((const void *)igi_ptr((uintptr_t)(param1))));
}
