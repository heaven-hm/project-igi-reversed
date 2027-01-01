/*
 * Project I.G.I. (2000) - decompiled function 00412F80
 *
 * Name      : HumanPlayer_FenceHandler
 * Module    : human
 * Signature : void HumanPlayer_FenceHandler(HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 0.667, confidence 5/6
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

void HumanPlayer_FenceHandler(HumanPlayer * humanPlayer)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  float * floatPtr1;
  float floatValue2;
  char charValue3;
  uint32_t random;
  long double floatValue5;

  floatPtr1 = (float *)(human + 0x254);
  charValue3 = PlayerXPHit();
  if ((charValue3 == '\0') && (humanView->fenceTimer == 0)) {
    humanView->human.damage.hitZone = 0xd;
    HumanDamage_GetZone(floatPtr1,0xd);
    floatValue2 = _globalData_0056e208;
    humanView->fenceTimer = 0x2d;
    floatValue2 = floatValue2 * humanView->human.damage.part[13].mult;
    humanView->human.damage.part[13].damage = floatValue2 + humanView->human.damage.part[13].damage;
    *floatPtr1 = floatValue2 + *floatPtr1;
    HumanView_Shake(humanView->human.view,0x434ccccd,0x3c567750,0x2d);
    random = Game_GetRandom();
    floatValue5 = (long double)Random_Float((Random *)(uintptr_t)(random));
    humanView->hitFlash[0] = (float)((floatValue5 + (long double)1.0) * (long double)0.4);
    random = Game_GetRandom();
    floatValue5 = (long double)Random_Float((Random *)(uintptr_t)(random));
    humanView->hitFlash[1] = (float)((floatValue5 + (long double)1.0) * (long double)0.4);
    random = Game_GetRandom();
    floatValue5 = (long double)Random_Float((Random *)(uintptr_t)(random));
    humanView->hitFlash[2] = (float)((floatValue5 + (long double)1.0) * (long double)0.4);
    random = Game_GetRandom();
    floatValue5 = (long double)Random_Float((Random *)(uintptr_t)(random));
    humanView->hitFlash[3] = (float)((floatValue5 + (long double)1.0) * (long double)0.4);
    if (*floatPtr1 < humanView->human.damage.max) {
      Sound_Play(humanView->human.view,string_elfence_spark1_00539114);
    }
  }
  return;

}
