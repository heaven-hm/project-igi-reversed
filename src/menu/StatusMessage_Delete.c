/*
 * Project I.G.I. (2000) - decompiled function 004856D0
 *
 * Name      : StatusMessage_Delete
 * Module    : menu
 * Signature : void StatusMessage_Delete(StatusMessage * statusMessage)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

void StatusMessage_Delete(StatusMessage * statusMessage)
{
  rt_native_method_enter(0x004856D0u, "StatusMessage_Delete", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(statusMessage)));
  GuestStatusMessage *self = (GuestStatusMessage *)igi_ptr((uintptr_t)(statusMessage));
  uint32_t matrix = (uint32_t)igi_guest_addr(self);
  int32_t deactivateEvent;

  /* Reversed Mods - Code below here updated to add mods to original game:
   * a HUD message whose task is deleted still has its StatusMessageScreen
   * entry flagged, leaving a dead TaskRef slot the draw body dereferences
   * (CRASH in StatusMessageScreen_Draw). Detach the matching screen line
   * before the task is freed. Only flagged entries are inspected; unused
   * slots hold arbitrary data. */
  if (igi_status_message_cleanup()) {
    uint32_t status_screen_address = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(StatusScreen_Get()))));
    if (status_screen_address != 0) {
      GuestStatusScreen *status_screen = (GuestStatusScreen *)igi_ptr((uintptr_t)status_screen_address);
      uint32_t message_screen = status_screen->messages;
      if (message_screen != 0) {
        GuestStatusMessageScreen *screen = (GuestStatusMessageScreen *)igi_ptr((uintptr_t)message_screen);
        int32_t slot_index = 0;
        while (slot_index < 0x18) {
          if (screen->lines[slot_index].used != 0) {
            uint32_t task_ref_address = screen->lines[slot_index].msg;
            if (task_ref_address != 0) {
              GuestTaskRef *task_ref = (GuestTaskRef *)igi_ptr((uintptr_t)task_ref_address);
              if (task_ref->task == matrix) {
                StatusMessageScreen_RemoveLine(((StatusMessageScreen *)igi_ptr((uintptr_t)(screen))), slot_index);
                break;
              }
            }
          }
          slot_index = slot_index + 1;
        }
      }
    }
  }

  deactivateEvent = Task_GetId(((Task *)igi_ptr((uintptr_t)(self))));
  if (-1 < deactivateEvent) {
    deactivateEvent = Level_GetDeactivateEvent();
    if (igi_guest_code_pointer(0x00a96ae0u + ((deactivateEvent * 0x180 + (uint32_t)self->task.type) * 4u)) != 0u) {
      GuestCodePointer handler = igi_guest_code_pointer(0x00a96ae0u + ((deactivateEvent * 0x180 + (uint32_t)self->task.type) * 4u));
      uint32_t arguments[1] = { matrix };
      (void)igi_call_guest(handler, 1u, arguments);
    }
  }
  VarString_Free(((VarString *)igi_ptr((uintptr_t)(self->condition))));
  if (self->text != 0) {
    Mem_Free(((void *)igi_ptr((uintptr_t)self->text)));
    self->text = 0;
  }
  return;

}
