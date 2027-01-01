/*
 * Project I.G.I. (2000) - decompiled function 00478BA0
 *
 * Name      : Gun_FireHandler
 * Module    : weapon
 * Signature : void Gun_FireHandler(Gun * gun, GunFire * msg)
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

void Gun_FireHandler(Gun * gun, GunFire * msg)
{
  /* Reversed Mods sandbox: the weapons module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_WEAPONS))
    return;
  int32_t group = (int32_t)igi_guest_addr((const void *)(gun));
  GuestGun *self = (GuestGun *)igi_ptr((uintptr_t)(gun));
  GuestGunFire *message = (GuestGunFire *)igi_ptr((uintptr_t)(msg));
  GuestWeaponType *weapon_type;
  uint32_t dir_address = (uint32_t)group + 0x168u;
  double * doublePtr1;
  int32_t * ptrVal2;
  float floatValue3;
  float floatValue4;
  float floatValue5;
  uint32_t random;
  uint32_t * uintPtr7;
  uint32_t uintValue8;
  int32_t intValue9;
  int32_t intValue10;
  uint32_t * uintPtr11;
  float * floatPtr12;
  float * floatPtr13;
  float * floatPtr14;
  long double floatValue15;
  char stackChar_132;
  char stackChar_131;
  float stackFloat_130;
  float stackFloat_12c;
  float stackFloat_128;
  int32_t stackInt_124;
  float stackFloat_120;
  float stackFloat_11c;
  float stackFloat_118;
  float stackFloat_114;
  int64_t lStack_110;
  float stackFloat_108;
  float stackFloat_104;
  float stackFloat_100;
  float stackFloat_fc;
  float stackFloat_f8;
  float stackFloat_f4;
  float stackFloat_f0;
  float stackFloat_ec;
  float stackFloat_e8;
  float stackFloat_e4;
  int32_t stackInt_e0;
  float afStack_dc [4];
  float stackFloat_cc;
  float stackFloat_c8;
  float stackFloat_c4;
  float stackFloat_c0;
  float stackFloat_bc;
  int32_t stackInt_b8;
  float stackFloat_b4;
  float stackFloat_b0;
  float stackFloat_ac;
  float afStack_a8 [4];
  float stackFloat_98;
  float stackFloat_94;
  float stackFloat_90;
  float stackFloat_8c;
  float stackFloat_88;
  float afStack_80 [4];
  float stackFloat_70;
  float stackFloat_6c;
  float stackFloat_68;
  float stackFloat_64;
  float stackFloat_60;
  int32_t stackInt_5c;
  double stackDouble_58;
  double stackDouble_50;
  double stackDouble_48;
  double stackDouble_40;
  double stackDouble_38;
  double stackDouble_30;
  float afStack_28 [10];

  stackChar_131 = message->trigger;
  stackInt_124 = (int32_t)self->wt;
  weapon_type = (GuestWeaponType *)igi_ptr((uintptr_t)stackInt_124);
  if (message->muzzle == 0) {
    doublePtr1 = (double *)(uintptr_t)(group + 0x150);
    Model_GetPoint((int *)(uintptr_t)(group + 0x150), (ModelTask *)(uintptr_t)(group), (int)(2));
    self->muzzle.x = self->object.pos.x + self->muzzle.x;
    self->muzzle.y = self->object.pos.y + self->muzzle.y;
    self->muzzle.z = self->object.pos.z + self->muzzle.z;
  }
  else {
    uintPtr11 = (uint32_t *)igi_ptr((uintptr_t)message->muzzle);
    uintPtr7 = self->muzzleWords;
    for (intValue9 = 6; intValue9 != 0; intValue9 = intValue9 + -1) {
      *uintPtr7 = *uintPtr11;
      uintPtr11 = uintPtr11 + 1;
      uintPtr7 = uintPtr7 + 1;
    }
  }
  if (message->aim == 0) {
    self->dir[0] = self->object.matrix.m[1];
    self->dir[1] = self->object.matrix.m[4];
    self->dir[2] = self->object.matrix.m[7];
  }
  else {
    float *aim_matrix = (float *)igi_ptr((uintptr_t)message->aim);
    self->dir[0] = aim_matrix[1];
    self->dir[1] = aim_matrix[4];
    self->dir[2] = aim_matrix[7];
  }
  if (stackChar_131 == '\0') {
    self->burst = 0;
  }
  else if (self->burst == weapon_type->burst) {
    stackChar_131 = '\0';
  }
  stackChar_132 = stackChar_131;
  if (self->cooldown != 0) {
    stackChar_132 = '\0';
  }
  if ((self->ammoType != 0) && (self->rounds == 0)) {
    stackChar_132 = '\0';
    stackChar_131 = '\0';
  }
  if (weapon_type->burst < 2) {
    if (stackChar_132 == '\0') goto label_00478dca;
    random = Game_GetRandom();
    uintValue8 = Random_Next((Random *)(uintptr_t)(random));
    if ((uintValue8 & 1) == 0) {
      intValue9 = (int32_t)igi_guest_addr(weapon_type->sound2);
    }
    else {
      intValue9 = (int32_t)igi_guest_addr(weapon_type->sound);
    }
    random = Level_GetDynamic(intValue9);
    intValue9 = Sound_Play(random);
  }
  else {
    ptrVal2 = (int32_t *)igi_ptr((uintptr_t)self->loopSound);
    if (stackChar_131 == '\0') {
      if (ptrVal2 == (int32_t *)0x0) goto label_00478dca;
      if (*ptrVal2 != 0) {
        Sound_Stop(*ptrVal2);
      }
      TaskRef_Remove((Task **)igi_ptr((uintptr_t)self->loopSound));
      self->loopSound = 0;
      random = Level_GetDynamic((int32_t)igi_guest_addr(weapon_type->sound2));
      intValue9 = Sound_Play(random);
    }
    else {
      if (ptrVal2 == (int32_t *)0x0) {
        random = Level_GetDynamic((int32_t)igi_guest_addr(weapon_type->sound));
        intValue9 = Sound_Play(random);
        if (intValue9 != 0) {
          uintPtr7 = (uint32_t *)TaskRef_Add((Task *)(uintptr_t)(intValue9));
          self->loopSound = (uint32_t)igi_guest_addr((const void *)uintPtr7);
          Sound_SetPos((Task *)(uintptr_t)(*uintPtr7), (Vec3d *)(uintptr_t)igi_guest_addr(&self->object.pos));
        }
        goto label_00478dca;
      }
      intValue9 = *ptrVal2;
    }
  }
  if (intValue9 != 0) {
    Sound_SetPos((Task *)(uintptr_t)(intValue9), (Vec3d *)(uintptr_t)(group + 0x20));
  }
label_00478dca:
  message->fired = stackChar_132;
  if (stackChar_132 != '\0') {
    Matrix_SetYAxis((float *)(uintptr_t)(afStack_80), (const Vec3f *)(uintptr_t)(dir_address));
    floatPtr13 = (float *)igi_ptr((uintptr_t)message->vel);
    floatPtr12 = afStack_80;
    floatPtr14 = afStack_28;
    for (intValue9 = 10; intValue9 != 0; intValue9 = intValue9 + -1) {
      *floatPtr14 = *floatPtr12;
      floatPtr12 = floatPtr12 + 1;
      floatPtr14 = floatPtr14 + 1;
    }
    if (floatPtr13 == (float *)0x0) {
      stackFloat_b4 = 0.0;
      stackFloat_b0 = 0.0;
      stackFloat_ac = 0.0;
    }
    else {
      stackFloat_b4 = *floatPtr13;
      stackFloat_b0 = floatPtr13[1];
      stackFloat_ac = floatPtr13[2];
    }
    if (self->burst < 4) {
      stackFloat_114 = weapon_type->spread[0];
    }
    else {
      stackFloat_114 = weapon_type->spread[1];
    }
    stackFloat_114 = stackFloat_114 * 0.017453292;
    if (stackFloat_114 < 0.0) {
      stackFloat_114 = -stackFloat_114;
    }
    intValue10 = 0;
    intValue9 = stackInt_124;
    if (0 < weapon_type->pellets) {
      do {
        if (stackFloat_114 != 0.0) {
          stackFloat_108 = 1.0;
          intValue9 = 3;
          do {
            random = Game_GetRandom();
            floatValue15 = (long double)Random_Float((Random *)(uintptr_t)(random));
            intValue9 = intValue9 + -1;
            stackFloat_108 = (float)(floatValue15 * (long double)stackFloat_108);
          } while (intValue9 != 0);
          random = Game_GetRandom();
          floatValue15 = (long double)Random_Float((Random *)(uintptr_t)(random));
          lStack_110 = ((uint64_t)(((uint64_t)(igi_subpiece32((const void *)&(lStack_110), 4)) << 32) | ((uint64_t)((float)(floatValue15 * (long double)6.2831855)) & 0xFFFFFFFFULL)));
          Matrix_SetEuler
                    ((Matrix *)(uintptr_t)(&stackFloat_104), (float)(stackFloat_108 * stackFloat_114), (float)((float)(floatValue15 * (long double)6.2831855)), (float)(0));
          afStack_dc[0] =
               stackFloat_104 * afStack_80[0] + stackFloat_f8 * afStack_80[1] + stackFloat_ec * afStack_80[2];
          afStack_dc[1] =
               stackFloat_100 * afStack_80[0] + stackFloat_f4 * afStack_80[1] + stackFloat_e8 * afStack_80[2];
          afStack_dc[2] =
               stackFloat_fc * afStack_80[0] + stackFloat_f0 * afStack_80[1] + stackFloat_e4 * afStack_80[2];
          afStack_dc[3] = afStack_80[3] * stackFloat_104 + stackFloat_70 * stackFloat_f8 + stackFloat_6c * stackFloat_ec
          ;
          stackFloat_cc = afStack_80[3] * stackFloat_100 + stackFloat_70 * stackFloat_f4 + stackFloat_6c * stackFloat_e8;
          stackFloat_c8 = afStack_80[3] * stackFloat_fc + stackFloat_70 * stackFloat_f0 + stackFloat_6c * stackFloat_e4;
          stackInt_b8 = stackInt_e0 + 1 + stackInt_5c;
          stackFloat_c4 = stackFloat_68 * stackFloat_104 + stackFloat_64 * stackFloat_f8 + stackFloat_60 * stackFloat_ec;
          stackFloat_c0 = stackFloat_68 * stackFloat_100 + stackFloat_64 * stackFloat_f4 + stackFloat_60 * stackFloat_e8;
          stackFloat_bc = stackFloat_68 * stackFloat_fc + stackFloat_64 * stackFloat_f0 + stackFloat_60 * stackFloat_e4;
          floatPtr13 = afStack_dc;
          floatPtr12 = afStack_28;
          for (intValue9 = 10; intValue9 != 0; intValue9 = intValue9 + -1) {
            *floatPtr12 = *floatPtr13;
            floatPtr13 = floatPtr13 + 1;
            floatPtr12 = floatPtr12 + 1;
          }
          if (1000 < stackInt_b8) {
            afStack_a8[2] = afStack_dc[2];
            afStack_a8[0] = afStack_dc[0];
            afStack_a8[1] = afStack_dc[1];
            if (((afStack_dc[0] != 0.0) || (afStack_dc[1] != 0.0)) || (afStack_dc[2] != 0.0)) {
              floatValue3 = 1.0 / SQRT(afStack_dc[2] * afStack_dc[2] +
                                 afStack_dc[1] * afStack_dc[1] + afStack_dc[0] * afStack_dc[0]);
              afStack_a8[0] = afStack_dc[0] * floatValue3;
              afStack_a8[1] = afStack_dc[1] * floatValue3;
              afStack_a8[2] = afStack_dc[2] * floatValue3;
            }
            stackFloat_130 = stackFloat_c0 * afStack_dc[2] - stackFloat_bc * afStack_dc[1];
            afStack_a8[3] = stackFloat_130;
            stackFloat_12c = -(stackFloat_c4 * afStack_dc[2] - stackFloat_bc * afStack_dc[0]);
            stackFloat_98 = stackFloat_12c;
            stackFloat_128 = stackFloat_c4 * afStack_dc[1] - stackFloat_c0 * afStack_dc[0];
            stackFloat_94 = stackFloat_128;
            stackFloat_120 = stackFloat_128 * afStack_a8[1] - stackFloat_12c * afStack_a8[2];
            stackFloat_90 = stackFloat_120;
            stackFloat_11c = -(stackFloat_128 * afStack_a8[0] - stackFloat_130 * afStack_a8[2]);
            stackFloat_8c = stackFloat_11c;
            stackFloat_118 = stackFloat_12c * afStack_a8[0] - stackFloat_130 * afStack_a8[1];
            stackFloat_88 = stackFloat_118;
            if (((stackFloat_130 != 0.0) || (stackFloat_12c != 0.0)) || (stackFloat_128 != 0.0)) {
              floatValue3 = 1.0 / SQRT(stackFloat_130 * stackFloat_130 +
                                 stackFloat_12c * stackFloat_12c + stackFloat_128 * stackFloat_128);
              afStack_a8[3] = stackFloat_130 * floatValue3;
              stackFloat_98 = stackFloat_12c * floatValue3;
              stackFloat_94 = stackFloat_128 * floatValue3;
            }
            if (((stackFloat_120 != 0.0) || (stackFloat_11c != 0.0)) || (stackFloat_118 != 0.0)) {
              floatValue3 = 1.0 / SQRT(stackFloat_118 * stackFloat_118 +
                                 stackFloat_11c * stackFloat_11c + stackFloat_120 * stackFloat_120);
              stackFloat_90 = stackFloat_120 * floatValue3;
              stackFloat_8c = stackFloat_11c * floatValue3;
              stackFloat_88 = stackFloat_118 * floatValue3;
            }
            floatPtr13 = afStack_a8;
            floatPtr12 = afStack_dc;
            for (intValue9 = 10; intValue9 != 0; intValue9 = intValue9 + -1) {
              *floatPtr12 = *floatPtr13;
              floatPtr13 = floatPtr13 + 1;
              floatPtr12 = floatPtr12 + 1;
            }
            stackInt_b8 = 0;
          }
          intValue9 = stackInt_124;
        }
        Weapon_Fire(group,self->object.task.parent,group + 0x150,group + 0x70,
                    &stackFloat_b4,afStack_28,self->wt,
                    self->ammoType,message->unk28);
        intValue10 = intValue10 + 1;
      } while (intValue10 < weapon_type->pellets);
    }
    Model_GetPoint((int *)(uintptr_t)(&stackDouble_58), (ModelTask *)(uintptr_t)(group), (int)(3));
    stackDouble_58 = stackDouble_58 + self->object.pos.x;
    stackDouble_50 = stackDouble_50 + self->object.pos.y;
    stackDouble_48 = stackDouble_48 + self->object.pos.z;
    if ((weapon_type->casing[0] != '\0') &&
       (intValue10 = Game_GetPlayer(0), intValue10 == (int32_t)self->object.task.parent)) {
      random = Game_GetRandom();
      intValue10 = Random_Int(random);
      stackFloat_114 = (float)intValue10 * 0.017453292;
      igi_store_subpiece32((void *)&((__typeof__((const void *)&(lStack_110))){(const void *)&(lStack_110)}), 0, intValue10);
      random = Game_GetRandom();
      intValue10 = Random_Int(random);
      stackFloat_12c = 0.0;
      stackFloat_128 = 0.0;
      intValue10 = ((intValue10 + 4) * 0x3e8000) / 0x1a5e0;
      lStack_110 = ((uint64_t)(((uint64_t)(igi_subpiece32((const void *)&(lStack_110), 4)) << 32) | ((uint64_t)(intValue10) & 0xFFFFFFFFULL)));
      stackFloat_130 = (float)intValue10;
      Matrix_SetRotY((Matrix *)(uintptr_t)(&stackFloat_104), (float)(-stackFloat_114));
      floatValue3 = stackFloat_104 * stackFloat_130 + stackFloat_100 * stackFloat_12c + stackFloat_fc * stackFloat_128;
      floatValue5 = stackFloat_f8 * stackFloat_130 + stackFloat_f4 * stackFloat_12c + stackFloat_f0 * stackFloat_128;
      floatValue4 = stackFloat_ec * stackFloat_130 + stackFloat_e8 * stackFloat_12c + stackFloat_e4 * stackFloat_128;
      stackFloat_120 = floatValue3 * self->object.matrix.m[0] +
                   floatValue5 * self->object.matrix.m[1] + floatValue4 * self->object.matrix.m[2];
      stackFloat_11c = floatValue3 * self->object.matrix.m[3] +
                   floatValue5 * self->object.matrix.m[4] + floatValue4 * self->object.matrix.m[5];
      stackFloat_118 = floatValue3 * self->object.matrix.m[6] +
                   floatValue5 * self->object.matrix.m[7] + floatValue4 * self->object.matrix.m[8];
      stackFloat_130 = stackFloat_120 + stackFloat_b4;
      stackFloat_12c = stackFloat_11c + stackFloat_b0;
      stackFloat_128 = stackFloat_118 + stackFloat_ac;
      random = Level_GetDynamic(&stackDouble_58,&stackFloat_130,(float *)(group + 0x70),(int32_t)igi_guest_addr(weapon_type->casing));
      GunCasing_New(random);
    }
    Model_GetPoint((int *)(uintptr_t)(&stackDouble_40), (ModelTask *)(uintptr_t)(group), (int)(2));
    stackDouble_40 = stackDouble_40 + self->object.pos.x;
    stackDouble_38 = stackDouble_38 + self->object.pos.y;
    stackDouble_30 = stackDouble_30 + self->object.pos.z;
    if (self->unk190 != 0) {
      uint32_t *sound_ref = (uint32_t *)igi_ptr((uintptr_t)self->unk190);
      intValue10 = (int32_t)(*sound_ref);
      if (intValue10 != 0) {
        Task_Delete((Task *)(uintptr_t)(intValue10));
      }
      TaskRef_Remove((Task **)igi_ptr((uintptr_t)self->unk190));
      self->unk190 = 0;
    }
    intValue10 = weapon_type->rate;
    self->burst = self->burst + 1;
    lStack_110 = (int64_t)ROUND((60.0 / (double)intValue10) * 30.0);
    self->cooldown = (int32_t)lStack_110;
    if ((self->ammoType != 0) && (0 < self->rounds) &&
        !igi_magz_mode()) {
      self->rounds = self->rounds - 1;
    }
    random = Screen_GetFrame();
    self->lastShot = (int32_t)random;
    self->recoil = igi_bits_float(0x42700000u);
    self->unk1A4 = (int32_t)0xfffffffeu;
    intValue10 = weapon_type->rate;
    self->unk19C = (int32_t)0xfffffff7u;
    igi_store_subpiece32((void *)&((__typeof__((const void *)&(lStack_110))){(const void *)&(lStack_110)}), 0, (int32_t)(int64_t)ROUND((60.0 / (double)intValue10) * 30.0));
    self->unk1A8 = (int32_t)lStack_110 / 3;
    igi_store_subpiece32((void *)&((__typeof__((const void *)&(lStack_110))){(const void *)&(lStack_110)}), 0, (int32_t)(int64_t)ROUND((60.0 / (double)weapon_type->rate) * 30.0));
    self->unk1A0 = (int32_t)lStack_110 / 10;
  }
  self->firing = message->trigger;
  if (message->trigger == '\0') {
    self->spin = 0.0f;
  }
  else {
    floatValue3 = self->spin + 0.022222223;
    self->spin = floatValue3;
    if (1.0 < floatValue3) {
      self->spin = igi_bits_float(0x3f800000u);
      return;
    }
  }
  return;

}
