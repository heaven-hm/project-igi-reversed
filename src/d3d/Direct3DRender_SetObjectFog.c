/*
 * Project I.G.I. (2000) - decompiled function 0049CBE0
 *
 * Name      : Direct3DRender_SetObjectFog
 * Module    : d3d
 * Signature : void Direct3DRender_SetObjectFog(ModelObj * modelObj, MeshHeader * meshHeader)
 * Evidence  : CFG gate PASS, structural score 0.0, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "d3d.h"
#include "../us_guest_types.h"

void Direct3DRender_SetObjectFog(ModelObj * modelObj, MeshHeader * meshHeader)
{
  GuestModelObj *model = (GuestModelObj *)igi_ptr((uintptr_t)(modelObj));
  GuestMeshHeader *mesh = (GuestMeshHeader *)igi_ptr((uintptr_t)(meshHeader));
  double localVar_18;
  double localVar_10;
  double localVar_8;

  localVar_18 = (double)(model->basis[0][0] * mesh->center[0] +
                      model->basis[0][1] * mesh->center[1] +
                      model->basis[0][2] * mesh->center[2] +
                     (float)model->position[0]);
  localVar_10 = (double)(model->basis[1][0] * mesh->center[0] +
                      model->basis[1][1] * mesh->center[1] +
                      model->basis[1][2] * mesh->center[2] +
                     (float)model->position[1]);
  localVar_8 = (double)(model->basis[2][0] * mesh->center[0] +
                     model->basis[2][1] * mesh->center[1] +
                     model->basis[2][2] * mesh->center[2] +
                    (float)model->position[2]);
  Fog_SetRange((const Vec3d *)&localVar_18, (float)mesh->sphereBits);
  return;

}
