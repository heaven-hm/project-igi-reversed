/*
 * Project I.G.I. (2000) - decompiled function 00485D00
 *
 * Name      : StatusMessageScreen_GetMessage
 * Module    : menu
 * Signature : StatusMessage * StatusMessageScreen_GetMessage(StatusMessageScreen * statusMessageScreen, int slot_index)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"
#include "../us_guest_types.h"

StatusMessage * StatusMessageScreen_GetMessage(StatusMessageScreen * statusMessageScreen, int slot_index)
{
  rt_native_method_enter(0x00485D00u, "StatusMessageScreen_GetMessage", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(statusMessageScreen)), (uint64_t)(uint32_t)(slot_index));
  GuestStatusMessageScreen *screen = (GuestStatusMessageScreen *)igi_ptr((uintptr_t)(statusMessageScreen));
  uint32_t slot = screen->lines[slot_index].msg;
  /* Reversed Mods: the status screen's Draw calls GetMessage for every live
   * entry, which is the one per-frame spot inside the HUD draw pass where the
   * debug overlay's Dialogue style can paint its own white lines at the
   * status anchor. The gate does nothing unless that style is showing. */
  igi_overlay_draw_dialogue();
  /* Reversed Mods - Code below here updated to add mods to original game:
   * Task_Delete clears a deleted StatusMessage's task pointer in its TaskRef
   * slot while the screen entry can still be flagged live (the HUD overlay's
   * messages self-delete after 210 ticks). Retail dereferenced that null task
   * pointer; report no message instead of faulting. */
  if (slot == 0) {
    return ((StatusMessage *)igi_ptr((uintptr_t)0));
  }
  GuestTaskRef *task_ref = (GuestTaskRef *)igi_ptr((uintptr_t)slot);
  uint32_t message = task_ref->task;
  if (message == 0) {
    return ((StatusMessage *)igi_ptr((uintptr_t)0));
  }
  return ((StatusMessage *)igi_ptr((uintptr_t)message));
}
