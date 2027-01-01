/*
 * Project I.G.I. (2000) - decompiled function 0048A920
 *
 * Name      : AICombat_Update
 * Module    : ai
 * Signature : void AICombat_Update(HumanAI * humanAI, CombatData * combatData)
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

void AICombat_Update(HumanAI * humanAI, CombatData * combatData)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestCombatData *self = (GuestCombatData *)igi_ptr((uintptr_t)(combatData));
  int16_t shortValue1;
  int32_t intValue2;
  int32_t dead;
  uint32_t random;
  int32_t * ptrVal5;
  uint32_t position;
  long double floatValue7;

  position = ai->humanTask;
  ai->seen = 0;
  if (ai->target == 0) {
    return;
  }
  intValue2 = HumanAI_CanSeeTarget((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
  if (intValue2 == 0) {
    return;
  }
  if (**(int32_t **)(intValue2 + 8) == 0) {
    return;
  }
  dead = Human_IsDead(**(int32_t **)(intValue2 + 8));
  if ((char)dead != '\0') {
    (void)(dead); return;
  }
  if (*(char *)(intValue2 + 0x29) == '\0') {
    if (((((((ai->eventCounts5 != 0) || (ai->eventCounts10 != 0)) ||
           (ai->eventCounts11 != 0)) ||
          ((ai->eventCounts12 != 0 || (ai->eventCounts13 != 0)))) ||
         ((ai->eventCounts14 != 0 ||
          ((ai->eventCounts16 != 0 || (ai->eventCounts18 != 0)))))) ||
        (ai->eventCounts20 != 0)) || (ai->eventCounts15 != 0)) {
      HumanAI_GetTargetPos((Vec3d *)(uintptr_t)(ai->target + 0x110), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
    }
  }
  else {
    HumanAI_GetTargetPos((Vec3d *)(uintptr_t)(ai->target + 0x110), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
    if ((self->spoke == '\0') &&
       (shortValue1 = HumanPlayer_GetType(), *(int16_t *)(**(int32_t **)(intValue2 + 8) + 0x1c) == shortValue1)) {
      if ((globalData_005416cc == -1) || (dead = Flow_GetFrames(), 0x5a < dead - globalData_005416cc))
      {
        random = Game_GetRandom();
        dead = Random_Int(random);
        Sound_Play(position,(&globalPointer_string_detected_01_005416d0)[dead]);
        globalData_005416cc = Flow_GetFrames();
      }
      self->spoke = 1;
    }
  }
  ptrVal5 = (int32_t *)HumanMonitor_FindTargetNode((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
  if (ptrVal5 == (int32_t *)0x0) {
    ai->targetNode = 0xffffffff;
  }
  else {
    dead = *ptrVal5;
    if (ai->targetNode == -1) {
      ai->targetNode = dead;
    }
    else if (ai->targetNode != dead) {
      ai->targetNode = dead;
      ai->targetMoved = 1;
    }
  }
  ai->seen = intValue2;
  position = DynCubeObj_GetPosition(position,ai->target + 0x110);
  floatValue7 = (long double)Vec3d_Distance((const Vec3d *)(uintptr_t)((const Vec3d *)(position)), (const Vec3d *)(uintptr_t)((const Vec3d *)0));
  self->dist = (double)floatValue7;
  if (self->frame == 0) {
    AICombat_AlertOthers((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
  }
  intValue2 = self->frame + 1;
  self->frame = intValue2 % 0x14;
  (void)(intValue2 / 0x14); return;

}
