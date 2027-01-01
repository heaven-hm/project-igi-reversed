/*
 * Project I.G.I. (2000) - decompiled function 00440C00
 *
 * Name      : AlarmControl_IsAlarm
 * Module    : world
 * Signature : char AlarmControl_IsAlarm(AlarmControl * control)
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

char AlarmControl_IsAlarm(AlarmControl * control)
{
  rt_native_method_enter(0x00440C00u, "AlarmControl_IsAlarm", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(control)));
  GuestAlarmControl *self = (GuestAlarmControl *)igi_ptr((uintptr_t)(control));
  igi_note_alarm_control((uint32_t)igi_guest_addr((const void *)control));
  /* Reversed Mods: Alarm toggle.  Guard AI and the script status query read
   * the state through this body every frame; while the alarm is off the
   * stored isAlarm flag is cleared too, so scripts reading the registered
   * isAlarm variable see the alarm stay off as well. */
  if (igi_alarm_mode() == 0) {
    if (self->isAlarm != 0)
      igi_note_alarm_state((uint32_t)igi_guest_addr((const void *)control), self->isAlarm);
    self->isAlarm = 0;
    return 0;
  }
  return (char)self->isAlarm;

}
