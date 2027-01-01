/*
 * Project I.G.I. (2000) - decompiled function 0048BC00
 *
 * Name      : AICombat_Stand
 * Module    : ai
 * Signature : void AICombat_Stand(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 0.8, confidence 5/6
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

void AICombat_Stand(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  char charValue2;
  int32_t intValue3;
  uint32_t uintValue4;
  int32_t intValue5;

  intValue1 = self->param;
  intValue5 = intValue1 + 8;
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Combat_Stand_005417c4);
  AICombat_Update((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(intValue5));
  if (ai->seen == 0) {
switchTable_0048bcd8_caseD_7:
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
    return;
  }
  intValue3 = AICombat_ChooseEvade((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(intValue5));
  if (intValue3 == 0) {
    AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0x48c510,0);
  }
  else {
    if (intValue3 == 1) {
      AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_StandRollLeft);
      ai->ctrl2 = 0x3f800000;
      ai->rollDir = 1;
      return;
    }
    if (intValue3 == 2) {
      AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_StandRollRight);
      ai->ctrl3 = 0x3f800000;
      ai->rollDir = 0xffffffff;
      return;
    }
    if (self->step == (CodePointer *)0x0) {
      charValue2 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(0));
      if (charValue2 == '\0') {
        charValue2 = HumanAI_InPose((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(3));
        if (charValue2 != '\0') {
          HumanAI_SetChannel((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (int)(3), (float)(0xbf800000));
        }
        Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Waiting_for_stand_state_00541754);
        return;
      }
      uintValue4 = AICombat_Decide((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (CombatData *)(uintptr_t)(intValue5));
      switch(uintValue4) {
      case 0:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,Combat_Reload);
        return;
      case 1:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_StandThrowGrenade);
        return;
      case 2:
        HumanAI_GetTargetPos((Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3e88), (HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
        AICombat_StartBurst((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (char)(*(uint8_t *)(intValue1 + 0x28)));
        *(uint8_t *)(intValue1 + 0x28) = 0;
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_StandFire);
        return;
      case 3:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),0,AICombat_StandCloseCombat);
        return;
      case 4:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),AICombat_EnterReposition,0);
        return;
      case 5:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),AICombat_EnterFollow,0);
        return;
      case 6:
        AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),AICombat_EnterLookForTarget,0);
        return;
      case 7:
        goto switchTable_0048bcd8_caseD_7;
      case 0xffffffff:
        Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Waiting_for_patrol_command_00541738);
        return;
      }
    }
    else {
      charValue2 = ((char (*)())(uintptr_t)(self->step))((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self));
      if (charValue2 != '\0') {
        self->step = 0;
        return;
      }
    }
  }
  return;

}
