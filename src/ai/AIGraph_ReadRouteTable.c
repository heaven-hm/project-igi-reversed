/*
 * Project I.G.I. (2000) - decompiled function 005092A0
 *
 * Name      : AIGraph_ReadRouteTable
 * Module    : ai
 * Signature : void AIGraph_ReadRouteTable(GraphStreamValue * graphStreamValue)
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

/* GraphStreamValue guest layout (graphnode/graphnodetypes.h:11). */
typedef struct GuestGraphStreamValue {
    uint32_t stream;                /* 0x00 */
    uint32_t graph;                 /* 0x04 */
    uint32_t node;                  /* 0x08 */
    uint32_t link;                  /* 0x0C */
    int32_t type;                   /* 0x10 */
} GuestGraphStreamValue;
_Static_assert(sizeof(GuestGraphStreamValue) == 0x14, "GuestGraphStreamValue");
_Static_assert(offsetof(GuestGraphStreamValue, graph) == 0x04, "GuestGraphStreamValue.graph");

void AIGraph_ReadRouteTable(GraphStreamValue * graphStreamValue)
{
  GuestGraphStreamValue *self = (GuestGraphStreamValue *)igi_ptr((uintptr_t)(graphStreamValue));
  int32_t intValue1;

  intValue1 = self->graph;
  AIGraph_AllocRoutes((AIGraph *)(uintptr_t)(intValue1));
  if (*(int32_t *)(intValue1 + 0xb8) != 0) {
    GraphStream_ReadValue
              ((GraphStreamValue *)(uintptr_t)((int32_t)igi_guest_addr(self)), (void *)(uintptr_t)(*(int32_t *)(intValue1 + 0xb8)), (int)(*(int32_t *)(intValue1 + 0x58) * *(int32_t *)(intValue1 + 0x58) * 8));
  }
  return;

}
