/*
 * Project I.G.I. (2000) - decompiled function 004F9620
 *
 * Name      : Graph_Grow
 * Module    : graph
 * Signature : void Graph_Grow(Graph * graph, int intValue)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "graph.h"

void Graph_Grow(Graph * graph, int intValue)
{
  int32_t group = (int32_t)igi_guest_addr((const void *)(graph));
  GuestGraph *graphView = (GuestGraph *)(uintptr_t)group;
  int32_t itemId = (int32_t)(intValue);
  int32_t intValue1;
  uint32_t * uintPtr2;
  int32_t nodeSize;
  uint32_t alloc;
  uint32_t uintValue5;
  uint32_t allocEvent;
  uint32_t * uintPtr7;
  uint32_t * uintPtr8;

  uintPtr2 = (uint32_t *)(uintptr_t)graphView->nodes;
  intValue1 = graphView->capacity + ((itemId - graphView->capacity) / 100 + 1) * 100;
  nodeSize = Graph_GetNodeSize((Graph *)(uintptr_t)(group));
  alloc = Mem_Alloc(nodeSize * intValue1,4);
  graphView->nodes = alloc;
  Graph_ClearNodes((Graph *)(uintptr_t)(group), (int)(intValue1));
  if (uintPtr2 != (uint32_t *)0x0) {
    uintValue5 = graphView->capacity * nodeSize;
    uintPtr7 = uintPtr2;
    uintPtr8 = (uint32_t *)(uintptr_t)graphView->nodes;
    for (allocEvent = uintValue5 >> 2; allocEvent != 0; allocEvent = allocEvent - 1) {
      *uintPtr8 = *uintPtr7;
      uintPtr7 = uintPtr7 + 1;
      uintPtr8 = uintPtr8 + 1;
    }
    for (uintValue5 = uintValue5 & 3; uintValue5 != 0; uintValue5 = uintValue5 - 1) {
      *(uint8_t *)uintPtr8 = *(uint8_t *)uintPtr7;
      uintPtr7 = (uint32_t *)((int32_t)uintPtr7 + 1);
      uintPtr8 = (uint32_t *)((int32_t)uintPtr8 + 1);
    }
    Mem_Free((void *)(uintptr_t)(uintPtr2));
  }
  graphView->capacity = intValue1;
  allocEvent = Graph_GetAllocEvent();
  if ((CodePointer *)(&globalData_00a96ae0)[(allocEvent & 0xff) * 0x180 + (uint32_t)graphView->taskType] !=
      (CodePointer *)0x0) {
    (*(CodePointer *)(&globalData_00a96ae0)[(allocEvent & 0xff) * 0x180 + (uint32_t)graphView->taskType])
              (group,0);
  }
  return;

}
