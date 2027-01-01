/*
 * Project I.G.I. (2000) - decompiled function 0048BE30
 *
 * Name      : AICombat_ChooseEvade
 * Module    : ai
 * Signature : int AICombat_ChooseEvade(HumanAI * humanAI, CombatData * combatData)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

int AICombat_ChooseEvade(HumanAI * humanAI, CombatData * combatData)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestCombatData *self = (GuestCombatData *)igi_ptr((uintptr_t)(combatData));
  bool byteValue1;
  bool byteValue2;
  char criteria;
  uint32_t random;
  int32_t frames;
  uint32_t stairCriteria;
  uint32_t uintValue7;
  long double floatValue8;
  long double floatValue9;

  random = Game_GetRandom();
  floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
  if (-1 < ai->nextEvade) {
    frames = Flow_GetFrames();
    if (frames <= ai->nextEvade) {
      return (int)(0xffffffff);
    }
  }
  frames = Flow_GetFrames();
  ai->nextEvade = frames + 10;
  if (((ai->eventCounts20 == 0) && (ai->eventCounts16 == 0)) &&
     (ai->eventCounts15 == 0)) {
    return (int)(0xffffffff);
  }
  random = Graph_GetNode((Graph *)(uintptr_t)(ai->graph), (int)(*(uint32_t *)(uintptr_t)(int64_t)(((int32_t)igi_guest_addr(ai) + 0x3e2c))));
  stairCriteria = AIGraph_GetStairCriteria();
  criteria = GraphNode_HasCriteria(random,stairCriteria);
  if (criteria != '\0') {
    return (int)(0xffffffff);
  }
  random = Game_GetRandom();
  floatValue9 = (long double)Random_Float((Random *)(uintptr_t)(random));
  if (floatValue9 <= (long double)ai->evadeChance) {
    if ((ai->lieChance == 0.0) ||
       ((ai->lieChance < (float)floatValue8 &&
        (ai->fallFlatRange < self->dist)))) {
      return (int)(0);
    }
    random = Game_GetRandom();
    floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
    uintValue7 = HumanAI_CheckSides((int32_t)igi_guest_addr(ai));
    if (((uintValue7 & 1) == 0) || (ai->rollDir == 1)) {
      byteValue1 = false;
    }
    else {
      byteValue1 = true;
    }
    if (((uintValue7 & 2) == 0) || (ai->rollDir == -1)) {
      byteValue2 = false;
    }
    else {
      byteValue2 = true;
    }
    if ((byteValue1) &&
       ((ai->rollChance == 0.0 || (ai->rollChance < (float)floatValue8)))) {
      return (int)(1);
    }
    if ((byteValue2) &&
       ((*(int32_t *)((int32_t)igi_guest_addr(ai) + 0x3d60) == 0x3f800000 || ((float)floatValue8 <= ai->rollChance))
       )) {
      return (int)(2);
    }
  }
  return (int)(0xffffffff);

}
