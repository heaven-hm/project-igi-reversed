/*
 * Project I.G.I. (2000) - decompiled function 0043A270
 *
 * Name      : AlarmLight_Run
 * Module    : world
 * Signature : void AlarmLight_Run(AlarmLight * alarmLight)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void AlarmLight_Run(AlarmLight * alarmLight)
{
  int32_t alphaAngle = (int32_t)igi_guest_addr((const void *)(alarmLight));
  GuestAlarmLight *self = (GuestAlarmLight *)igi_ptr((uintptr_t)(alarmLight));
  char charValue1;
  int32_t * ptrVal2;
  char expr;
  uint32_t find;
  uint32_t uintValue5;
  uint32_t * uintPtr6;
  long double floatValue7;
  int32_t intValue8;
  uint8_t stackUint_8;
  char alarm_was_on;

  charValue1 = self->isOn;
  alarm_was_on = charValue1;
  /* Reversed Mods: Alarm toggle.  While the alarm system is off the light
   * never starts its siren and falls back to the off model. */
  if (igi_alarm_mode() == 0)
    charValue1 = 0;
  if ((charValue1 == '\0') || (self->isDestroyed != '\0')) {
    if (self->sound != 0) {
      Task_Delete((Task *)igi_ptr((uintptr_t)self->sound));
      self->sound = 0;
    }
  }
  else if (self->sound == 0) {
    find = Sound_Play(alphaAngle,alphaAngle + 0x160);
    self->sound = find;
  }
  if (self->isDestroyed != '\0') {
    return;
  }
  expr = VarString_HasExpr((VarString *)&self->condition);
  if (expr != '\0') {
    floatValue7 = (long double)VarString_EvalReal((VarString *)&self->condition, (Task *)igi_ptr((uintptr_t)(alphaAngle)));
    stackUint_8 = (uint8_t)(int64_t)ROUND(floatValue7);
    self->isOn = stackUint_8;
  }
  if (igi_alarm_mode() == 0) {
    self->isOn = 0;
    if (alarm_was_on != '\0') {
      find = (uint32_t)VirModel_Find((const char *)igi_ptr((uintptr_t)(alphaAngle + 0x130)));
      RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(alphaAngle), (void **)igi_ptr((uintptr_t)(find)));
    }
    goto label_0043a337;
  }
  if (charValue1 == '\0') {
    if (self->isOn == '\0') goto label_0043a337;
    intValue8 = alphaAngle + 0x140;
  }
  else {
    if (self->isOn != '\0') goto label_0043a337;
    intValue8 = alphaAngle + 0x130;
  }
  find = (uint32_t)VirModel_Find((const char *)igi_ptr((uintptr_t)(intValue8)));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(alphaAngle), (void **)igi_ptr((uintptr_t)(find)));
label_0043a337:
  uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)self->object.task.head);
  if ((*uintPtr6 != 0) && (uintPtr6 != (uint32_t *)0x0)) {
    do {
      ptrVal2 = (int32_t *)*uintPtr6;
      if (ptrVal2 == (int32_t *)0x0) {
        uintValue5 = 0;
      }
      else {
        uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
      globalData_00afa7e0 = globalData_00afa7e0 + 1;
      if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4) != (CodePointer *)0x0) {
        (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4))(uintPtr6);
      }
      uintPtr6 = *(uint32_t **)(&globalData_00afa6dc + globalData_00afa7e0 * 4);
      globalData_00afa7e0 = globalData_00afa7e0 + -1;
    } while (uintPtr6 != (uint32_t *)0x0);
  }
  intValue8 = (int32_t)self->object.attached;
  if (intValue8 != 0) {
    (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)((GuestTask *)igi_ptr((uintptr_t)intValue8))->type * 4))(intValue8);
  }
  return;

}
