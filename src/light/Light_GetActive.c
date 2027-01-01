/*
 * Project I.G.I. (2000) - decompiled function 004DAA20
 *
 * Name      : Light_GetActive
 * Module    : light
 * Signature : uint32_t Light_GetActive(int32_t * count)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "light.h"

uint32_t Light_GetActive(int32_t * count)
{
  rt_native_method_enter(0x004DAA20u, "Light_GetActive", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(count)));
  int32_t pending_count;
  uint32_t * pending_entry;
  uint32_t * active_entry;

  rt_native_method_enter(0x004DAA20u, "Light_GetActive", 1u,
                         (uint64_t)(uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((count))))));
  /* Retail copies the pending lights onto the end of the active array (`rep movsd` from
     0x00b04200 to 0x00b01a00 + count*4), bumps the active count and returns the first slot it
     wrote, which `lea eax,[eax*4+0xb01a00]` leaves in eax. */
  pending_entry = &globalData_00b04200;
  active_entry = (uint32_t *)igi_ptr((uintptr_t)(0x00B01A00u + (uint32_t)g_light_frame_used * 4u));
  for (pending_count = g_light_stack_count; pending_count != 0; pending_count = pending_count + -1) {
    *active_entry = *pending_entry;
    pending_entry = (uint32_t *)igi_ptr((uintptr_t)((uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(pending_entry)))) + 4u));
    active_entry = (uint32_t *)igi_ptr((uintptr_t)((uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)(active_entry)))) + 4u));
  }
  g_light_frame_used = g_light_frame_used + g_light_stack_count;
  *count = g_light_stack_count;
  return (uint32_t)(0x00B01A00u + (uint32_t)(g_light_frame_used - g_light_stack_count) * 4u);
}
