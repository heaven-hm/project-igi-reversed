/*
 * Project I.G.I. (2000) - decompiled function 0043A710
 *
 * Name      : AlarmLight_Activate
 * Module    : world
 * Signature : void AlarmLight_Activate(AlarmLight * alarmLight)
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

extern uint32_t src_guest_stack_alloc(uint32_t size);
extern void src_guest_stack_free(uint32_t size);

void AlarmLight_Activate(AlarmLight * alarmLight)
{
  rt_native_method_enter(0x0043A710u, "AlarmLight_Activate", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(alarmLight)));
  uint32_t alarm_light_address = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((alarmLight)))));
  GuestAlarmLight *self = (GuestAlarmLight *)igi_ptr((uintptr_t)(alarmLight));
  igi_note_alarm_light(alarm_light_address);
  uint32_t frame = src_guest_stack_alloc(0xc0u);
  char * task_name = (char *)igi_ptr((uintptr_t)(frame + 0u));
  char * symbol_name = (char *)igi_ptr((uintptr_t)(frame + 0x40u));
  if (self->registered == '\0') {
    self->registered = 1;
    /* Reversed Mods: Alarm toggle.  An alarm light activated while the alarm
     * system is off starts with its Is On flag clear. */
    if (igi_alarm_mode() == 0)
      self->isOn = 0;
    Task_GetName((uintptr_t)(((void *)igi_ptr((uintptr_t)(task_name)))), (uintptr_t)((Task *)igi_ptr((uintptr_t)(alarm_light_address))));
    Game_DataSymbolLoad((uintptr_t)(((void *)igi_ptr((uintptr_t)(symbol_name)))), (uint32_t)(string_s_isOn_0053b68c), (uint32_t)(task_name));
    Script_RegisterBool8((uintptr_t)(((void *)igi_ptr((uintptr_t)(symbol_name)))), (uintptr_t)(((void *)igi_ptr((uintptr_t)((char *)&self->isOn)))));
    Game_DataSymbolLoad((uintptr_t)(((void *)igi_ptr((uintptr_t)(symbol_name)))), (uint32_t)(string_s_isDestroyed_0053c2c0), (uint32_t)(task_name));
    Script_RegisterBool8((uintptr_t)(((void *)igi_ptr((uintptr_t)(symbol_name)))), (uintptr_t)(((void *)igi_ptr((uintptr_t)((char *)&self->isDestroyed)))));
  }
  src_guest_stack_free(0xc0u);
  return;

}
