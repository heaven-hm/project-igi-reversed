/*
 * Project I.G.I. (2000) - decompiled function 00476670
 *
 * Name      : M203_New
 * Module    : core
 * Signature : int32_t M203_New(uint32_t parent, int32_t owner, int32_t other, uint32_t * position, uint32_t * matrix, uint32_t * velocity, uint32_t model, uint32_t damage, uint32_t power)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

int32_t M203_New(uint32_t parent, int32_t owner, int32_t other, uint32_t * position, uint32_t * matrix, uint32_t * velocity, uint32_t model, uint32_t damage, uint32_t power)
{
  uint16_t extraOutVar;
  int32_t intValue1;
  uint32_t find;
  int32_t intValue3;
  uint32_t * uintPtr4;

  Mem_PushMode(1);
  intValue1 = Task_New(parent,((uint32_t)(((uint64_t)(extraOutVar) << 16) | ((uint64_t)(g_m203_type) & 0xFFFFULL))),0);
  GuestM203 *m203 = (GuestM203 *)igi_ptr((uintptr_t)intValue1);
  if (owner != 0) {
    find = TaskRef_Add((Task *)(uintptr_t)(owner));
    m203->owner = find;
  }
  if (other != 0) {
    find = TaskRef_Add((Task *)(uintptr_t)(other));
    m203->other = find;
  }
  uintPtr4 = (uint32_t *)&m203->position;
  for (intValue3 = 6; intValue3 != 0; intValue3 = intValue3 + -1) {
    *uintPtr4 = *position;
    position = position + 1;
    uintPtr4 = uintPtr4 + 1;
  }
  uintPtr4 = (uint32_t *)&m203->object.matrix;
  for (intValue3 = 10; intValue3 != 0; intValue3 = intValue3 + -1) {
    *uintPtr4 = *matrix;
    matrix = matrix + 1;
    uintPtr4 = uintPtr4 + 1;
  }
  m203->velocity[0] = ((float *)velocity)[0];
  m203->velocity[1] = ((float *)velocity)[1];
  m203->velocity[2] = ((float *)velocity)[2];
  find = VirModel_Find((const char *)(uintptr_t)(model));
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(intValue1), (void **)(uintptr_t)(find));
  *(uint32_t *)&m203->damage = damage;
  m203->power = power;
  Mem_PopMode();
  return intValue1;
}
