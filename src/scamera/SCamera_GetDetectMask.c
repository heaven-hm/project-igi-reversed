/*
 * Project I.G.I. (2000) - decompiled function 00443670
 *
 * Name      : SCamera_GetDetectMask
 * Module    : scamera
 * Signature : int SCamera_GetDetectMask(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"

int SCamera_GetDetectMask(void)
{
  rt_native_method_enter(0x00443670u, "SCamera_GetDetectMask", 0u);
  /* Reversed Mods: Camera toggle.  An off camera publishes no detect mask, so
   * masks built from it never match the camera task. */
  if (igi_scamera_mode() == 0)
    return 0;
  return (int)(g_s_camera_detect_mask);

}
