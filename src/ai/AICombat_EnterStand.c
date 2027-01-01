/*
 * Project I.G.I. (2000) - decompiled function 0048BBD0
 *
 * Name      : AICombat_EnterStand
 * Module    : ai
 * Signature : void AICombat_EnterStand(HumanAI * humanAI, AIAction * aiAction)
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

void AICombat_EnterStand(HumanAI * humanAI, AIAction * aiAction)
{
  rt_native_method_enter(0x0048BBD0u, "AICombat_EnterStand", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanAI)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(aiAction)));
  GuestHumanAI *ai = (GuestHumanAI *)igi_ptr((uintptr_t)(humanAI));
  GuestAIAction *self = (GuestAIAction *)igi_ptr((uintptr_t)(aiAction));
  self->update = igi_guest_function("AICombat_Stand");
  self->resume = igi_guest_function("AICombat_EnterStand");
  *((uint32_t *)&ai->pad3DFC[84]) = 0;
  return;

}
