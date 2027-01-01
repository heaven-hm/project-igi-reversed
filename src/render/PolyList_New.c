/*
 * Project I.G.I. (2000) - decompiled function 0049A450
 *
 * Name      : PolyList_New
 * Module    : render
 * Signature : int32_t PolyList_New(uint32_t world, int32_t owner, uint32_t * position, uint32_t * rotation, uint32_t tris, uint32_t count, uint32_t flags, int32_t inWorld, uint32_t lit, uint32_t unkB0, uint32_t unkAC)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"
#include "../us_guest_types.h"

int32_t PolyList_New(uint32_t world, int32_t owner, uint32_t * position, uint32_t * rotation, uint32_t tris, uint32_t count, uint32_t flags, int32_t inWorld, uint32_t lit, uint32_t unkB0, uint32_t unkAC)
{
  int32_t intValue1;
  uint32_t uintValue2;
  GuestPolyList *self;
  int32_t word_index;

  intValue1 = Task_New(owner,globalData_00543c64,0);
  self = (GuestPolyList *)igi_ptr((uintptr_t)intValue1);
  self->world = world;
  self->tris = tris;
  self->count = count;
  self->flags = flags;
  self->inWorld = inWorld;
  self->lit = lit;
  self->unkB0 = unkB0;
  self->unkAC = unkAC;
  self->unusedMode = 0;
  if (owner == 0) {
    self->taskRef = 0;
  }
  else {
    uintValue2 = TaskRef_Add((Task *)(uintptr_t)(owner));
    self->taskRef = uintValue2;
  }
  for (word_index = 0; word_index < 6; word_index++) {
    self->position[word_index] = position[word_index];
  }
  for (word_index = 0; word_index < 10; word_index++) {
    self->rotation[word_index] = rotation[word_index];
  }
  if (inWorld != 0) {
    DynCube_ListAdd((Terrain *)(uintptr_t)(world), (DynCubeObj *)(uintptr_t)(intValue1), (int)(0));
  }
  return intValue1;
}
