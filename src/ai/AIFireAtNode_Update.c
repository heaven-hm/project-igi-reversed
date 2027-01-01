/*
 * Project I.G.I. (2000) - decompiled function 0048ECC0
 *
 * Name      : AIFireAtNode_Update
 * Module    : ai
 * Signature : void AIFireAtNode_Update(HumanAI * humanAI, AIAction * aiAction)
 * Evidence  : CFG gate PASS, structural score 0.222, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph-weak)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AIFireAtNode_Update(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  int32_t intValue2;
  char charValue3;
  int32_t get;
  uint32_t node;
  int32_t aiStack_8 [2];

  intValue1 = self->param;
  get = WeaponSlots_Get((Task **)(uintptr_t)(ai->humanTask + 0x4c4), (int)(0));
  Debug_Log
            ((int32_t)igi_guest_addr(ai),0xffffffff,string_Fire_At_Node_d_d_00541cb4,*(uint32_t *)(intValue1 + 8),
             *(uint32_t *)(intValue1 + 0xc));
  intValue2 = *(int32_t *)(intValue1 + 0xc);
  *(int32_t *)(intValue1 + 0xc) = intValue2 + -1;
  if ((intValue2 < 0) || (get == 0)) {
    HumanAI_EndAction((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (AIAction *)(uintptr_t)((int32_t)igi_guest_addr(self)));
  }
  else {
    Weapon_GetAmmo((Task *)(uintptr_t)(get), (int *)(uintptr_t)(aiStack_8));
    if (aiStack_8[0] == 0) {
      if (*(char *)(intValue1 + 0x18) != '\0') {
        ai->ctrl8 = 0x3f800000;
        return;
      }
      Weapon_UseAmmo(get,1);
      *(uint8_t *)(intValue1 + 0x19) = 0;
    }
    node = Graph_GetNode((Graph *)(uintptr_t)(ai->graph), (int)(*(uint32_t *)(intValue1 + 8)));
    Graph_GetNodePos((Vec3d *)(uintptr_t)((int32_t)igi_guest_addr(ai) + 0x3e88), (GraphNode *)(uintptr_t)(node));
    if (*(char *)(intValue1 + 0x19) == '\0') {
      AICombat_StartBurst((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)), (char)(0));
      *(uint8_t *)(intValue1 + 0x19) = 1;
      if (*(char *)(intValue1 + 0x19) == '\0') {
        return;
      }
    }
    if (-1 < *(int32_t *)(intValue1 + 0x14)) {
      *(int32_t *)(intValue1 + 0x14) = *(int32_t *)(intValue1 + 0x14) + -1;
      return;
    }
    charValue3 = AICombat_Fire((HumanAI *)(uintptr_t)((int32_t)igi_guest_addr(ai)));
    if (charValue3 != '\0') {
      *(uint8_t *)(intValue1 + 0x19) = 0;
      *(uint32_t *)(intValue1 + 0x14) = *(uint32_t *)(intValue1 + 0x10);
      return;
    }
  }
  return;

}
