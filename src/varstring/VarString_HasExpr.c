/*
 * Project I.G.I. (2000) - decompiled function 004F16C0
 *
 * Name      : VarString_HasExpr
 * Module    : varstring
 * Signature : char VarString_HasExpr(VarString * varString)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "varstring.h"
#include "../us_guest_types.h"
#include "../globals.h"

/* Reversed Mods: Camera toggle.  The in-game console command in levels 1 and
 * 13 takes the security cameras offline by making the SCamera task's On
 * Expression evaluate false, which SCamera_Run stores in the camera on flag at
 * +0x168; SCameraLens_Run reads that flag and takes its inactive path.  The
 * camera's On Expression VarString sits at SCamera+0x174, so while the toggle
 * is off this reports "no expression" for that one VarString and clears the on
 * flag: SCamera_Run then leaves the flag at 0 for the lens's own inactive path.
 * Turning the cameras back on lets the level's expression drive the flag. */
static int igi_scamera_expression_off(VarString * varString)
{
  uint32_t address = (uint32_t)igi_guest_addr((const void *)(varString));
  uint16_t scamera_type = globalData_0057c180;
  if (igi_scamera_mode() != 0 || scamera_type == 0 || address < 0x174u)
    return 0;
  uint32_t camera = address - 0x174u;
  uint16_t task_type = *(uint16_t *)igi_ptr((uintptr_t)(camera + 0x1cu));
  if (task_type != scamera_type)
    return 0;
  uint32_t previous_active = *(uint8_t *)igi_ptr((uintptr_t)(camera + 0x168u));
  *(uint8_t *)igi_ptr((uintptr_t)(camera + 0x168u)) = 0;
  igi_note_camera_active(camera, previous_active, 0);
  return 1;
}

char VarString_HasExpr(VarString * varString)
{
  rt_native_method_enter(0x004F16C0u, "VarString_HasExpr", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(varString)));
  GuestVarString *self = (GuestVarString *)igi_ptr((uintptr_t)(varString));
  if (igi_scamera_expression_off(varString))
    return (char)(false);
  /* Reversed Mods: Alarm toggle.  With the alarm off, a live AlarmControl's
   * Trigger and Alarm Expression read as absent so the guest Run cannot set
   * isTrigger/isAlarm again. */
  if (igi_alarm_expr_hidden((uint32_t)igi_guest_addr((const void *)(varString))))
    return (char)(false);
  if (self->text == 0) {
    return (char)(false);
  }
  if (*((char *)igi_ptr((uintptr_t)(self->expanded))) == '\0') {
    return (char)(false);
  }
  return (char)(self->expr != 0);

}
