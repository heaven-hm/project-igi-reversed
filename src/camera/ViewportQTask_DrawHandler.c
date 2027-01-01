/*
 * Project I.G.I. (2000) - decompiled function 004E7E30
 *
 * Name      : ViewportQTask_DrawHandler
 * Module    : camera
 * Signature : void ViewportQTask_DrawHandler(Viewport * viewport)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void ViewportQTask_DrawHandler(Viewport * viewport)
{
  int32_t vector = (int32_t)igi_guest_addr((const void *)(viewport));
  GuestViewport *self = (GuestViewport *)(uintptr_t)vector;
  GuestCamera *camera = (GuestCamera *)(uintptr_t)self->camera;
  float floatValue1;
  float floatValue2;
  float floatValue3;
  float floatValue4;
  int32_t * ptrVal5;
  float floatValue6;
  float floatValue7;
  int32_t mode;
  int32_t mode2;
  uint32_t uintValue10;
  uint32_t * uintPtr11;
  uint32_t * uintPtr12;
  uint32_t * uintPtr13;
  uint32_t * uintPtr14;
  int32_t stackInt_104;
  int32_t stackInt_f8;
  uint32_t stackBytes_e8 [6];
  uint32_t stackBytes_d0 [10];
  uint8_t stackBytes_a8 [168];

  mode = Display_GetMode();
  mode = *(int32_t *)(mode + 4);
  mode2 = Display_GetMode();
  mode2 = *(int32_t *)(mode2 + 8);
  floatValue1 = self->x;
  floatValue2 = self->y;
  floatValue3 = self->w;
  floatValue4 = self->h;
  g_viewport_current = vector;
  ViewSlot_SetCurrent(self->slot);
  floatValue6 = (floatValue4 + floatValue2) * 0.5;
  floatValue1 = floatValue1 * (float)mode;
  floatValue7 = ((floatValue2 - floatValue6) * camera->aspect + floatValue6) * (float)mode2;
  floatValue2 = camera->aspect;
  self->rect[0] = (float)(int32_t)(int64_t)ROUND(floatValue1);
  stackInt_104 = (int32_t)(int64_t)ROUND(floatValue7);
  self->rect[1] = (float)stackInt_104;
  self->rect[2] = (float)(int32_t)(int64_t)ROUND(floatValue3 * (float)mode - floatValue1);
  stackInt_f8 = (int32_t)(int64_t)ROUND(((floatValue4 - floatValue6) * floatValue2 + floatValue6) * (float)mode2 - floatValue7);
  self->rect[3] = (float)stackInt_f8;
  Scene_SetRect((Scene *)(uintptr_t)(vector + 0x54), (const float *)(uintptr_t)((float *)(vector + 0x34)));
  Scene_Select((Scene *)(uintptr_t)(vector + 0x54), (int)(1));
  uintPtr12 = (uint32_t *)(uintptr_t)self->camera;
  uintPtr11 = uintPtr12;
  uintPtr14 = stackBytes_d0;
  for (mode = 10; mode != 0; mode = mode + -1) {
    *uintPtr14 = *uintPtr11;
    uintPtr11 = uintPtr11 + 1;
    uintPtr14 = uintPtr14 + 1;
  }
  uintPtr11 = uintPtr12 + 10;
  uintPtr14 = stackBytes_e8;
  for (mode = 6; mode != 0; mode = mode + -1) {
    *uintPtr14 = *uintPtr11;
    uintPtr11 = uintPtr11 + 1;
    uintPtr14 = uintPtr14 + 1;
  }
  TransContext_Create((TransContext *)(uintptr_t)(stackBytes_a8), (const float *)(uintptr_t)(stackBytes_d0), (const double *)(uintptr_t)(stackBytes_e8), (float)((float)uintPtr12[0x10] * self->fovScale));
  TransContext_SetUnk5C((TransContext *)(uintptr_t)(stackBytes_a8), (float)(0x3f800000));
  TransContext_Select((TransContext *)(uintptr_t)(stackBytes_a8));
  g_fog_enable = self->fog;
  uintPtr12 = &globalData_00a5ebe0;
  do {
    if ((CodePointer *)*uintPtr12 != (CodePointer *)0x0) {
      (*(CodePointer *)*uintPtr12)(self->camera);
    }
    uintPtr12 = uintPtr12 + 1;
  } while ((int32_t)uintPtr12 < 0xa5ec1c);
  SortRender_Begin((SortList *)(uintptr_t)(self->sortList));
  uintPtr13 = *(uint32_t **)(vector + 8);
  if ((*uintPtr13 != 0) && (uintPtr13 != (uint32_t *)0x0)) {
    do {
      ptrVal5 = (int32_t *)*uintPtr13;
      if (ptrVal5 == (int32_t *)0x0) {
        uintValue10 = 0;
      }
      else {
        uintValue10 = -(uint32_t)(*ptrVal5 != 0) & (uint32_t)ptrVal5;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = uintValue10;
      g_task_stack_top = g_task_stack_top + 1;
      mode = Screen_GetDrawEvent();
      if ((CodePointer *)(&globalData_00a96ae0)[mode * 0x180 + (uint32_t)(uint16_t)uintPtr13[7]] != (CodePointer *)0x0) {
        (*(CodePointer *)(&globalData_00a96ae0)[mode * 0x180 + (uint32_t)(uint16_t)uintPtr13[7]])(uintPtr13);
      }
      g_task_stack_top = g_task_stack_top + -1;
      uintPtr13 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[g_task_stack_top]);
    } while (uintPtr13 != (uint32_t *)0x0);
  }
  SortRender_Submit((SortList *)(uintptr_t)(self->sortList));
  TransContext_Queue((const TransContext *)(uintptr_t)(stackBytes_a8));
  g_viewport_current = 0;
  *(int32_t *)(&globalData_00a5ec1c + g_viewport_drawn_count * 4) = vector;
  g_viewport_drawn_count = g_viewport_drawn_count + 1;
  Debug_Log();
  Scene_DrawAll();
  return;

}
