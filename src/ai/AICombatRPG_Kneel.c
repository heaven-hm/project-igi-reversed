/*
 * Project I.G.I. (2000) - decompiled function 0048CDF0
 *
 * Name      : AICombatRPG_Kneel
 * Module    : ai
 * Signature : void AICombatRPG_Kneel(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 0.917, confidence 5/6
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

void AICombatRPG_Kneel(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  int32_t intValue2;
  char charValue3;
  char gunAmmo;
  char charValue5;
  int32_t intValue6;
  uint32_t random;
  long double floatValue8;
  uint8_t stackBytes_18 [24];

  intValue1 = self->param;
  intValue6 = *(int32_t *)(intValue1 + 0x20);
  *(uint32_t *)(intValue1 + 0x20) = 0;
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_RPG_Combat_Kneel_0054191c);
  AICombat_Update((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(self->param + 8));
  intValue2 = ai->seen;
  if (intValue2 == 0) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
    return;
  }
  if (self->step == (CodePointer *)0x0) {
    charValue3 = *(char *)(intValue2 + 0x29);
    gunAmmo = HumanAI_GetGunAmmo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
    HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(1), (float)(0x3f800000));
    charValue5 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(1));
    if (charValue5 != '\0') {
      if (*(char *)(intValue2 + 0x29) == '\0') {
        intValue6 = intValue6 + 1;
        *(int32_t *)(intValue1 + 0x20) = intValue6;
        if (ai->maxTurns < intValue6) {
          HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
          return;
        }
        if (*(char *)(intValue2 + 0x28) == '\0') {
          Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Turning_to_target_005418f4);
          HumanAI_GetTargetPos((Vec3d *)(uintptr_t)(stackBytes_18), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
          HumanAI_FaceTo((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (const Vec3d *)(uintptr_t)(stackBytes_18), (float)(0x3d0efa35), (char)(0));
          return;
        }
      }
      ai->unk3DD4 = ai->unk3D48;
      if (ai->unk3DDC == 5) {
        self->update = AICombatRPG_Stand;
        return;
      }
      if ((gunAmmo == '\0') && (ai->unk3DD0 != 1)) {
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_KneelReload);
        ai->unk3DD0 = 1;
        ai->unk3DD4 = 0;
        return;
      }
      if (ai->unk3DD0 == 0) {
        random = Game_GetRandom();
        floatValue8 = (long double)Random_Float((Random *)(uintptr_t)(random));
        if (floatValue8 < (long double)0.4) {
          self->update = AICombatRPG_Stand;
          ai->unk3DD0 = 2;
          return;
        }
      }
      if (charValue3 != '\0') {
        HumanAI_GetTargetPos((Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3e88), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
        AICombat_StartBurst((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (char)(*(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28)));
        *(uint8_t *)(*(int32_t *)((int32_t)igi_guest_addr(self) + 0x28) + 0x28) = 0;
        self->step = AICombat_KneelFire;
        ai->unk3DD0 = 0;
      }
    }
  }
  else {
    charValue3 = ((char (*)())(uintptr_t)(self->step))((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self));
    if (charValue3 != '\0') {
      self->step = 0;
      return;
    }
  }
  return;

}
