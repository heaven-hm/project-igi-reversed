/*
 * Project I.G.I. (2000) - decompiled function 00441BF0
 *
 * Name      : SCameraLens_Track
 * Module    : scameralens
 * Signature : void SCameraLens_Track(SCameraLens * sCameraLens)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scameralens.h"
#include "../us_guest_types.h"

void SCameraLens_Track(SCameraLens * sCameraLens)
{
  GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  float floatValue1;
  int16_t shortValue2;
  int32_t intValue3;
  float floatValue4;
  float floatValue5;
  uint32_t * uintPtr6;
  uint32_t * uintPtr7;
  int32_t intValue8;
  double * doublePtr9;
  double ** doublePtrPtr10;
  long double floatValue11;
  long double floatValue12;
  double * apdStack_64 [5];
  char * stackCharPtr_50;
  uint32_t localVar_3c;
  double localVar_30;
  double localVar_28;
  double localVar_20;
  double localVar_18;
  double localVar_10;
  double localVar_8;

  GuestSCamera *scamera = (GuestSCamera *)igi_ptr((uintptr_t)(lens->camera));
  floatValue4 = lens->yaw;
  stackCharPtr_50 = (char *)0x0;
  scamera->detect = 0;
  scamera->alarm = 0;
  uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)lens->seenAlarm);
  for (uintPtr7 = (uint32_t *)igi_ptr((uintptr_t)*(const uint32_t *)igi_ptr((uintptr_t)lens->seenAlarm));
      uintPtr7 != (uint32_t *)0x0; uintPtr7 = (uint32_t *)igi_ptr((uintptr_t)*(const uint32_t *)uintPtr7)) {
    if (*(char *)igi_ptr((uintptr_t)((intptr_t)uintPtr6 + 0x29)) != '\0') {
      stackCharPtr_50 = *(char **)uintPtr6[2];
      scamera->alarm = 1;
      break;
    }
    uintPtr6 = uintPtr7;
  }
  uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)lens->seen);
  for (uintPtr7 = (uint32_t *)igi_ptr((uintptr_t)*(const uint32_t *)igi_ptr((uintptr_t)lens->seen));
      uintPtr7 != (uint32_t *)0x0; uintPtr7 = (uint32_t *)igi_ptr((uintptr_t)*(const uint32_t *)uintPtr7)) {
    if (*(char *)igi_ptr((uintptr_t)((intptr_t)uintPtr6 + 0x29)) != '\0') {
      stackCharPtr_50 = *(char **)uintPtr6[2];
      scamera->alarm = 0;
      break;
    }
    uintPtr6 = uintPtr7;
  }
  if (stackCharPtr_50 != (char *)0x0) {
    if ((char *)lens->target != stackCharPtr_50) {
      lens->target = stackCharPtr_50;
      if (scamera->alarm == 0) {
        scamera->detectTime = 0x5a;
      }
      else {
        scamera->detectTime = 0;
      }
    }
    if (scamera->detectTime != 0) {
      scamera->detectTime = scamera->detectTime + -1;
    }
    if (scamera->detectTime == 0) {
      scamera->detect = 1;
    }
    apdStack_64[4] = &localVar_30;
    apdStack_64[3] = (double *)0x441ccb;
    SCameraLens_GetTargetPos((Vec3d *)(uintptr_t)((Vec3d *)0), (Task *)(uintptr_t)((Task *)0));
    localVar_30 = localVar_30 - lens->object.pos.x;
    localVar_28 = localVar_28 - lens->object.pos.y;
    localVar_20 = localVar_20 - lens->object.pos.z;
    localVar_18 = (double)lens->object.matrix.m[0] * localVar_30 +
               (double)lens->object.matrix.m[3] * localVar_28 +
               (double)lens->object.matrix.m[6] * localVar_20;
    localVar_10 = (double)lens->object.matrix.m[1] * localVar_30 +
               (double)lens->object.matrix.m[4] * localVar_28 +
               (double)lens->object.matrix.m[7] * localVar_20;
    localVar_8 = (double)lens->object.matrix.m[2] * localVar_30 +
              (double)lens->object.matrix.m[5] * localVar_28 +
              (double)lens->object.matrix.m[8] * localVar_20;
    doublePtr9 = &localVar_18;
    doublePtrPtr10 = apdStack_64;
    for (intValue8 = 6; intValue8 != 0; intValue8 = intValue8 + -1) {
      *doublePtrPtr10 = (double *)(uintptr_t)(int64_t)(*(uint32_t *)doublePtr9);
      doublePtr9 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr9 + 4));
      doublePtrPtr10 = doublePtrPtr10 + 1;
    }
    floatValue11 = (long double)Vec3d_YawAngle();
    floatValue12 = floatValue11;
    if (floatValue11 < (long double)0.0) {
      floatValue12 = -floatValue11;
    }
    if ((long double)0.08726647 < floatValue12) {
      if ((long double)-0.01308997 <= floatValue11) {
        if ((long double)0.01308997 < floatValue11) {
          floatValue11 = (long double)0.01308997;
        }
      }
      else {
        floatValue11 = (long double)-0.01308997;
      }
      floatValue11 = floatValue11 + (long double)lens->yaw;
      floatValue1 = (float)floatValue11;
      lens->yaw = (float)floatValue11;
      floatValue5 = (float)-(int32_t)scamera->yawMin * 0.017453292;
      if (floatValue5 <= floatValue1) {
        floatValue5 = (float)(int32_t)scamera->yawMax * 0.017453292;
        if (floatValue5 < floatValue1) {
          lens->yaw = floatValue5;
        }
      }
      else {
        lens->yaw = floatValue5;
      }
    }
    goto label_00441fb1;
  }
  scamera->detectTime = 0;
  if (lens->target != 0) {
    lens->target = 0;
    lens->lost = 0x3c;
  }
  if (lens->lost != 0) {
    lens->lost = lens->lost + -1;
  }
  if (lens->lost != 0) goto label_00441fb1;
  if (lens->dir == 0) {
    shortValue2 = scamera->yawMax;
    lens->dir = 1;
    lens->yawTarget = (float)(int32_t)shortValue2 * 0.017453292;
  }
  if (lens->wait != 0) {
    lens->wait = lens->wait + -1;
    goto label_00441fb1;
  }
  if (lens->yawTarget <= lens->yaw) {
    if ((lens->yawTarget < lens->yaw) &&
       (floatValue1 = lens->yaw -
                (float)(int32_t)scamera->turnSpeed * 0.017453292 * 0.033333335,
       lens->yaw = floatValue1, floatValue1 < lens->yawTarget)) goto label_00441f16;
  }
  else {
    floatValue1 = (float)(int32_t)scamera->turnSpeed * 0.017453292 * 0.033333335 +
            lens->yaw;
    lens->yaw = floatValue1;
    if (lens->yawTarget < floatValue1) {
label_00441f16:
      lens->yaw = lens->yawTarget;
    }
  }
  if (lens->yaw == lens->yawTarget) {
    localVar_3c = (uint32_t)(int64_t)ROUND(scamera->wait * 30.0);
    lens->wait = localVar_3c;
    if (lens->dir == -1) {
      shortValue2 = scamera->yawMax;
      lens->dir = 1;
      lens->yawTarget = (float)(int32_t)shortValue2 * 0.017453292;
    }
    else {
      shortValue2 = scamera->yawMin;
      lens->dir = 0xffffffff;
      lens->yawTarget = (float)-(int32_t)shortValue2 * 0.017453292;
    }
  }
label_00441fb1:
  stackCharPtr_50 = lens->moveSound;
  if (floatValue4 == lens->yaw) {
    if (stackCharPtr_50 != (char *)0x0) {
      apdStack_64[4] = (double *)0x442003;
      Sound_Stop();
      lens->moveSound = 0;
    }
  }
  else if (stackCharPtr_50 == (char *)0x0) {
    stackCharPtr_50 = string_camera_move_0053c628;
    apdStack_64[4] = (double *)lens;
    apdStack_64[3] = (double *)0x441fd7;
    apdStack_64[4] = (double *)Sound_Play();
    lens->moveSound = apdStack_64[4];
    if (apdStack_64[4] != (double *)0x0) {
      stackCharPtr_50 = (char *)&lens->object.pos.x;
      apdStack_64[3] = (double *)0x441fee;
      Sound_SetPos((Task *)(uintptr_t)((Task *)0), (Vec3d *)(uintptr_t)((Vec3d *)0));
      return;
    }
  }
  return;

}
