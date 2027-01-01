/*
 * Project I.G.I. (2000) - decompiled function 0045ECD0
 *
 * Name      : Human_Reset
 * Module    : human
 * Signature : void Human_Reset(Human * human2)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void Human_Reset(Human * human2)
{
  rt_native_method_enter(0x0045ECD0u, "Human_Reset", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human2)));
  int32_t human = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2)))));
  GuestHuman *humanView = (GuestHuman *)igi_ptr((uintptr_t)(human));
  int32_t intValue1;

  for (intValue1 = 0; intValue1 < 0x28; intValue1 = intValue1 + 1) {
    *(uint32_t *)igi_ptr((uintptr_t)(human + 0x110 + intValue1 * 4)) = 0;
    *(uint32_t *)igi_ptr((uintptr_t)(human + 0x1b0 + intValue1 * 4)) = 0;
  }
  humanView->inputLocked = 0;
  humanView->deadState = 0;
  humanView->crouch = 0;
  AmmoList_Init((AmmoList *)igi_ptr((uintptr_t)(human + 0x340)));
  humanView->camMode = 1;
  humanView->camToggle = 0;
  humanView->rotX = 0;
  humanView->baseX = 0;
  humanView->rotY = 0;
  humanView->baseY = 0;
  humanView->rotZ = 0;
  humanView->baseZ = 0;
  humanView->frozenView = 0;
  humanView->boneOffset[0] = 0;
  humanView->boneOffset[1] = 0;
  humanView->boneOffset[2] = 0;
  humanView->delta[0] = 0;
  humanView->delta[1] = 0;
  humanView->delta[2] = 0;
  humanView->exactMotion = 0;
  *(uint32_t *)igi_ptr((uintptr_t)(human + 0x530)) = 0x3f800000;
  humanView->animEvent.sound = 0xffffffff;
  humanView->look = 1;
  humanView->vel[0] = 0;
  humanView->vel[1] = 0;
  humanView->vel[2] = 0;
  humanView->push[0] = 0;
  humanView->push[1] = 0;
  humanView->push[2] = 0;
  humanView->slide[0] = 0;
  humanView->slide[1] = 0;
  humanView->slide[2] = 0;
  humanView->outVel[0] = 0;
  humanView->outVel[1] = 0;
  humanView->outVel[2] = 0;
  humanView->collisionDisabled = 0;
  humanView->unk695 = 1;
  humanView->unk696 = 0;
  humanView->unk697 = 0;
  humanView->unk698 = 0;
  for (intValue1 = 0; intValue1 < 0x1c; intValue1 = intValue1 + 1) {
    *(uint32_t *)igi_ptr((uintptr_t)(human + 0x6a0 + intValue1 * 4)) = 0;
  }
  Human_EnableCollision((Human *)igi_ptr((uintptr_t)(human)));
  *(uint32_t *)igi_ptr((uintptr_t)(human + 0x710)) = 0;
  *(uint32_t *)igi_ptr((uintptr_t)(human + 0x720)) = 0;
  *(uint32_t *)igi_ptr((uintptr_t)(human + 0x714)) = 0x41d00000;
  humanView->slopeAngle = 0;
  *(uint32_t *)igi_ptr((uintptr_t)(human + 0x724)) = 0x41d00000;
  humanView->groundRef = 0;
  humanView->attach = 0;
  humanView->attachedRef = 0;
  humanView->climbRef = 0;
  humanView->useActive = 0;
  humanView->useEnded = 0;
  humanView->unk7BC = 0;
  humanView->bloodRef = 0;
  humanView->dropRef = 0;
  humanView->voiceRef = 0;
  humanView->voiceTime = 0xffffffff;
  humanView->missSoundTime = 0xffffffff;
  humanView->footstep = 0;
  humanView->dead = 0;
  humanView->active = 1;
  return;

}
