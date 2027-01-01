/*
 * Project I.G.I. (2000) - decompiled function 004408A0
 *
 * Name      : AlarmControl_Run
 * Module    : world
 * Signature : void AlarmControl_Run(AlarmControl * alarmControl)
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

void AlarmControl_Run(AlarmControl * alarmControl)
{
  int32_t valueA = (int32_t)igi_guest_addr((const void *)(alarmControl));
  GuestAlarmControl *self = (GuestAlarmControl *)igi_ptr((uintptr_t)(alarmControl));
  char expr;
  uint32_t type;
  uint32_t tick;
  long double floatValue4;
  uint8_t stackUint_8;

  type = Terminal_GetType();
  (**(CodePointer **)(&globalData_00a970e0 + (type & 0xffff) * 4))(valueA);
  /* Reversed Mods: Alarm toggle.  While the alarm system is off the alarm
   * state stays cleared, so scripts and guard AI never see an active alarm. */
  if (igi_alarm_mode() == 0)
    self->isAlarm = 0;
  self->lastAlarm = self->isAlarm;
  if ((self->exploded == '\0') && (self->on != '\0')) {
    expr = VarString_HasExpr((VarString *)&self->triggerExpr);
    if (expr != '\0') {
      floatValue4 = (long double)VarString_EvalReal((VarString *)&self->triggerExpr, (Task *)igi_ptr((uintptr_t)(valueA)));
      stackUint_8 = (uint8_t)(int64_t)ROUND(floatValue4);
      self->isTrigger = stackUint_8;
    }
    if (self->isTrigger != '\0') {
      tick = Level_GetTick();
      self->nTriggerLastTick = (int32_t)tick;
    }
    expr = VarString_HasExpr((VarString *)&self->alarmExpr);
    if (expr != '\0') {
      floatValue4 = (long double)VarString_EvalReal((VarString *)&self->alarmExpr, (Task *)igi_ptr((uintptr_t)(valueA)));
      stackUint_8 = (uint8_t)(int64_t)ROUND(floatValue4);
      self->isAlarm = stackUint_8;
      if (igi_alarm_mode() == 0)
        self->isAlarm = 0;
      return;
    }
  }
  else {
    self->isTrigger = 0;
    self->isAlarm = 0;
  }
  return;

}
