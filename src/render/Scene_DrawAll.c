/*
 * Project I.G.I. (2000) - decompiled function 00497700
 *
 * Name      : Scene_DrawAll
 * Module    : render
 * Signature : void Scene_DrawAll(void)
 * Evidence  : CFG gate PASS, structural score 0.875, confidence 5/6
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

void Scene_DrawAll(void)
{
  GuestScene *active_scene = (GuestScene *)igi_ptr((uintptr_t)0x00BCABA0u);
  GuestScene *current = (GuestScene *)igi_ptr((uintptr_t)globalData_00684100);
  GuestScene *next = (GuestScene *)igi_ptr((uintptr_t)current->next);

  TransContext_Invalidate();
  while (next != NULL) {
    GuestScene *visited = next;
    *active_scene = *current;
    if (current->renderMode != -1) {
      RenderMode_Push((int)(current->renderMode));
    }
    Primitive_Draw((RenderNode *)(uintptr_t)&current->clip[0]);
    RenderQueue_Draw((RenderNode *)(uintptr_t)(current->queues + -0xc + (uint32_t)current->queueCount * 0xc));
    RenderQueue_Init((RenderNode *)(uintptr_t)(current->queues), (int)(current->queueCount));
    if (current->renderMode != -1) {
      RenderMode_Pop();
    }
    current = visited;
    next = (GuestScene *)igi_ptr((uintptr_t)current->next);
  }
  globalData_00684100 = (uint32_t *)&globalData_00684104;
  _globalData_00684108 = &globalData_00684100;
  _globalData_00684104 = 0;
  TransContext_Invalidate();
  Debug_Log();
  return;

}
