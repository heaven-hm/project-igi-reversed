/*
 * Project I.G.I. (2000) - decompiled function 0048D080
 *
 * Name      : AICombatGuard_Stand
 * Module    : ai
 * Signature : void AICombatGuard_Stand(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AICombatGuard_Stand(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  char charValue2;
  int32_t intValue3;
  int32_t gunAmmo;
  uint32_t random;
  long double floatValue6;
  uint32_t localVar_20;
  uint8_t localVar_18 [24];

  gunAmmo = self->param;
  intValue3 = *(int32_t *)(gunAmmo + 0x20);
  *(uint32_t *)(gunAmmo + 0x20) = 0;
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Guard_Combat_Stand_00541930);
  AICombat_Update((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(self->param + 8));
  intValue1 = ai->seen;
  if (intValue1 == 0) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
    return;
  }
  if (self->step == (CodePointer *)0x0) {
    charValue2 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0));
    if (charValue2 != '\0') {
      if (*(char *)(intValue1 + 0x29) == '\0') {
        AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0xffffffff));
        intValue3 = intValue3 + 1;
        *(int32_t *)(gunAmmo + 0x20) = intValue3;
        if (ai->maxTurns < intValue3) {
          HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
          return;
        }
        if (*(char *)(intValue1 + 0x28) == '\0') {
          Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Turning_to_target_005418f4);
          HumanAI_GetTargetPos((Vec3d *)(uintptr_t)(localVar_18), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
          HumanAI_FaceTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (const Vec3d *)(uintptr_t)(localVar_18), (float)(0x3d0efa35), (char)(0));
          return;
        }
      }
      gunAmmo = HumanAI_GetGunAmmo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
      if (gunAmmo == 0) {
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,Combat_Reload);
        ai->unk3DD4 = 0;
        AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(1));
        return;
      }
      random = Game_GetRandom();
      floatValue6 = (long double)Random_Float((Random *)(uintptr_t)(random));
      localVar_20 = (uint32_t)
                 (int64_t)
                 ROUND(floatValue6 * (long double)ai->guardRandom +
                       (long double)ai->guardMin);
      ai->unk3DD4 = localVar_20;
      if (ai->unk3DDC == 5) {
        HumanAI_FaceTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (const Vec3d *)(uintptr_t)(ai->target + 0x110), (float)(0x3d0efa35), (char)(1));
        HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(9), (float)(0x3f800000));
      }
      else if (*(char *)(intValue1 + 0x29) != '\0') {
        gunAmmo = AITarget_CountState((AITarget *)(uintptr_t)(ai->target), (int)(0));
        if (gunAmmo < 4) {
          AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0));
          HumanAI_GetTargetPos((Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3e88), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
          AICombat_StartBurst((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (char)(*(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28)));
          *(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28) = 0;
          self->step = AICombat_StandFire;
          return;
        }
        AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(2));
        return;
      }
      AITarget_SetState((AITarget *)(uintptr_t)(ai->target), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0xffffffff));
    }
  }
  else {
    charValue2 = ((char (*)())(uintptr_t)(self->step))((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self));
    if (charValue2 != '\0') {
      self->step = 0;
      return;
    }
  }
  return;

}
