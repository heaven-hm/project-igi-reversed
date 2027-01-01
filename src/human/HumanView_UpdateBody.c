/*
 * Project I.G.I. (2000) - decompiled function 00464BD0
 *
 * Name      : HumanView_UpdateBody
 * Module    : human
 * Signature : void HumanView_UpdateBody(HumanView * humanView, Human * human2)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanView_UpdateBody(HumanView * humanView, Human * human2)
{
  int32_t vector = (int32_t)igi_guest_addr((const void *)(humanView));
  GuestHumanView *vectorView = (GuestHumanView *)igi_ptr((uintptr_t)(vector));
  double human = (double)igi_guest_addr((const void *)(human2));
  GuestHuman *humanGuest = (GuestHuman *)igi_ptr((uintptr_t)(human));
  float * floatPtr1;
  float floatValue2;
  float floatValue3;
  float floatValue4;
  bool byteValue5;
  float floatValue6;
  double doubleValue7;
  char charValue8;
  uint32_t random;
  int32_t intValue10;
  uint64_t * uintPtr11;
  double * doublePtr12;
  float * floatPtr13;
  uint32_t * uintPtr14;
  double * doublePtr15;
  float * floatPtr16;
  long double floatValue17;
  long double floatValue18;
  float localVar_130;
  float localVar_12c;
  float localVar_128;
  double localVar_124;
  double localVar_11c;
  double localVar_114;
  float localVar_10c;
  float localVar_108;
  float localVar_104;
  float localVar_100;
  uint64_t localVar_fc;
  float localVar_f4;
  float localVar_f0;
  float localVar_ec;
  float localVar_e8;
  float localVar_e4;
  float localVar_e0;
  float localVar_dc;
  float localVar_d8;
  float localVar_d4;
  float localVar_d0;
  int32_t localVar_cc;
  double localVar_c8;
  double localVar_c0;
  double localVar_b8;
  uint64_t localVar_b0;
  uint64_t localVar_a8;
  uint64_t localVar_a0;
  float localVar_98;
  float localVar_94;
  float localVar_90;
  int32_t localVar_8c;
  double localVar_88;
  double localVar_80;
  double localVar_78;
  uint8_t localVar_70 [8];
  double localVar_68;
  double localVar_60;
  double localVar_58;
  int32_t localVar_18;
  double localVar_10;

  localVar_108 = 0.0;
  localVar_104 = 0.0;
  localVar_100 = 0.0;
  localVar_130 = 0.0;
  localVar_fc = (double)((uint64_t)(((uint64_t)(igi_subpiece32((const void *)&(localVar_fc), 4)) << 32) | ((uint64_t)(humanGuest->rotX + vectorView->pitch) & 0xFFFFFFFFULL)));
  localVar_10c = humanGuest->rotZ + vectorView->yaw;
  if (vectorView->shake != 0.0) {
    random = Game_GetRandom();
    floatValue17 = (long double)Random_Float((Random *)(uintptr_t)(random));
    localVar_fc = (double)((uint64_t)(((uint64_t)(igi_subpiece32((const void *)&(localVar_fc), 4)) << 32) | ((uint64_t)((float)((long double)vectorView->shakeAngle *
                                        (long double)vectorView->shake *
                                        ((floatValue17 - (long double)0.5) + (floatValue17 - (long double)0.5)) +
                                       (long double)(float)localVar_fc)) & 0xFFFFFFFFULL)));
    random = Game_GetRandom();
    floatValue17 = (long double)Random_Float((Random *)(uintptr_t)(random));
    localVar_130 = (float)((long double)vectorView->shakeAngle * (long double)vectorView->shake
                       * ((floatValue17 - (long double)0.5) + (floatValue17 - (long double)0.5)));
    random = Game_GetRandom();
    floatValue17 = (long double)Random_Float((Random *)(uintptr_t)(random));
    localVar_10c = (float)((long double)vectorView->shakeAngle * (long double)vectorView->shake
                        * ((floatValue17 - (long double)0.5) + (floatValue17 - (long double)0.5)) + (long double)localVar_10c);
  }
  floatPtr1 = (float *)(vector + 0xf8);
  Matrix_SetEuler((Matrix *)(uintptr_t)(floatPtr1), (float)((float)localVar_fc), (float)(localVar_130), (float)(localVar_10c));
  Human_GetEyePos((double *)(uintptr_t)(&localVar_124), (Human *)(uintptr_t)(human));
  localVar_128 = vectorView->lean[2];
  floatValue17 = (long double)localVar_128;
  localVar_130 = vectorView->lean[0];
  localVar_12c = vectorView->lean[1];
  if (vectorView->shake != 0.0) {
    random = Game_GetRandom();
    floatValue17 = (long double)Random_Float((Random *)(uintptr_t)(random));
    localVar_130 = (float)((long double)vectorView->shakeAmount * (long double)vectorView->shake
                        * ((floatValue17 - (long double)0.5) + (floatValue17 - (long double)0.5)) + (long double)localVar_130);
    random = Game_GetRandom();
    floatValue17 = (long double)Random_Float((Random *)(uintptr_t)(random));
    floatValue17 = (long double)vectorView->shakeAmount * (long double)vectorView->shake *
             ((floatValue17 - (long double)0.5) + (floatValue17 - (long double)0.5)) + (long double)localVar_128;
    if (0.0 <= vectorView->shake) {
      if ((0.0 < vectorView->shake) &&
         (floatValue2 = vectorView->shake - vectorView->shakeStep,
         vectorView->shake = floatValue2, floatValue2 < 0.0)) goto label_00464dd8;
    }
    else {
      floatValue2 = vectorView->shakeStep + vectorView->shake;
      vectorView->shake = floatValue2;
      if (0.0 < floatValue2) {
label_00464dd8:
        vectorView->shake = 0;
      }
    }
  }
  if (vectorView->dip != 0.0) {
    floatValue18 = (long double)fsin((long double)vectorView->dipPhase);
    floatValue17 = (long double)vectorView->dip * floatValue18 + floatValue17;
    localVar_100 = (float)((long double)vectorView->dip * (long double)0.075 * floatValue18);
    floatValue2 = vectorView->dipPhase + 0.20943952;
    vectorView->dipPhase = floatValue2;
    if (3.1415927 <= floatValue2) {
      vectorView->dip = 0;
    }
  }
  if (((localVar_130 != 0.0) || (localVar_12c != 0.0)) || (floatValue17 != (long double)0.0)) {
    floatValue2 = vectorView->cam.m[1];
    floatValue3 = *floatPtr1;
    floatValue6 = localVar_12c * vectorView->cam.m[4];
    floatValue4 = vectorView->cam.m[3];
    doublePtr12 = &localVar_124;
    doublePtr15 = &localVar_88;
    for (intValue10 = 6; intValue10 != 0; intValue10 = intValue10 + -1) {
      *(uint32_t *)doublePtr15 = *(uint32_t *)doublePtr12;
      doublePtr12 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr12 + 4));
      doublePtr15 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr15 + 4));
    }
    localVar_b0 = (double)(localVar_130 * floatValue3 + localVar_12c * floatValue2 + (float)localVar_124);
    localVar_12c = human;
    localVar_a8 = (double)(localVar_130 * floatValue4 + floatValue6 + (float)localVar_11c);
    localVar_a0 = (double)(floatValue17 + (long double)localVar_114);
    random = Game_GetEvent8(&localVar_130,0xffffffff,1);
    random = Game_GetWorld(localVar_70,&localVar_88,&localVar_b0,1,random);
    Coll_LinesEx(random);
    if (localVar_18 == 0) {
      uintPtr11 = &localVar_b0;
      doublePtr12 = &localVar_124;
      for (intValue10 = 6; intValue10 != 0; intValue10 = intValue10 + -1) {
        *(uint32_t *)doublePtr12 = *(uint32_t *)uintPtr11;
        uintPtr11 = (uint64_t *)((int32_t)uintPtr11 + 4);
        doublePtr12 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr12 + 4));
      }
    }
    else {
      localVar_c8 = localVar_68 - localVar_88;
      localVar_c0 = localVar_60 - localVar_80;
      localVar_b8 = localVar_58 - localVar_78;
      floatValue17 = (long double)Vec3d_Length((const Vec3d *)(uintptr_t)(&localVar_c8));
      localVar_fc = (double)floatValue17;
      Vec3d_Normalize((Vec3d *)(uintptr_t)(&localVar_c8));
      doubleValue7 = localVar_fc - 204.8;
      if (doubleValue7 < 0.0) {
        doubleValue7 = 0.0;
      }
      localVar_c8 = doubleValue7 * localVar_c8;
      localVar_c0 = doubleValue7 * localVar_c0;
      localVar_124 = localVar_c8 + localVar_88;
      localVar_11c = localVar_c0 + localVar_80;
      localVar_114 = doubleValue7 * localVar_b8 + localVar_78;
    }
  }
  doublePtr12 = &localVar_124;
  uintPtr14 = (uint32_t *)(vector + 0xe0);
  for (intValue10 = 6; intValue10 != 0; intValue10 = intValue10 + -1) {
    *uintPtr14 = *(uint32_t *)doublePtr12;
    doublePtr12 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr12 + 4));
    uintPtr14 = uintPtr14 + 1;
  }
  if (vectorView->inWorld == '\0') goto label_00465240;
  floatValue2 = vectorView->cam.m[1];
  floatValue3 = vectorView->cam.m[4];
  localVar_130 = (float)(vector + 0x100);
  localVar_128 = vectorView->cam.m[7] * 2048.0;
  doublePtr12 = &localVar_124;
  doublePtr15 = &localVar_88;
  for (intValue10 = 6; intValue10 != 0; intValue10 = intValue10 + -1) {
    *(uint32_t *)doublePtr15 = *(uint32_t *)doublePtr12;
    doublePtr12 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr12 + 4));
    doublePtr15 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr15 + 4));
  }
  localVar_b0 = (double)(floatValue2 * 2048.0 + (float)localVar_124);
  localVar_12c = human;
  localVar_a8 = (double)(floatValue3 * 2048.0 + (float)localVar_11c);
  localVar_a0 = (double)(localVar_128 + (float)localVar_114);
  random = Game_GetEvent8(&localVar_130,0xffffffff);
  random = Game_GetWorld(localVar_70,&localVar_88,&localVar_b0,1,random);
  Coll_Lines(random);
  if (localVar_18 == 0) {
    vectorView->duck = 0;
  }
  else {
    vectorView->duck = (float)-((long double)2048.0 - (long double)localVar_10);
  }
  byteValue5 = vectorView->duck <= vectorView->duckNow;
  if (vectorView->duck == 0.0) {
    if (byteValue5) {
      if ((vectorView->duck < vectorView->duckNow) &&
         (floatValue2 = vectorView->duckNow - 75.85185, vectorView->duckNow = floatValue2,
         floatValue2 < vectorView->duck)) {
        *(uint32_t *)(vector + 0x324) = *(uint32_t *)(vector + 800);
      }
    }
    else {
      floatValue2 = vectorView->duckNow + 75.85185;
      vectorView->duckNow = floatValue2;
      if (vectorView->duck < floatValue2) {
label_004651ec:
        *(uint32_t *)(vector + 0x324) = *(uint32_t *)(vector + 800);
      }
    }
  }
  else if (byteValue5) {
    if ((vectorView->duck < vectorView->duckNow) &&
       (floatValue2 = vectorView->duckNow - 113.77778, vectorView->duckNow = floatValue2,
       floatValue2 < vectorView->duck)) goto label_004651ec;
  }
  else {
    floatValue2 = vectorView->duckNow + 113.77778;
    vectorView->duckNow = floatValue2;
    if (vectorView->duck < floatValue2) {
      *(uint32_t *)(vector + 0x324) = *(uint32_t *)(vector + 800);
    }
  }
  localVar_12c = vectorView->duckNow;
  localVar_108 = localVar_12c * vectorView->cam.m[1];
  localVar_104 = localVar_12c * vectorView->cam.m[4];
  localVar_fc = (double)((uint64_t)(((uint64_t)(localVar_104) << 32) | ((uint64_t)((float)localVar_fc) & 0xFFFFFFFFULL)));
  localVar_f4 = localVar_12c * vectorView->cam.m[7];
  localVar_100 = localVar_f4 + localVar_100;
label_00465240:
  charValue8 = HumanView_WeaponAtTarget((HumanView *)(uintptr_t)(vector));
  if (charValue8 == '\0') {
    if (vectorView->weaponPitchTarget <= vectorView->weaponPitch) {
      if ((vectorView->weaponPitchTarget < vectorView->weaponPitch) &&
         (floatValue2 = vectorView->weaponPitch - vectorView->weaponPitchSpeed,
         vectorView->weaponPitch = floatValue2, floatValue2 < vectorView->weaponPitchTarget)) {
        *(uint32_t *)(vector + 0x1cc) = *(uint32_t *)(vector + 0x1d0);
      }
    }
    else {
      floatValue2 = vectorView->weaponPitchSpeed + vectorView->weaponPitch;
      vectorView->weaponPitch = floatValue2;
      if (vectorView->weaponPitchTarget < floatValue2) {
        *(uint32_t *)(vector + 0x1cc) = *(uint32_t *)(vector + 0x1d0);
      }
    }
    if (vectorView->weaponYawTarget <= vectorView->weaponYaw) {
      if ((vectorView->weaponYawTarget < vectorView->weaponYaw) &&
         (floatValue2 = vectorView->weaponYaw - vectorView->weaponYawSpeed,
         vectorView->weaponYaw = floatValue2, floatValue2 < vectorView->weaponYawTarget)) {
        *(uint32_t *)(vector + 0x1d8) = *(uint32_t *)(vector + 0x1dc);
      }
    }
    else {
      floatValue2 = vectorView->weaponYawSpeed + vectorView->weaponYaw;
      vectorView->weaponYaw = floatValue2;
      if (vectorView->weaponYawTarget < floatValue2) {
        *(uint32_t *)(vector + 0x1d8) = *(uint32_t *)(vector + 0x1dc);
      }
    }
  }
  if (vectorView->inWorld != '\0') {
    Matrix_SetEuler
              ((Matrix *)(uintptr_t)(&localVar_f0), (float)(*(uint32_t *)(vector + 0x1cc)), (float)(0), (float)(*(uint32_t *)(vector + 0x1d8)));
    if (vectorView->zoomed != 0) {
      Matrix_SetRotX((Matrix *)(uintptr_t)(&localVar_f0), (float)(0xbfc90fdb));
    }
    localVar_b0 = (double)((uint64_t)(((uint64_t)(localVar_d4 * vectorView->cam.m[2] +
                                localVar_ec * *floatPtr1 + localVar_e0 * vectorView->cam.m[1]) << 32) | ((uint64_t)(localVar_d8 * vectorView->cam.m[2] +
                                localVar_f0 * *floatPtr1 + localVar_e4 * vectorView->cam.m[1]) & 0xFFFFFFFFULL)));
    localVar_a8 = (double)((uint64_t)(((uint64_t)(localVar_f0 * vectorView->cam.m[3] +
                                localVar_d8 * vectorView->cam.m[5] +
                                localVar_e4 * vectorView->cam.m[4]) << 32) | ((uint64_t)(localVar_d0 * vectorView->cam.m[2] +
                                localVar_e8 * *floatPtr1 + localVar_dc * vectorView->cam.m[1]) & 0xFFFFFFFFULL)));
    localVar_a0 = (double)((uint64_t)(((uint64_t)(localVar_e8 * vectorView->cam.m[3] +
                                localVar_d0 * vectorView->cam.m[5] +
                                localVar_dc * vectorView->cam.m[4]) << 32) | ((uint64_t)(localVar_ec * vectorView->cam.m[3] +
                                localVar_d4 * vectorView->cam.m[5] +
                                localVar_e0 * vectorView->cam.m[4]) & 0xFFFFFFFFULL)));
    localVar_98 = localVar_e4 * vectorView->cam.m[7] +
               localVar_f0 * vectorView->cam.m[6] + localVar_d8 * vectorView->cam.m[8];
    localVar_94 = localVar_e0 * vectorView->cam.m[7] +
               localVar_ec * vectorView->cam.m[6] + localVar_d4 * vectorView->cam.m[8];
    floatPtr1 = (float *)(vector + 0x78);
    localVar_8c = *(int32_t *)(vector + 0x11c) + 1 + localVar_cc;
    vectorView->rotDirty = 1;
    localVar_90 = localVar_dc * vectorView->cam.m[7] +
               localVar_e8 * vectorView->cam.m[6] + localVar_d0 * vectorView->cam.m[8];
    floatPtr13 = (float *)&localVar_b0;
    floatPtr16 = floatPtr1;
    for (intValue10 = 10; intValue10 != 0; intValue10 = intValue10 + -1) {
      *floatPtr16 = *floatPtr13;
      floatPtr13 = floatPtr13 + 1;
      floatPtr16 = floatPtr16 + 1;
    }
    floatPtr13 = (float *)(vector + 0x1f0);
    BoneObj_GetRootMotion((float *)(uintptr_t)(floatPtr13), (float *)(uintptr_t)(vector + 0x1fc), (BoneObj *)(uintptr_t)(vector + 0x68));
    *(uint32_t *)(vector + 0x20c) = 0xffffffff;
    BoneObj_GetEvents(vector + 0x208,vector + 0x68);
    if (*(int32_t *)(vector + 0x20c) != -1) {
      localVar_12c = vectorView->rot.m[3] * *(float *)(vector + 0x218) +
                  vectorView->rot.m[4] * *(float *)(vector + 0x21c) +
                  vectorView->rot.m[5] * *(float *)(vector + 0x220);
      localVar_128 = vectorView->rot.m[6] * *(float *)(vector + 0x218) +
                  vectorView->rot.m[7] * *(float *)(vector + 0x21c) +
                  vectorView->rot.m[8] * *(float *)(vector + 0x220);
      localVar_124 = (double)(*(float *)(vector + 0x218) * *floatPtr1 +
                           vectorView->rot.m[1] * *(float *)(vector + 0x21c) +
                           vectorView->rot.m[2] * *(float *)(vector + 0x220) +
                          (float)*(double *)(vector + 0x20));
      localVar_11c = (double)(localVar_12c + (float)*(double *)(vector + 0x28));
      localVar_114 = (double)(localVar_128 + (float)*(double *)(vector + 0x30));
      AnimTrigger_Fire((int)(*(int32_t *)(vector + 0x20c)), (void *)(uintptr_t)(vector), (void *)(uintptr_t)(&localVar_124));
    }
    HumanView_GetEye((double *)(uintptr_t)(&localVar_124), (HumanView *)(uintptr_t)(humanGuest->view));
    localVar_12c = vectorView->rot.m[3] * *floatPtr13 +
                vectorView->rot.m[4] * vectorView->weaponPos[1] +
                vectorView->rot.m[5] * vectorView->weaponPos[2];
    localVar_128 = vectorView->rot.m[6] * *floatPtr13 +
                vectorView->rot.m[7] * vectorView->weaponPos[1] +
                vectorView->rot.m[8] * vectorView->weaponPos[2];
    localVar_124 = (double)(localVar_108 +
                        *floatPtr1 * *floatPtr13 +
                        vectorView->rot.m[1] * vectorView->weaponPos[1] +
                        vectorView->rot.m[2] * vectorView->weaponPos[2] + (float)localVar_124)
    ;
    localVar_11c = (double)(localVar_104 + localVar_12c + (float)localVar_11c);
    localVar_114 = (double)(localVar_100 + localVar_128 + (float)localVar_114);
    random = Game_GetWorld(vector,&localVar_124,*(uint32_t *)(vector + 0xa0));
    DynCube_Move(random);
  }
  return;

}
