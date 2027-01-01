/*
 * Project I.G.I. (2000) - decompiled function 004E8110
 *
 * Name      : Viewport_New
 * Module    : camera
 * Signature : Viewport * Viewport_New(void * dataPtr, float floatValue, float floatValue2, float floatValue3, float floatValue4, void * dataPtr2, Camera * camera2, int intValue, int intValue3, int intValue4, int intValue5, float floatValue5)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

Viewport * Viewport_New(void * dataPtr, float floatValue, float floatValue2, float floatValue3, float floatValue4, void * dataPtr2, Camera * camera2, int intValue, int intValue3, int intValue4, int intValue5, float floatValue5)
{
  uint32_t parent = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  uint32_t coordX = (uint32_t)(floatValue);
  uint32_t coordY = (uint32_t)(floatValue2);
  uint32_t weight = (uint32_t)(floatValue3);
  uint32_t handle = (uint32_t)(floatValue4);
  uint32_t world = (uint32_t)igi_guest_addr((const void *)(dataPtr2));
  uint32_t camera = (uint32_t)igi_guest_addr((const void *)(camera2));
  uint32_t unused = (uint32_t)(intValue);
  uint32_t unkA0 = (uint32_t)(intValue3);
  uint32_t unkA4 = (uint32_t)(intValue4);
  uint32_t unkA8 = (uint32_t)(intValue5);
  uint32_t fovScale = (uint32_t)(floatValue5);
  uint32_t type;
  int32_t intValue2;

  type = Viewport_GetType(0);
  intValue2 = Task_New(parent,type);
  GuestViewport *self = (GuestViewport *)igi_ptr((uintptr_t)intValue2);
  self->world3d = 1;
  self->fog = 1;
  self->lists[0] = 1;
  self->lists[1] = 1;
  self->lists[2] = 1;
  self->lists[3] = 1;
  self->lists[4] = 1;
  self->lists[5] = 1;
  self->lists[6] = 1;
  self->lists[7] = 1;
  self->lists[8] = 1;
  ViewSlot_Alloc((int *)(uintptr_t)(intValue2 + 0xac));
  if (g_viewport_count == 0) {
    Debug_Log();
  }
  g_viewport_count = g_viewport_count + 1;
  self->y = igi_bits_float(coordY);
  self->x = igi_bits_float(coordX);
  self->unkA0 = (int32_t)unkA0;
  self->w = igi_bits_float(weight);
  self->h = igi_bits_float(handle);
  self->fovScale = igi_bits_float(fovScale);
  self->unkA4 = (int32_t)unkA4;
  self->unkA8 = (int32_t)unkA8;
  self->world = world;
  self->camera = camera;
  Scene_Init((Scene *)(uintptr_t)(intValue2 + 0x54), (int)(0x100));
  type = SortRender_NewList((int)(5000));
  self->sortList = type;
  return (Viewport *)igi_guest_ptr((uint32_t)(intValue2));

}
