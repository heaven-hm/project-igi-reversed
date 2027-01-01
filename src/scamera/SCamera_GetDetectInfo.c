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
#include "../us_guest_types.h"

void SCamera_GetDetectInfo(SCamera * sCamera, char * text)
{
  rt_native_method_enter(0x00442A30u, "SCamera_GetDetectInfo", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(sCamera)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(text)));
  uint32_t camera_address = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((sCamera)))));
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)(sCamera));
  GuestCameraDetectRecord *record = (GuestCameraDetectRecord *)igi_ptr((uintptr_t)(text));
  uint32_t detect_mask;
  uint8_t hidden_flag;

  /* Reversed Mods: Camera toggle.  While the security cameras are off the
   * camera publishes an empty detect record and the lens AIDetector's target
   * mask is cleared, so the lens cannot match the player and no detector can
   * match the camera.  Turning the cameras back on restores the mask built
   * from the human and camera mask types. */
  if (igi_scamera_mode() == 0) {
    uint32_t lens_address = camera->lens;
    if (lens_address != 0) {
      GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)lens_address);
      uint32_t previous_mask = lens->detector.targetMask;
      if (previous_mask != 0) {
        lens->detector.targetMask = 0;
        igi_note_camera_mask(lens_address, previous_mask, 0);
      }
    }
    record->mask = 0;
    record->hasTarget = 0;
    record->visible = 0;
    record->detected = 0;
    for (int word_index = 0; word_index < 6; word_index++)
      record->position[word_index] = 0;
    return;
  }
  {
    uint32_t lens_address = camera->lens;
    if (lens_address != 0) {
      GuestSCameraLens *lens = (GuestSCameraLens *)igi_ptr((uintptr_t)lens_address);
      if (lens->detector.targetMask == 0) {
        uint32_t restored_mask = Human_GetMaskType() | (uint32_t)SCamera_GetDetectMask();
        lens->detector.targetMask = restored_mask;
        igi_note_camera_mask(lens_address, 0, restored_mask);
      }
    }
  }

  detect_mask = SCamera_GetDetectMask();
  record->mask = (int32_t)detect_mask;
  record->hasTarget = 1;
  hidden_flag = camera->exploded;
  record->detected = 1;
  record->visible = (hidden_flag == 0) ? 1 : 0;
  for (int word_index = 0; word_index < 6; word_index++) {
    record->position[word_index] = camera->object.posWords[word_index];
  }
  return;
}
