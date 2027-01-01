/*
 * Project I.G.I. (2000) - decompiled function 0045FE30
 *
 * Name      : Human_DetectInfoHandler
 * Module    : human
 * Signature : void Human_DetectInfoHandler(Human * human2, int * msg)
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

void Human_DetectInfoHandler(Human * human2, int * msg)
{
  rt_native_method_enter(0x0045FE30u, "Human_DetectInfoHandler", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human2)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(msg)));
  uint32_t human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2)))));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  uint32_t message = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((msg)))));
  GuestHumanPlayerSM *messageView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(message));

  messageView->update = Human_GetMaskType();
  messageView->combos = humanView->team;
  messageView->comboProgress[0] = humanView->dead == 0u ? 1u : 0u;
  messageView->comboProgress[1] = humanView->active;
  Human_GetEyePos((__typeof__(1.0) *)igi_ptr((uintptr_t)(message + 8u)), (Human *)igi_ptr((uintptr_t)human));
  return;

}
