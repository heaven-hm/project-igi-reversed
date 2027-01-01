/*
 * Project I.G.I. (2000) - decompiled function 00509450
 *
 * Name      : AIGraph_LoadRoutes
 * Module    : ai
 * Signature : void AIGraph_LoadRoutes(AIGraph * aiGraph, GraphStream ** graphStreamPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "ai.h"
#include "../us_guest_types.h"

void AIGraph_LoadRoutes(AIGraph * aiGraph, GraphStream ** graphStreamPtr)
{
  GuestAIGraph *self = (GuestAIGraph *)igi_ptr((uintptr_t)(aiGraph));
  uint32_t * text = (uint32_t *)igi_ptr((uintptr_t)(graphStreamPtr));
  GraphStream_ReadBlob
            ((GraphStream *)(uintptr_t)(*text), (void *)(uintptr_t)(self->routes), (int)(self->graph.capacity * self->graph.capacity * 8));
  return;

}
