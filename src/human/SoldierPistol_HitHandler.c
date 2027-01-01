/*
 * Project I.G.I. (2000) - decompiled function 0045A230
 *
 * Name      : SoldierPistol_HitHandler
 * Module    : human
 * Signature : void SoldierPistol_HitHandler(Soldier * soldier, SoldierHit * soldierHit)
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

void SoldierPistol_HitHandler(Soldier * soldier, SoldierHit * soldierHit)
{
  double human = (double)igi_guest_addr((const void *)(soldier));
  GuestSoldier *humanView = (GuestSoldier *)igi_ptr((uintptr_t)(human));
  uint32_t * hit = (uint32_t *)igi_ptr((uintptr_t)(soldierHit));
  float * floatPtr1;
  char charValue2;
  uint32_t uintValue3;
  int32_t intValue4;
  GuestHumanSoldier *intValue4View = (GuestHumanSoldier *)igi_ptr((uintptr_t)(intValue4));
  uint32_t * uintPtr5;
  int32_t hitZone;
  uint8_t stackBytes_34 [24];
  uint32_t stackUint_1c;
  uint32_t stackUint_18;
  uint32_t stackUint_14;
  uint8_t * stackUintPtr_c;
  uint32_t stackUint_8;
  uint32_t stackUint_4;

  uintPtr5 = hit;
  intValue4 = (int32_t)human;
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
    *(float *)(intValue4 + 0x260 + hitZone * 8) = human + *(float *)(intValue4 + 0x260 + hitZone * 8);
    *floatPtr1 = human + *floatPtr1;
    Human_Bleed(intValue4,hit + 2,*hit);
    human = human + intValue4View->hitSum;
    uintValue3 = intValue4View->soldier.human.sm.input;
    intValue4View->hitSum = human;
    if (intValue4View->soldier.human.damage.max <= *floatPtr1) {
      intValue4View->deathDir[0] = (double)(float)hit[2];
      intValue4View->deathDir[1] = (double)(float)hit[3];
      intValue4View->deathDir[2] = (double)(float)hit[4];
      if (*(int32_t *)(hit[6] + 0x610) == 2) {
        intValue4View->deathKind = 1;
      }
      else {
        intValue4View->deathKind = 2;
      }
      hit = (uint32_t *)(uintValue3 | 0x20000);
      intValue4View->soldier.human.dead = 1;
    }
    else {
      hit = (uint32_t *)uintValue3;
      if (intValue4View->hitLimit < human) {
        hit = (uint32_t *)(uintValue3 | 0x10000);
        intValue4View->hitSum = 0;
      }
      Human_SayTimed((Human *)(uintptr_t)(intValue4), (const char *)(uintptr_t)(string_ai_hit_0053e690), (int)(3));
    }
    *(uint32_t **)(intValue4 + 0x2f4) = hit;
  }
  stackUint_8 = uintPtr5[5];
  stackUintPtr_c = stackBytes_34;
  stackUint_1c = 0xf;
  stackUint_18 = 1;
  stackUint_14 = 0;
  stackUint_4 = stackUint_8;
  HumanAI_Send((Task *)(uintptr_t)(intValue4View->soldier.human.ai), (AIMessage *)(uintptr_t)(&stackUint_1c));
  return;

}
