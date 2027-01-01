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
  GuestHumanPlayerSM *stateMachine = (GuestHumanPlayerSM *)igi_ptr((uintptr_t)(humanPlayerStateMachine));
  GuestHumanPlayer *self = (GuestHumanPlayer *)igi_ptr((uintptr_t)(humanPlayer));

  if (self->nextWeapon != -1) {
    int32_t previous = stateMachine->state;
    stateMachine->state = 4;
    stateMachine->prev = previous;
    uint32_t table = stateMachine->states;
    GuestCodePointer handler = igi_guest_code_pointer(table + 0x10u);
    stateMachine->run = (uint32_t)handler;
    uint32_t arguments[2] = { (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(stateMachine)))), (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(self)))) };
    (void)igi_call_guest(handler, 2u, arguments);
    return;
  }
  if (HumanView_WeaponAtTarget(((HumanView *)igi_ptr((uintptr_t)(self->human.view)))) != '\0') {
    self->human.weaponReady = 1;
    int32_t previous = stateMachine->state;
    stateMachine->state = 1;
    stateMachine->prev = previous;
    uint32_t table = stateMachine->states;
    GuestCodePointer handler = igi_guest_code_pointer(table + 4u);
    stateMachine->run = (uint32_t)handler;
    uint32_t arguments[2] = { (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(stateMachine)))), (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(self)))) };
    (void)igi_call_guest(handler, 2u, arguments);
  }
  return;
}
