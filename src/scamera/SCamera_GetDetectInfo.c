/*
 * Project I.G.I. (2000) - decompiled function 00442A30
 *
 * Name      : SCamera_GetDetectInfo
 * Module    : scamera
 * Signature : void SCamera_GetDetectInfo(SCamera * sCamera, char * text)
 * Evidence  : CFG gate FAIL, structural score 1.0, confidence 4/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"

void SCamera_GetDetectInfo(SCamera * sCamera, char * text)
{
  rt_native_method_enter(0x00442A30u, "SCamera_GetDetectInfo", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(sCamera)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(text)));
  uint32_t camera_address = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((sCamera)))));
  uint32_t out_address = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((text)))));
  uint32_t detect_mask;
  uint8_t hidden_flag;
  int32_t word_index;

  /* Reversed Mods: Camera toggle.  While the security cameras are off the
   * camera publishes an empty detect record and the lens AIDetector's target
   * mask is cleared, so the lens cannot match the player and no detector can
   * match the camera.  Turning the cameras back on restores the mask built
   * from the human and camera mask types. */
  if (igi_scamera_mode() == 0) {
    uint32_t lens = *(uint32_t *)igi_ptr((uintptr_t)(camera_address + 0x15c));
    if (lens != 0) {
      uint32_t previous_mask = *(uint32_t *)igi_ptr((uintptr_t)(lens + 0x19c));
      if (previous_mask != 0) {
        *(uint32_t *)igi_ptr((uintptr_t)(lens + 0x19c)) = 0;
        igi_note_camera_mask(lens, previous_mask, 0);
      }
    }
    *(uint32_t *)igi_ptr((uintptr_t)(out_address)) = 0;
    *(uint32_t *)igi_ptr((uintptr_t)(out_address + 0x20)) = 0;
    *(uint8_t *)igi_ptr((uintptr_t)(out_address + 0x24)) = 0;
    *(uint8_t *)igi_ptr((uintptr_t)(out_address + 0x25)) = 0;
    for (word_index = 0; word_index < 6; word_index = word_index + 1)
      *(uint32_t *)igi_ptr((uintptr_t)(out_address + 8 + word_index * 4)) = 0;
    return;
  }
  {
    uint32_t lens = *(uint32_t *)igi_ptr((uintptr_t)(camera_address + 0x15c));
    if (lens != 0 && *(uint32_t *)igi_ptr((uintptr_t)(lens + 0x19c)) == 0) {
      uint32_t restored_mask = Human_GetMaskType() | (uint32_t)SCamera_GetDetectMask();
      *(uint32_t *)igi_ptr((uintptr_t)(lens + 0x19c)) = restored_mask;
      igi_note_camera_mask(lens, 0, restored_mask);
    }
  }

  detect_mask = SCamera_GetDetectMask();
  *(uint32_t *)igi_ptr((uintptr_t)(out_address)) = detect_mask;
  *(uint32_t *)igi_ptr((uintptr_t)(out_address + 0x20)) = 1;
  hidden_flag = *(uint8_t *)igi_ptr((uintptr_t)(camera_address + 0x170));
  *(uint8_t *)igi_ptr((uintptr_t)(out_address + 0x25)) = 1;
  *(uint8_t *)igi_ptr((uintptr_t)(out_address + 0x24)) = (hidden_flag == 0) ? 1 : 0;
  for (word_index = 0; word_index < 6; word_index = word_index + 1) {
    *(uint32_t *)igi_ptr((uintptr_t)(out_address + 8 + word_index * 4)) =
        *(uint32_t *)igi_ptr((uintptr_t)(camera_address + 0x20 + word_index * 4));
  }
  return;
}
