/*
 * Project I.G.I. (2000) - decompiled function 00484D60
 *
 * Name      : HumanCamera_SetHuman
 * Module    : human
 * Signature : void HumanCamera_SetHuman(HumanCamera * humanCamera, Task * task)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

void HumanCamera_SetHuman(HumanCamera * humanCamera, Task * task)
{
  int32_t count = (int32_t)igi_guest_addr((const void *)(humanCamera));
  GuestHumanCamera *countView = (GuestHumanCamera *)igi_ptr((uintptr_t)(count));
  int32_t human = (int32_t)igi_guest_addr((const void *)(task));
  uint32_t * uintPtr1;
  int32_t intValue2;

  intValue2 = 0;
  uintPtr1 = &globalData_005c1188;
  while ((*(char *)igi_ptr((uintptr_t)((intptr_t)uintPtr1 + 5)) == '\0' || (*(int32_t *)*uintPtr1 != human))) {
    uintPtr1 = uintPtr1 + 2;
    intValue2 = intValue2 + 1;
    if (0x5c1587 < (int32_t)uintPtr1) {
      Error_Show((const char *)(uintptr_t)(string_ERROR_IN_HUMANCAMERA_HUMANLIST_005409a0));
      do {
                    // WARNING: Do nothing block with infinite loop
      } while( true );
    }
  }
  countView->ref = (&globalData_005c1188)[intValue2 * 2];
  countView->savedRef = (&globalData_005c1188)[intValue2 * 2];
  countView->index = intValue2;
  countView->savedIndex = intValue2;
  return;

}
