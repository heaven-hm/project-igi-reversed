/*
 * Project I.G.I. (2000) - decompiled function 00474190
 *
 * Name      : StationaryGun_RunHandler
 * Module    : world
 * Signature : void StationaryGun_RunHandler(StatGun * statGun)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void StationaryGun_RunHandler(StatGun * statGun)
{
  int32_t object = (int32_t)igi_guest_addr((const void *)(statGun));
  GuestStatGun *self = (GuestStatGun *)igi_ptr((uintptr_t)(statGun));
  float floatValue1;
  int32_t * ptrVal2;
  float floatValue3;
  int32_t frames;
  uint32_t frames2;
  uint32_t uintValue6;
  uint32_t * uintPtr7;

  frames = Flow_GetFrames();
  if (self->lastTick != frames) {
    frames2 = Flow_GetFrames();
    frames = (int32_t)self->user;
    self->lastTick = (int32_t)frames2;
    if (frames == 0) {
      floatValue1 = self->minPitch * 0.017453292;
      if (floatValue1 <= self->pitch) {
        if ((floatValue1 < self->pitch) &&
           (floatValue3 = self->pitch - 0.08726647, self->pitch = floatValue3,
           floatValue3 < floatValue1)) {
          self->pitch = floatValue1;
        }
      }
      else {
        floatValue3 = self->pitch + 0.08726647;
        self->pitch = floatValue3;
        if (floatValue1 < floatValue3) {
          self->pitch = floatValue1;
        }
      }
      StationaryGun_Fire((StatGun *)(uintptr_t)(object), (char)(0));
    }
    else {
      GuestHuman *human = (GuestHuman *)igi_ptr((uintptr_t)(uint32_t)frames);
      self->pitch = human->input[1] * 3.1415927 + self->pitch;
      self->yaw = -(human->input[0] * 3.1415927) + self->yaw;
      StationaryGun_Clamp((StatGun *)(uintptr_t)(object));
      floatValue1 = human->input[6];
      self->outPitch = self->pitch + self->recoilPitch;
      self->outYaw = self->yaw + self->recoilYaw;
      self->recoilPitch = self->recoilPitch * 0.9;
      self->recoilYaw = self->recoilYaw * 0.9;
      StationaryGun_Fire((StatGun *)(uintptr_t)(object), (char)(floatValue1 != 0.0));
    }
    StationaryGun_Aim((StatGun *)(uintptr_t)((StatGun *)(object)));
    uintPtr7 = *(uint32_t **)(object + 8);
    if ((*uintPtr7 != 0) && (uintPtr7 != (uint32_t *)0x0)) {
      do {
        ptrVal2 = (int32_t *)*uintPtr7;
        if (ptrVal2 == (int32_t *)0x0) {
          uintValue6 = 0;
        }
        else {
          uintValue6 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
        }
        (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue6;
        globalData_00afa7e0 = globalData_00afa7e0 + 1;
        if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr7[7] * 4) != (CodePointer *)0x0) {
          (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr7[7] * 4))(uintPtr7);
        }
        uintPtr7 = *(uint32_t **)(&globalData_00afa6dc + globalData_00afa7e0 * 4);
        globalData_00afa7e0 = globalData_00afa7e0 + -1;
      } while (uintPtr7 != (uint32_t *)0x0);
    }
  }
  return;

}
