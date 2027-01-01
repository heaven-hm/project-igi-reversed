/*
 * Project I.G.I. (2000) - decompiled function 0040F300
 *
 * Name      : HumanPlayer_WeaponRaiseRun
 * Module    : human
 * Signature : void HumanPlayer_WeaponRaiseRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
/* The raise state-machine handler: when a queued weapon switch exists
 * (human+0xd4c != -1) the machine moves to state 4 (switch) and dispatches the
 * switch handler from the shared state-handler table; otherwise, when the view
 * is at the target weapon, the human is marked weapon-ready (+0x4d0) and the
 * machine returns to state 1 (idle) and dispatches the idle handler. Both
 * handlers are retail CodePointer table entries, recovered here through the
 * guest code pointer adapter. */
#include "human.h"
#include "../us_guest_types.h"

void HumanPlayer_WeaponRaiseRun(HumanPlayerSM * humanPlayerStateMachine, HumanPlayer * humanPlayer)
{
  rt_native_method_enter(0x0040F300u, "HumanPlayer_WeaponRaiseRun", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayerStateMachine)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(humanPlayer)));
  uint32_t stateMachine = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayerStateMachine)))));
  GuestHumanPlayerSM *stateMachineView = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(stateMachine));
  uint32_t human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((humanPlayer)))));
  GuestHumanPlayer *humanView = (GuestHumanPlayer *)igi_ptr((uintptr_t)(human));

  if (humanView->nextWeapon != -1) {
    uint32_t previous = stateMachineView->state;
    stateMachineView->state = 4u;
    stateMachineView->prev = previous;
    uint32_t table = stateMachineView->states;
    GuestCodePointer handler = igi_guest_code_pointer(table + 0x10u);
    stateMachineView->run = (uint32_t)handler;
    uint32_t arguments[2] = { stateMachine, human };
    (void)igi_call_guest(handler, 2u, arguments);
    return;
  }
  if (HumanView_WeaponAtTarget(((HumanView *)igi_ptr((uintptr_t)((humanView->human.view))))) != '\0') {
    humanView->human.weaponReady = 1;
    uint32_t previous = stateMachineView->state;
    stateMachineView->state = 1u;
    stateMachineView->prev = previous;
    uint32_t table = stateMachineView->states;
    GuestCodePointer handler = igi_guest_code_pointer(table + 4u);
    stateMachineView->run = (uint32_t)handler;
    uint32_t arguments[2] = { stateMachine, human };
    (void)igi_call_guest(handler, 2u, arguments);
  }
  return;
}
