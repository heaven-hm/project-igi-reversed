/*
 * Project I.G.I. (2000) - decompiled function 004553E0
 *
 * Name      : SoldierFemale_HitHandler
 * Module    : human
 * Signature : void SoldierFemale_HitHandler(Soldier * soldier, SoldierHit * soldierHit)
 * Evidence  : CFG gate PASS, structural score 0.8, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void SoldierFemale_HitHandler(Soldier * soldier, SoldierHit * soldierHit)
{
  double human = (double)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  uint32_t * hit = (uint32_t *)igi_ptr((uintptr_t)(soldierHit));
  float * floatPtr1;
  char charValue2;
  int32_t intValue3;
  GuestSoldierFemale *intValue3View = (GuestSoldierFemale *)igi_ptr((uintptr_t)(intValue3));
  int32_t hitZone;
  uint32_t uintValue5;
  uint8_t stackBytes_34 [24];
  uint32_t stackUint_1c;
  uint32_t stackUint_18;
  uint32_t stackUint_14;
  uint8_t * stackUintPtr_c;
  uint32_t stackUint_8;
  uint32_t stackUint_4;

  intValue3 = (int32_t)human;
  charValue2 = '\0';
  hitZone = humanView->human.ai;
  floatPtr1 = (float *)(uintptr_t)(int64_t)(((int32_t)human + 0x254));
  if ((hitZone == 0) || (charValue2 = *(char *)(hitZone + 0x3abd), *(char *)(hitZone + 0x3abc) == '\0')) {
    hitZone = Human_GetHitZone((Human *)(uintptr_t)(human), (HumanHit *)(uintptr_t)(hit));
    humanView->human.damage.hitZone = hitZone;
    HumanDamage_GetZone(floatPtr1,hitZone);
    if (((hitZone == 0xf) || (hitZone == 0x10)) && (charValue2 != '\0')) {
      human = (float)hit[1];
    }
    else {
      human = *(float *)(uintptr_t)(int64_t)(((int32_t)human + 0x264 + hitZone * 8)) * (float)hit[1];
    }
    *(float *)(intValue3 + 0x260 + hitZone * 8) = human + *(float *)(intValue3 + 0x260 + hitZone * 8);
    *floatPtr1 = human + *floatPtr1;
    Human_Bleed(intValue3,hit + 2,*hit);
    human = human + intValue3View->hitSum;
    uintValue5 = intValue3View->soldier.human.sm.input;
    intValue3View->hitSum = human;
    if (intValue3View->soldier.human.damage.max <= *floatPtr1) {
      intValue3View->deathDir[0] = (double)(float)hit[2];
      intValue3View->deathDir[1] = (double)(float)hit[3];
      intValue3View->deathDir[2] = (double)(float)hit[4];
      if (*(int32_t *)(hit[6] + 0x610) == 2) {
        intValue3View->deathKind = 1;
      }
      else {
        intValue3View->deathKind = 2;
      }
      uintValue5 = uintValue5 | 0x20000;
      intValue3View->soldier.human.dead = 1;
    }
    else {
      if (intValue3View->hitLimit < human) {
        intValue3View->hitSum = 0;
      }
      Human_SayTimed((Human *)(uintptr_t)(intValue3), (const char *)(uintptr_t)(string_ai_hit_0053e690), (int)(3));
    }
    intValue3View->soldier.human.sm.input = uintValue5;
  }
  stackUint_8 = hit[5];
  stackUintPtr_c = stackBytes_34;
  stackUint_1c = 0xf;
  stackUint_18 = 1;
  stackUint_14 = 0;
  stackUint_4 = stackUint_8;
  HumanAI_Send((Task *)(uintptr_t)(intValue3View->soldier.human.ai), (AIMessage *)(uintptr_t)(&stackUint_1c));
  return;

}
