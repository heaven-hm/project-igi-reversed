/*
 * Project I.G.I. (2000) - decompiled function 0048CBD0
 *
 * Name      : AICombatRPG_Stand
 * Module    : ai
 * Signature : void AICombatRPG_Stand(HumanAI * humanAI, AIAction * aiAction)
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

void AICombatRPG_Stand(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  int32_t intValue2;
  int32_t intValue3;
  char charValue4;
  char gunAmmo;
  char charValue6;
  uint32_t random;
  long double floatValue8;
  uint8_t stackBytes_18 [24];

  intValue1 = self->param;
  intValue2 = *(int32_t *)(intValue1 + 0x20);
  *(uint32_t *)(intValue1 + 0x20) = 0;
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_RPG_Combat_Stand_00541908);
  AICombat_Update((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(intValue1 + 8));
  intValue3 = ai->seen;
  if (intValue3 == 0) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
    return;
  }
  if (self->step == (CodePointer *)0x0) {
    charValue4 = *(char *)(intValue3 + 0x29);
    gunAmmo = HumanAI_GetGunAmmo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
    charValue6 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0));
    if (charValue6 != '\0') {
      if (*(char *)(intValue3 + 0x29) == '\0') {
        intValue2 = intValue2 + 1;
        *(int32_t *)(intValue1 + 0x20) = intValue2;
        if (ai->maxTurns < intValue2) {
          HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
          return;
        }
        if (*(char *)(intValue3 + 0x28) == '\0') {
          Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Turning_to_target_005418f4);
          HumanAI_GetTargetPos((Vec3d *)(uintptr_t)(stackBytes_18), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
          HumanAI_FaceTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (const Vec3d *)(uintptr_t)(stackBytes_18), (float)(0x3d0efa35), (char)(0));
          return;
        }
      }
      ai->unk3DD4 = ai->unk3D48;
      if (ai->unk3DDC == 5) {
        HumanAI_FaceTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (const Vec3d *)(uintptr_t)(ai->target + 0x110), (float)(0x3d0efa35), (char)(1));
        HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(9), (float)(0x3f800000));
        return;
      }
      if ((gunAmmo == '\0') && (ai->unk3DD0 != 1)) {
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),AICombatRPG_Kneel,AICombat_KneelReload);
        ai->unk3DD0 = 1;
        ai->unk3DD4 = 0;
        return;
      }
      if (ai->unk3DD0 == 0) {
        random = Game_GetRandom();
        floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
        if (floatValue8 < (long double)0.4) {
          self->update = AICombatRPG_Kneel;
          ai->unk3DD0 = 2;
          return;
        }
      }
      if (charValue4 != '\0') {
        HumanAI_GetTargetPos((Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3e88), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
        AICombat_StartBurst((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (char)(*(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28)));
        *(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28) = 0;
        self->step = AICombat_StandFire;
        ai->unk3DD0 = 0;
      }
    }
  }
  else {
    charValue4 = ((char (*)())(uintptr_t)(self->step))((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self));
    if (charValue4 != '\0') {
      self->step = 0;
      return;
    }
  }
  return;

}
