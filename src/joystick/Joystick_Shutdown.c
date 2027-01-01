/*
 * Project I.G.I. (2000) - decompiled function 00509E90
 *
 * Name      : Joystick_Shutdown
 * Module    : joystick
 * Signature : void Joystick_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "joystick.h"
#include "../us_guest_types.h"
void Joystick_Shutdown(void)
{
  rt_native_method_enter(0x00509E90u, "Joystick_Shutdown", 0u);
  if (g_joy_di == 0) {
    g_joy_count = 0;
    return;
  }
  int32_t count = g_joy_count;
  for (int32_t index = 0; index < count; index++) {
    uint32_t object = *(uint32_t *)igi_ptr((uintptr_t)(0x00A7B4E0u + (uint32_t)index * 4u));
    if (object != 0) {
      GuestComObject *device = (GuestComObject *)igi_ptr((uintptr_t)object);
      uint32_t vtable = device->vtable;
      GuestCodePointer handler20 = igi_guest_code_pointer(vtable + 0x20u);
      GuestCodePointer handler8 = igi_guest_code_pointer(vtable + 8u);
      uint32_t arguments[1] = { object };
      (void)igi_call_guest(handler20, 1u, arguments);
      (void)igi_call_guest(handler8, 1u, arguments);
      *(uint32_t *)igi_ptr((uintptr_t)(0x00A7B4E0u + (uint32_t)index * 4u)) = 0;
    }
  }
  uint32_t device = g_joy_di;
  GuestComObject *directInput = (GuestComObject *)igi_ptr((uintptr_t)device);
  uint32_t vtable = directInput->vtable;
  GuestCodePointer handler8 = igi_guest_code_pointer(vtable + 8u);
  uint32_t arguments[1] = { device };
  (void)igi_call_guest(handler8, 1u, arguments);
  g_joy_di = 0;
  g_joy_count = 0;
  return;
}
