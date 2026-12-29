/*
 * Project I.G.I. (2000) - decompiled function 00413BD0
 *
 * Name      : WeaponType_Find
 * Module    : weapon
 * Signature : WeaponType * WeaponType_Find(int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"

/* Reversed Mods: the retail weapon record gives the Colt Anaconda the same
 * calibre as the Desert Eagle (357), so both resolve to one ammo pool.  With
 * the gate on, the Anaconda's calibre is set to the .44 magnum calibre (44)
 * when its weapon type is found, so Gun_ParamChangedHandler resolves its ammo
 * pool to the .44 magnum pool.  With the gate off the retail calibre is kept
 * (and restored if the gate was turned off after being on). */
#define IGI_ANACONDA_CALIBER_OFFSET 0x63c
#define IGI_ANACONDA_NAME_OFFSET 0x110
#define IGI_ANACONDA_MAGNUM_CALIBER 44

static int32_t anaconda_retail_caliber;
static int anaconda_caliber_overridden;

WeaponType * WeaponType_Find(int intValue)
{
  rt_native_method_enter(0x00413BD0u, "WeaponType_Find", 1u, (uint64_t)(uint32_t)(intValue));
  int32_t itemId = (int32_t)(intValue);
  int32_t count;
  int32_t * ptrVal2;
  int32_t intValue3;

  count = WeaponType_GetCount();
  intValue3 = 0;
  if (0 < count) {
    do {
      ptrVal2 = ((int32_t *)igi_ptr((uintptr_t)(WeaponType_Get((int)(intValue3)))));
      if (*ptrVal2 == itemId) {
        if (strcmp((const char *)ptrVal2 + IGI_ANACONDA_NAME_OFFSET, "Colt Anaconda") == 0) {
          int32_t *caliber = (int32_t *)((char *)ptrVal2 + IGI_ANACONDA_CALIBER_OFFSET);
          if (igi_anaconda_ammo_fix()) {
            if (!anaconda_caliber_overridden || *caliber != IGI_ANACONDA_MAGNUM_CALIBER)
              anaconda_retail_caliber = *caliber;
            *caliber = IGI_ANACONDA_MAGNUM_CALIBER;
            anaconda_caliber_overridden = 1;
          }
          else if (anaconda_caliber_overridden) {
            *caliber = anaconda_retail_caliber;
            anaconda_caliber_overridden = 0;
          }
        }
        return ((WeaponType *)igi_ptr((uintptr_t)((ptrVal2))));
      }
      intValue3 = intValue3 + 1;
    } while (intValue3 < count);
  }
  return (WeaponType *)((int32_t *)0x0);

}
