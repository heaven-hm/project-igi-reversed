/*
 * Project I.G.I. (2000) - decompiled function 004789C0
 *
 * Name      : Gun_ParamChangedHandler
 * Module    : weapon
 * Signature : void Gun_ParamChangedHandler(Gun * gun)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "weapon.h"
#include "../us_guest_types.h"

void Gun_ParamChangedHandler(Gun * gun)
{
  GuestGun *self = (GuestGun *)igi_ptr((uintptr_t)(gun));
  uint32_t group_address = (uint32_t)igi_guest_addr((const void *)self);
  uint32_t byCaliber;
  uint32_t weapon_type_address;

  self->unkF4 = 0;
  self->unkF8 = (int32_t)self->unk124;
  Mem_PushMode(1);
  byCaliber = Script_EvalExpr((const char *)(uintptr_t)igi_guest_addr(self->name));
  self->id = (int32_t)byCaliber;
  Mem_PopMode();
  weapon_type_address = (uint32_t)igi_guest_addr((const void *)WeaponType_Find((int)(uint32_t)self->id));
  self->wt = weapon_type_address;
  if (weapon_type_address == 0) {
    self->ammoType = 0;
    return;
  }
  GuestWeaponType *weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)weapon_type_address);
  byCaliber = (uint32_t)igi_guest_addr((const void *)AmmoType_FindByCaliber((int)weapon_type->caliber));
  /* Reversed Mods: Anaconda Ammo.  The retail weapon record gives the Colt
   * Anaconda the same calibre as the Desert Eagle (357), so both resolve to
   * one ammo pool.  With the gate on, the Anaconda resolves its pool by the
   * .44 magnum calibre (44) instead; with the gate off the retail lookup is
   * unchanged. */
  if (igi_anaconda_ammo_fix()) {
    if (strcmp(weapon_type->displayName, "Colt Anaconda") == 0) {
      AmmoType *magnumAmmo = AmmoType_FindByCaliber(44);
      if (magnumAmmo != (AmmoType *)0)
        byCaliber = (uint32_t)igi_guest_addr((const void *)magnumAmmo);
    }
  }
  self->ammoType = byCaliber;
  uint32_t model_address = (uint32_t)igi_guest_addr((const void *)VirModel_Find((const char *)(uintptr_t)igi_guest_addr(weapon_type->modelKey)));
  if (model_address != 0) {
    RigidDynCubeObj_SetModel((RigidDynCubeObj *)self, (void **)igi_ptr((uintptr_t)model_address));
  }
  if (self->object.attached != 0) {
    Task_DeleteChildren((Task *)(uintptr_t)(self->object.attached));
  }
  RigidDynCubeObj_CreateMagicObjs(self->object.attached, group_address, group_address);
  return;

}
