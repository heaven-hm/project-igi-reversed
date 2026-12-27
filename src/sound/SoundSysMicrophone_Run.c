/*
 * Project I.G.I. (2000) - decompiled function 004EBCD0
 *
 * Name      : SoundSysMicrophone_Run
 * Module    : sound
 * Signature : void SoundSysMicrophone_Run(SoundSysMicrophone * soundSysMicrophone)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"
void SoundSysMicrophone_Run(SoundSysMicrophone * soundSysMicrophone)
{
  rt_native_method_enter(0x004EBCD0u, "SoundSysMicrophone_Run", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(soundSysMicrophone)));
  uint32_t matrix = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((soundSysMicrophone)))));
  uint32_t tasks = *(uint32_t *)igi_ptr((uintptr_t)0x00A5E60Cu);
  int32_t task_count = *(int32_t *)igi_ptr((uintptr_t)tasks);
  uint32_t offset = 8u;
  /* Retail passes the address of a two-field stack local (the microphone pointer, then
     a one-byte flag) to the handler. It lives in guest scratch for the duration of this
     call; the dispatch trampoline releases it when the body returns, so a per-call
     allocation matches retail's stack lifetime instead of keeping a cached address that
     could overlap an enclosing body's live scratch block. */
  uint32_t state_address = scratch_alloc(8u, 4u);
  for (int32_t index = 0; index < task_count; index++) {
    uint32_t object = *(uint32_t *)igi_ptr((uintptr_t)(tasks + offset));
    uint16_t event_type = *(uint16_t *)igi_ptr((uintptr_t)(object + 0x1cu));
    uint32_t slot = (uint32_t)event_type + (uint32_t)globalData_0054db6a * 0x180u;
    GuestCodePointer handler = igi_guest_code_pointer(0x00A96AE0u + slot * 4u);
    if (handler != 0) {
      /* Retail pushes the record before the object (0x004EBD16), so the handler reads both. */
      *(uint32_t *)igi_ptr((uintptr_t)state_address) = matrix;
      *((uint8_t *)igi_ptr((uintptr_t)(state_address + 4u))) = 1u;
      uint32_t arguments[2] = { object, state_address };
      (void)igi_call_guest(handler, 2u, arguments);
    }
    offset += 4u;
  }
  uint32_t current = *(uint32_t *)igi_ptr((uintptr_t)(matrix + 8u));
  if (current != 0 && *(uint32_t *)igi_ptr((uintptr_t)current) != 0) {
    while (current != 0) {
      uint32_t child = *(uint32_t *)igi_ptr((uintptr_t)current);
      uint32_t value = 0;
      if (child != 0 && *(uint32_t *)igi_ptr((uintptr_t)child) != 0)
        value = child;
      uint32_t depth = globalData_00afa7e0;
      *(uint32_t *)igi_ptr((uintptr_t)(0x00AFA6E0u + depth * 4u)) = value;
      globalData_00afa7e0 = depth + 1u;
      uint32_t event_type = (uint16_t)*(uint32_t *)igi_ptr((uintptr_t)(current + 0x1cu));
      GuestCodePointer handler = igi_guest_code_pointer(0x00A970E0u + event_type * 4u);
      if (handler != 0) {
        uint32_t arguments[1] = { current };
        (void)igi_call_guest(handler, 1u, arguments);
      }
      uint32_t next = *(uint32_t *)igi_ptr((uintptr_t)(0x00AFA6DCu + globalData_00afa7e0 * 4u));
      globalData_00afa7e0 = globalData_00afa7e0 - 1u;
      current = next;
    }
  }
  return;
}
