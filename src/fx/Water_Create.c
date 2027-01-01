/*
 * Project I.G.I. (2000) - decompiled function 00518B90
 *
 * Name      : Water_Create
 * Module    : fx
 * Signature : void Water_Create(Water * water)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "fx.h"
#include "../us_guest_types.h"

#define US_TERRAIN_PTR_ADDR 0x00A44344u
#define US_WATER_LIST_BASE 0x00A80200u /* Water task registry */
#define US_WATER_COUNT_ADDR 0x00A8101Cu
#define US_WATER_CURSOR_ADDR 0x00A81020u

void Water_Create(Water * water)
{
  GuestWater *obj = (GuestWater *)igi_ptr((uintptr_t)water);
  uint32_t self = (uint32_t)igi_guest_addr(water);
  uint32_t *entries = (uint32_t *)igi_ptr((uintptr_t)US_WATER_LIST_BASE);
  int32_t *count = (int32_t *)igi_ptr((uintptr_t)US_WATER_COUNT_ADDR);
  uint32_t find;

  obj->world = *(uint32_t *)igi_ptr((uintptr_t)US_TERRAIN_PTR_ADDR);
  for (int bound = 0; bound < 6; bound++)
    obj->bounds[bound] = 0.0;
  obj->field4c24 = 10;
  obj->field4c34 = 0x200;
  obj->field4c18 = 0;
  obj->level = 0.0f;
  obj->field4c28 = 0;
  obj->field4c2c = 0;
  obj->field4c30 = 0;
  obj->id = 0;
  obj->field4c38 = -1;
  obj->field4c3c = -1;
  obj->field4c40 = -1;
  obj->field4c44 = -1;
  find = (uint32_t)igi_guest_addr(VirModel_Find(((void *)igi_ptr((uintptr_t)(string_johan_0053c918)))));
  RigidDynCubeObj_Init(obj->world, (int32_t)self, find);
  DynCube_Add((int32_t)obj->world, (int32_t)self,
              (void *)igi_ptr((uintptr_t)(self + 0x4bd0)), 0x45800000, 2);
  *(int32_t *)igi_ptr((uintptr_t)US_WATER_CURSOR_ADDR) = 0;
  entries[*count] = self;
  *count = *count + 1;
}
