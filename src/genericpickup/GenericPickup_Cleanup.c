/*
 * Project I.G.I. (2000) - decompiled function 0046C750
 *
 * Name      : GenericPickup_Cleanup
 * Module    : genericpickup
 * Signature : uint32_t GenericPickup_Cleanup(int32_t param1, uint32_t param2)
 * Evidence  : CFG gate PASS, structural score 0.167, confidence 5/6
 * Naming    : catalog (catalog-only)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "genericpickup.h"

uint32_t GenericPickup_Cleanup(int32_t param1, uint32_t param2)
{
  GuestGenericPickup * self = (GuestGenericPickup *)(uintptr_t)param1;
  float floatValue1;
  int32_t * ptrVal2;
  uint32_t world;
  uint32_t event0;
  uint32_t * uintPtr5;
  long double radius;

  if ((self->active == '\0') && (self->actionRequested == '\0')) {
    if (self->rangeB <= self->rangeC) {
      floatValue1 = self->rangeC;
    }
    else {
      floatValue1 = self->rangeB;
    }
    if (self->rangeA <= floatValue1) {
      if (self->rangeB <= self->rangeC) {
        floatValue1 = self->rangeC;
      }
      else {
        floatValue1 = self->rangeB;
      }
    }
    else {
      floatValue1 = self->rangeA;
    }
    radius = (long double)VirModel_GetRadius(self->model,2);
    world = Game_GetWorld(param1,param1 + 0xf0,(float)(radius * (long double)floatValue1));
    DynCube_Add(world);
    world = DynCubeObj_GetPosition(param1);
    world = Game_GetWorld(param1,world);
    Sector_AddObject(world);
    self->active = 1;
  }
  uintPtr5 = (uint32_t *)(uintptr_t)self->task.head;
  if ((*uintPtr5 != 0) && (uintPtr5 != (uint32_t *)0x0)) {
    do {
      ptrVal2 = (int32_t *)*uintPtr5;
      if (ptrVal2 == (int32_t *)0x0) {
        event0 = 0;
      }
      else {
        event0 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = event0;
      g_task_stack_top = g_task_stack_top + 1;
      event0 = World_GetEvent0();
      if ((CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(event0 & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr5[7]])(uintPtr5,param2)
        ;
      }
      g_task_stack_top = g_task_stack_top + -1;
      uintPtr5 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
    } while (uintPtr5 != (uint32_t *)0x0);
  }
  return 0;
}
