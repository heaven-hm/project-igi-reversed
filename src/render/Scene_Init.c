/*
 * Project I.G.I. (2000) - decompiled function 00497570
 *
 * Name      : Scene_Init
 * Module    : render
 * Signature : void Scene_Init(Scene * scene, int intValue)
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

void Scene_Init(Scene * scene, int intValue)
{
  GuestScene *self = (GuestScene *)igi_ptr((uintptr_t)scene);
  int32_t queues = (int32_t)(intValue);
  uint32_t alloc;
  uint32_t rect[4];

  self->renderMode = 0xffffffff;
  rect[0] = 0;
  rect[1] = 0;
  rect[2] = 0;
  rect[3] = 0;
  Scene_SetRect((Scene *)(uintptr_t)(scene), (const float *)(uintptr_t)(&rect));
  self->queueCount = queues;
  alloc = Mem_Alloc(queues * 0xc,4);
  self->queues = alloc;
  alloc = Mem_Alloc(0xc,4);
  self->extra = alloc;
  RenderQueue_Init((RenderNode *)(uintptr_t)(self->queues), (int)(queues));
  RenderQueue_Init((RenderNode *)(uintptr_t)(self->extra), (int)(1));
  return;

}
