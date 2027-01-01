/*
 * Project I.G.I. (2000) - decompiled function 00530F20
 *
 * Name      : ParticleSystem_IsVisible
 * Module    : fx
 * Signature : int ParticleSystem_IsVisible(const Vec3d * vec3D, float floatValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

int ParticleSystem_IsVisible(const Vec3d * vec3D, float floatValue)
{
  rt_native_method_enter(0x00530F20u, "ParticleSystem_IsVisible", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(vec3D)), (uint64_t)(uint32_t)(floatValue));
  GuestVec3d *point = (GuestVec3d *)igi_ptr((uintptr_t)vec3D);
  GuestVisibility *view = (GuestVisibility *)igi_ptr((uintptr_t)0x00BCAAE0u);
  __typeof__(1.0) radius = (__typeof__(1.0))(floatValue);
  __typeof__(1.0) relX;
  __typeof__(1.0) relY;
  __typeof__(1.0) relZ;
  __typeof__(1.0) axisX;
  __typeof__(1.0) axisY;
  __typeof__(1.0) depth;
  __typeof__(1.0) limitX;
  __typeof__(1.0) limitY;

  relX = point->x - view->center[0];
  relY = point->y - view->center[1];
  relZ = point->z - view->center[2];
  /* Each dot product is kept in a single-precision temporary, exactly as retail stores it
   * to its stack slots before the absolute-value and bound tests. */
  axisX = (__typeof__(1.0))igi_bits_float(igi_float_bits(
      (__typeof__(1.0))view->axis[0] * relX + (__typeof__(1.0))view->axis[1] * relY + (__typeof__(1.0))view->axis[2] * relZ));
  axisY = (__typeof__(1.0))igi_bits_float(igi_float_bits(
      (__typeof__(1.0))view->axis[3] * relX + (__typeof__(1.0))view->axis[4] * relY + (__typeof__(1.0))view->axis[5] * relZ));
  depth = (__typeof__(1.0))igi_bits_float(igi_float_bits(
      (__typeof__(1.0))view->axis[6] * relX + (__typeof__(1.0))view->axis[7] * relY + (__typeof__(1.0))view->axis[8] * relZ)) + radius;
  if (axisX < 0.0) {
    axisX = -axisX;
  }
  if (axisY < 0.0) {
    axisY = -axisY;
  }
  if (depth < 0.0) {
    return 0;
  }
  limitX = (__typeof__(1.0))view->limitX * depth;
  if ((0.0 <= axisX - radius) && (limitX < axisX - radius)) {
    return 0;
  }
  limitY = (__typeof__(1.0))view->limitY * depth;
  if ((0.0 <= axisY - radius) && (limitY < axisY - radius)) {
    return 0;
  }
  return 1;
}
