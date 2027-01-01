/*
 * Project I.G.I. (2000) - decompiled function 0048C760
 *
 * Name      : AICombat_Reposition
 * Module    : ai
 * Signature : void AICombat_Reposition(HumanAI * humanAI, AIAction * aiAction)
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

void AICombat_Reposition(HumanAI * humanAI, AIAction * aiAction)
{
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  int32_t intValue1;
  char inNode;
  uint32_t node;

  intValue1 = self->param;
  Debug_Log((int32_t)igi_guest_addr(ai),0xffffffff,string_Combat_RePosition_0054189c);
  ai->ctrl26 = 0x3f800000;
  AICombat_Update(((HumanAI *)ai), ((CombatData *)igi_ptr((uintptr_t)((intValue1 + 8)))));
  if (ai->seen == 0) {
    HumanAI_EndAction(((HumanAI *)ai), ((AIAction *)self));
    return;
  }
  if (ai->grid == 0) {
    node = Task_GetId(((Task *)ai));
    Warning_Show(((const char *)igi_ptr((uintptr_t)((string_HumanAI_d_has_no_nodeoccupatio_00541858)))), node);
  }
  else {
    node = Graph_GetNode(((Graph *)igi_ptr((uintptr_t)((ai->graph)))), (int)(*((uint32_t *)igi_ptr((uintptr_t)((*((int32_t *)&ai->grid) + 0xc))))));
    inNode = Graph_IsInNode(((void *)&ai->pad3EAC[4]),node,0x33333333,0x3fd33333,0);
    if (inNode == '\0') {
      Debug_Log
                ((int32_t)igi_guest_addr(ai),0xffffffff,string_Position_not_on_node_d_00541880,
                 *((uint32_t *)igi_ptr((uintptr_t)((*((int32_t *)&ai->grid) + 0xc)))));
    }
    inNode = HumanAI_RunTo(((HumanAI *)ai), (int)(*((uint32_t *)igi_ptr((uintptr_t)((*((int32_t *)&ai->grid) + 0xc))))), ((const Vec3d *)igi_ptr((uintptr_t)(((int32_t)igi_guest_addr(ai) + 0x3eb0)))), (char)(0));
    if (inNode != '\0') {
      AIAction_SetStep((int32_t)igi_guest_addr(ai),(int32_t)igi_guest_addr(self),self->resume,0);
      return;
    }
  }
  return;

}
