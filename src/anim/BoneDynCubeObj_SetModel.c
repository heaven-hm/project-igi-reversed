/*
 * Project I.G.I. (2000) - decompiled function 004D9700
 *
 * Name      : BoneDynCubeObj_SetModel
 * Module    : anim
 * Signature : void BoneDynCubeObj_SetModel(BoneDynCubeObj * boneDynCubeObj, void ** dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"
#include "../us_guest_types.h"

void BoneDynCubeObj_SetModel(BoneDynCubeObj * boneDynCubeObj, void ** dataPtr)
{
  int32_t object = (int32_t)igi_guest_addr((const void *)(boneDynCubeObj));
  int32_t model = (int32_t)igi_guest_addr((const void *)(dataPtr));
  long double radius;
  GuestBoneDynCubeObj *self = (GuestBoneDynCubeObj *)igi_ptr((uintptr_t)(boneDynCubeObj));

  if (model != 0) {
    self->model = model;
    radius = (long double)VirModel_GetRadius(model);
    self->radius = (float)radius;
    return;
  }
  Error_Show((const char *)(uintptr_t)(string_VirModel_is_null_0054033c));
  do {
                    // WARNING: Do nothing block with infinite loop
  } while( true );

}
