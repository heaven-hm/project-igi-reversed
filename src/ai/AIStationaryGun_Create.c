/*
 * Project I.G.I. (2000) - decompiled function 0046EAE0
 *
 * Name      : AIStationaryGun_Create
 * Module    : ai
 * Signature : void AIStationaryGun_Create(AIStationaryGun * aiStationaryGun, MagicCreateArg * magicCreateArg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AIStationaryGun_Create(AIStationaryGun * aiStationaryGun, MagicCreateArg * magicCreateArg)
{
  GuestAIStationaryGun *self = (GuestAIStationaryGun *)igi_ptr((uintptr_t)(aiStationaryGun));
  uint32_t * arg = (uint32_t *)igi_ptr((uintptr_t)(magicCreateArg));
  float floatValue1;
  int32_t find;
  uint32_t * byKey;
  int32_t intValue4;
  uint32_t * uintPtr5;
  long double radius;

  find = VirModel_Find((const char *)(uintptr_t)(*arg));
  if (find == 0) {
    Error_Show((const char *)(uintptr_t)(string_VirModel_s_not_available_0053badc), *arg);
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  byKey = arg + 8;
  uintPtr5 = (uint32_t *)&self->baseX;
  for (intValue4 = 6; intValue4 != 0; intValue4 = intValue4 + -1) {
    *uintPtr5 = *byKey;
    byKey = byKey + 1;
    uintPtr5 = uintPtr5 + 1;
  }
  byKey = arg + 0x18;
  uintPtr5 = (uint32_t *)&self->baseM0;
  for (intValue4 = 10; intValue4 != 0; intValue4 = intValue4 + -1) {
    *uintPtr5 = *byKey;
    byKey = byKey + 1;
    uintPtr5 = uintPtr5 + 1;
  }
  self->owner = arg[0x22];
  RigidDynCubeObj_Init(arg[1],(int32_t)igi_guest_addr(self),find);
  if (self->unk9C <= self->unkA0) {
    floatValue1 = self->unkA0;
  }
  else {
    floatValue1 = self->unk9C;
  }
  if (self->unk98 <= floatValue1) {
    if (self->unk9C <= self->unkA0) {
      floatValue1 = self->unkA0;
    }
    else {
      floatValue1 = self->unk9C;
    }
  }
  else {
    floatValue1 = self->unk98;
  }
  radius = (long double)VirModel_GetRadius(self->unk6C,1);
  DynCube_Add(arg[1],(int32_t)igi_guest_addr(self),arg + 2,(float)(radius * (long double)floatValue1));
  byKey = arg + 0xe;
  uintPtr5 = (uint32_t *)&self->pad70[0];
  for (find = 10; find != 0; find = find + -1) {
    *uintPtr5 = *byKey;
    byKey = byKey + 1;
    uintPtr5 = uintPtr5 + 1;
  }
  self->unk1B8 = arg[0x23];
  byKey = arg + 2;
  uintPtr5 = (uint32_t *)&self->pad134[4];
  for (find = 6; find != 0; find = find + -1) {
    *uintPtr5 = *byKey;
    byKey = byKey + 1;
    uintPtr5 = uintPtr5 + 1;
  }
  byKey = arg + 0xe;
  uintPtr5 = (uint32_t *)&self->pad134[28];
  for (find = 10; find != 0; find = find + -1) {
    *uintPtr5 = *byKey;
    byKey = byKey + 1;
    uintPtr5 = uintPtr5 + 1;
  }
  *(uint32_t *)((int32_t)igi_guest_addr(self) + 0x1bc) = 0;
  *(uint32_t *)((int32_t)igi_guest_addr(self) + 0x1c0) = 0;
  WeaponSlots_Init((Task **)(uintptr_t)((int32_t)igi_guest_addr(self) + 0x1c4));
  byKey = (uint32_t *)WeaponType_FindByKey((const char *)(uintptr_t)(self->unk1B8));
  Gun_New((int32_t)igi_guest_addr(self),0,*byKey,*(uint32_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x1b8) + 0x2c),0);
  WeaponSlots_SelectNext((int32_t)igi_guest_addr(self),(int32_t)igi_guest_addr(self) + 0x1c4,0);
  AIStationaryGun_PlaceInitial((AIStationaryGun *)(uintptr_t)((int32_t)igi_guest_addr(self)), (Matrix *)(uintptr_t)(self->owner + 0x70));
  RigidDynCubeObj_CreateMagicObjs((int32_t)igi_guest_addr(self),(int32_t)igi_guest_addr(self),self->owner);
  self->unk1D0 = 0;
  self->unk1D4 = 0;
  *(uint32_t *)(uintptr_t)(int64_t)(((int32_t)igi_guest_addr(self) + 0x1e4)) = 0;
  self->unk1D8 = 0;
  return;

}
