/*
 * Project I.G.I. (2000) - decompiled function 00474980
 *
 * Name      : StationaryGun_Changed
 * Module    : world
 * Signature : void StationaryGun_Changed(StatGun * statGun)
 * Evidence  : CFG gate PASS, structural score 0.933, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void StationaryGun_Changed(StatGun * statGun)
{
  int32_t object = (int32_t)igi_guest_addr((const void *)(statGun));
  GuestStatGun *self = (GuestStatGun *)igi_ptr((uintptr_t)(statGun));
  float floatValue1;
  uint32_t find;
  int32_t find2;
  uint32_t * uintPtr4;
  uint32_t * uintPtr5;
  long double radius;

  find = VirModel_Find((const char *)(uintptr_t)(self->model));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(object), (void **)(uintptr_t)(find));
  if (self->obj.scale[1] <= self->obj.scale[2]) {
    floatValue1 = self->obj.scale[2];
  }
  else {
    floatValue1 = self->obj.scale[1];
  }
  if (self->obj.scale[0] <= floatValue1) {
    if (self->obj.scale[1] <= self->obj.scale[2]) {
      floatValue1 = self->obj.scale[2];
    }
    else {
      floatValue1 = self->obj.scale[1];
    }
  }
  else {
    floatValue1 = self->obj.scale[0];
  }
  radius = (long double)VirModel_GetRadius(self->obj.model);
  find = Game_GetWorld(object,(int64_t)(uintptr_t)&self->basePos,(float)(radius * (long double)floatValue1));
  DynCube_Move(find);
  memcpy(&self->obj.matrix, &self->baseMatrix, sizeof(Matrix));
  self->outPitch = 0;
  self->outYaw = 0;
  self->pitch = 0;
  self->yaw = 0;
  self->recoilPitch = 0;
  self->recoilYaw = 0;
  self->user = 0;
  self->lastTick = 0xffffffff;
  self->used = 0;
  WeaponSlots_Init((Task **)&self->slots[0]);
  Weapon_DeleteAll((Task *)(uintptr_t)(object));
  Mem_PushMode(1);
  find = Script_EvalExpr((const char *)(uintptr_t)(self->weapon));
  Mem_PopMode();
  find2 = WeaponType_Find((int)(find));
  if (find2 != 0) {
    Gun_New(object,0,find,self->ammo,0);
    WeaponSlots_SelectNext(object,(uint32_t)igi_guest_addr(&self->slots[0]),0);
    StationaryGun_Aim((StatGun *)(uintptr_t)((StatGun *)(object)));
  }
  StationaryGun_UpdateCarrier((StatGun *)(uintptr_t)(object));
  return;

}
