/*
 * Project I.G.I. (2000) - decompiled function 00448760
 *
 * Name      : Building_Create
 * Module    : world
 * Signature : void Building_Create(Building * building, void * dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Building_Create(Building * building, void * dataPtr)
{
  int32_t valueB = (int32_t)igi_guest_addr((const void *)(building));
  GuestBuilding *self = (GuestBuilding *)igi_ptr((uintptr_t)(building));
  uint32_t arg = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  uint32_t type;
  uint32_t world;
  uint32_t localVar_20;
  uint32_t localVar_1c;
  uint32_t localVar_18;
  uint32_t localVar_14;
  uint32_t localVar_10;
  uint32_t localVar_c;

  localVar_20 = 0;
  localVar_1c = 0;
  localVar_18 = 0;
  localVar_14 = 0;
  localVar_10 = 0;
  localVar_c = 0;
  type = SectorObject_GetType();
  (*(CodePointer *)(&globalData_00a96ae0)[type & 0xffff])(valueB,arg);
  world = Game_GetWorld(valueB,&localVar_20,0x3f800000,8);
  DynCube_Add(world);
  memset(&self->pos, 0, sizeof(GuestVec3d));
  self->model[0] = 0;
  memset(&self->matrix, 0, sizeof(Matrix));
  self->matrix.m[0] = 1.0f;
  self->matrix.m[4] = 1.0f;
  self->matrix.m[8] = 1.0f;
  return;

}
