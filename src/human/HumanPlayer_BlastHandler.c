/*
 * Project I.G.I. (2000) - decompiled function 00412990
 *
 * Name      : HumanPlayer_BlastHandler
 * Module    : human
 * Signature : void HumanPlayer_BlastHandler(HumanPlayer * humanPlayer, HumanBlast * humanBlast)
 * Evidence  : CFG gate PASS, structural score 0.545, confidence 5/6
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

void HumanPlayer_BlastHandler(HumanPlayer * humanPlayer, HumanBlast * humanBlast)
{
  double human = (double)igi_guest_addr((const void *)(humanPlayer));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));
  int32_t entry = (int32_t)igi_guest_addr((const void *)(humanBlast));
  GuestBody *entryView = (GuestBody *)igi_ptr((uintptr_t)(entry));
  float * floatPtr1;
  double * doublePtr2;
  int32_t intValue3;
  int32_t intValue4;
  GuestHumanPlayer *intValue4View = (GuestHumanPlayer *)igi_ptr((uintptr_t)(intValue4));
  char charValue5;
  int32_t * ptrVal6;
  uint32_t random;
  long double floatValue8;
  long double floatValue9;
  long double floatValue10;
  float stackFloat_38;
  double stackDouble_30;
  double stackDouble_28;
  double stackDouble_20;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  intValue4 = (int32_t)human;
  floatPtr1 = (float *)(uintptr_t)(int64_t)(((int32_t)human + 0x254));
  if (humanView->human.active == '\0') {
    return;
  }
  ptrVal6 = (int32_t *)Profile_GetActive();
  if (ptrVal6 == (int32_t *)0x0) {
    Warning_Show((const char *)(uintptr_t)(string_No_active_playerprofile_found_00538484));
    return;
  }
  HumanView_GetEye((double *)(uintptr_t)(&stackDouble_18), (HumanView *)(uintptr_t)(humanView->human.view));
  doublePtr2 = *(double **)(entry + 4);
  stackDouble_30 = stackDouble_18 - *doublePtr2;
  stackDouble_28 = stackDouble_10 - doublePtr2[1];
  stackDouble_20 = stackDouble_8 - doublePtr2[2];
  floatValue8 = (long double)Vec3d_Length((const Vec3d *)(uintptr_t)(&stackDouble_30));
  if ((floatValue8 < ((long double)entryView->invInertia[1] + (long double)entryView->invInertia[0]) *
               (long double)1.5) && (humanView->human.exactMotion == '\0')) {
    floatValue9 = (long double)stackDouble_30;
    stackFloat_38 = (float)stackDouble_28;
    floatValue10 = (long double)stackDouble_20;
    if ((floatValue9 != (long double)0.0) || ((stackFloat_38 != 0.0 || (floatValue10 != (long double)0.0)))) {
      floatValue10 = (long double)1.0 /
               SQRT(floatValue10 * floatValue10 + (long double)stackFloat_38 * (long double)stackFloat_38 + floatValue9 * floatValue9);
      floatValue9 = floatValue9 * floatValue10;
      stackFloat_38 = (float)((long double)stackFloat_38 * floatValue10);
    }
    humanView->human.pushBits[2] = humanView->human.pushBits[2];
    humanView->human.push[0] =
         (float)(floatValue9 * (long double)758.5185 + (long double)humanView->human.push[0]);
    humanView->human.push[1] = stackFloat_38 * 758.5185 + humanView->human.push[1];
  }
  if (floatValue8 < (long double)102400.0) {
    humanView->earLevel =
         (float)(((long double)1.0 - floatValue8 * (long double)9.765625e-06) +
                (long double)humanView->earLevel);
  }
  floatValue8 = floatValue8 - (long double)entryView->invInertia[0] * (long double)3.0;
  if ((long double)0.0 <= floatValue8) {
    floatValue8 = (long double)1.0 - floatValue8 / ((long double)entryView->invInertia[0] * (long double)6.0);
    if ((floatValue8 < (long double)0.0) || (floatValue8 == (long double)0.0)) goto label_00412b90;
  }
  else {
    floatValue8 = (long double)1.0;
  }
  HumanView_Shake(humanView->human.view,(float)(floatValue8 * (long double)204.8),
                  (float)(floatValue8 * (long double)0.01308997),*(uint32_t *)(entry + 0x14));
label_00412b90:
  humanView->human.damage.hitZone = 0xd;
  HumanDamage_GetZone(floatPtr1,0xd);
  floatValue8 = (long double)Game_BlastFalloff(entry,human,(int32_t)human + 0x20,
                                     humanView->human.radius * 0.33333334,1);
  if (floatValue8 == (long double)0.0) {
    return;
  }
  intValue3 = *ptrVal6;
  human = (float)(floatValue8 * (long double)humanView->human.damage.part[13].mult);
  if (intValue3 == 0) {
    human = human * 0.75;
  }
  else if (intValue3 != 1) {
    if (intValue3 == 2) {
      human = human * 1.25;
    }
    else {
      Warning_Show((const char *)(uintptr_t)(string_Difficulty_level_not_defined_d_005390cc), intValue3);
    }
  }
  charValue5 = PlayerXPHit();
  if (charValue5 == '\0') {
    intValue4View->human.damage.part[13].damage = human + intValue4View->human.damage.part[13].damage;
    *floatPtr1 = human + *floatPtr1;
  }
  if (intValue4View->human.dead == '\0') {
    Human_SayTimed((Human *)(uintptr_t)(intValue4), (const char *)(uintptr_t)(string_player_xplhit_005390ec), (int)(1));
  }
  random = Game_GetRandom();
  floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
  intValue4View->hitFlash[0] = (float)((floatValue8 + (long double)1.0) * (long double)0.4);
  random = Game_GetRandom();
  floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
  intValue4View->hitFlash[1] = (float)((floatValue8 + (long double)1.0) * (long double)0.4);
  random = Game_GetRandom();
  floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
  intValue4View->hitFlash[2] = (float)((floatValue8 + (long double)1.0) * (long double)0.4);
  random = Game_GetRandom();
  floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
  intValue4View->hitFlash[3] = (float)((floatValue8 + (long double)1.0) * (long double)0.4);
  return;

}
