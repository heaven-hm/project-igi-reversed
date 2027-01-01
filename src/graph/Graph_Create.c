/*
 * Project I.G.I. (2000) - decompiled function 004F90B0
 *
 * Name      : Graph_Create
 * Module    : graph
 * Signature : uint32_t Graph_Create(int32_t group)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "graph.h"

uint32_t Graph_Create(int32_t group)
{
  uint16_t uintValue1;
  char charValue2;
  uint32_t * alloc;
  uint32_t type;

  GuestGraph *graphView = (GuestGraph *)(uintptr_t)group;
  graphView->field20[0] = 0;
  graphView->field20[2] = 0;
  graphView->field20[4] = 0;
  graphView->id = -1;
  graphView->field54 = 0;
  graphView->capacity = 0;
  graphView->nodeCount = 0;
  graphView->linkCount = 0;
  graphView->field65 = 0;
  graphView->field68 = 0;
  graphView->field69 = 0;
  graphView->field66 = 0;
  graphView->field67 = 0;
  graphView->field20[1] = 0;
  graphView->field20[3] = 0;
  graphView->field20[5] = 0;
  graphView->nodes = 0;
  alloc = (uint32_t *)Mem_Alloc(0xc,4);
  type = TaskRef_Add((Task *)(uintptr_t)(group));
  alloc[2] = type;
  alloc[1] = 0;
  *alloc = 0;
  List_AddTail((List *)(uintptr_t)(&g_graph_refs), (Node *)(uintptr_t)(alloc));
  uintValue1 = ((GuestTask *)(uintptr_t)((GuestTask *)graphView)->parent)->type;
  graphView->field20[0] = 0;
  graphView->field20[2] = 0;
  graphView->field20[4] = 0;
  graphView->field20[1] = 0;
  graphView->field20[3] = 0;
  graphView->field20[5] = 0;
  graphView->field64 = 0;
  type = RigidDynCubeObj_GetType();
  charValue2 = TaskType_IsA((uint16_t)(uintValue1), (uint16_t)(type));
  if (charValue2 != '\0') {
    graphView->field64 = 1;
  }
  *(uint32_t **)(group + 0x78) = (uint32_t *)(group + 0x70);
  graphView->listNext = 0;
  graphView->listPrev = (uint32_t)(group + 0x74);
  return 0;
}
