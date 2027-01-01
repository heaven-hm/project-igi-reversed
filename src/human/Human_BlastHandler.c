/*
 * Project I.G.I. (2000) - decompiled function 0045F9D0
 *
 * Name      : Human_BlastHandler
 * Module    : human
 * Signature : void Human_BlastHandler(Human * human2, void * msg)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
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

void Human_BlastHandler(Human * human2, void * msg)
{
  int32_t human = (int32_t)igi_guest_addr((const void *)(human2));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  uint32_t message = (uint32_t)igi_guest_addr((const void *)(msg));
  float * floatPtr1;
  char player;
  uint32_t uintValue3;
  long double floatValue4;

  floatPtr1 = (float *)(human + 0x254);
  player = Human_IsPlayer((Human *)(uintptr_t)(human));
  if (((player == '\0') || (player = PlayerXPHit(), player == '\0')) &&
     (humanView->active != '\0')) {
    humanView->damage.hitZone = 0xd;
    HumanDamage_GetZone(floatPtr1,0xd);
    floatValue4 = (long double)Game_BlastFalloff(message,human,human + 0x20,
                                       humanView->radius * 0.33333334,1);
    if (floatValue4 != (long double)0.0) {
      floatValue4 = floatValue4 * (long double)humanView->damage.part[13].mult;
      humanView->damage.part[13].damage = (float)(floatValue4 + (long double)humanView->damage.part[13].damage);
      floatValue4 = floatValue4 + (long double)*floatPtr1;
      *floatPtr1 = (float)floatValue4;
      uintValue3 = humanView->sm.input;
      if ((long double)humanView->damage.max <= floatValue4) {
        uintValue3 = uintValue3 | 0x20000;
        humanView->dead = 1;
      }
      humanView->sm.input = uintValue3;
      return;
    }
  }
  return;

}
