/*
 * Project I.G.I. (2000) - decompiled function 004F9510
 *
 * Name      : Graph_AddNode
 * Module    : graph
 * Signature : int32_t * Graph_AddNode(int32_t group, int32_t itemId, int32_t * position, int32_t gamma, double radius, int32_t material, char * criteria)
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

int32_t * Graph_AddNode(int32_t group, int32_t itemId, int32_t * position, int32_t gamma, double radius, int32_t material, char * criteria)
{
  char charValue1;
  int32_t node;
  int32_t nodeSize;
  uint32_t uintValue4;
  uint32_t uintValue5;
  int32_t * ptrVal6;
  int32_t * ptrVal7;
  char * charPtr8;
  int32_t * ptrVal9;
  GuestGraph *graphView = (GuestGraph *)(uintptr_t)group;

  if (999 < itemId) {
    return (int32_t *)0x0;
  }
  if (graphView->capacity <= itemId) {
    Graph_Grow((Graph *)(uintptr_t)(group), (int)(itemId));
  }
  node = Graph_GetNode((Graph *)(uintptr_t)(group), (int)(itemId));
  if (node != 0) {
    Error_Show((const char *)(uintptr_t)(string_GRAPHNODE_ID_ALREADY_USED_0054e3ac));
    do {
                    // WARNING: Do nothing block with infinite loop
    } while( true );
  }
  nodeSize = Graph_GetNodeSize((Graph *)(uintptr_t)(group));
  node = graphView->nodes;
  ptrVal6 = (int32_t *)(nodeSize * itemId + node);
  GuestGraphNode *nodeView = (GuestGraphNode *)(uintptr_t)ptrVal6;
  nodeView->radius2 = (float)(radius + radius);
  nodeView->radius = igi_bits_float((uint32_t)(int32_t)radius);
  nodeView->gamma = gamma;
  uintValue4 = 0xffffffff;
  nodeView->itemId = itemId;
  nodeView->field2c = -1;
  do {
    charPtr8 = criteria;
    if (uintValue4 == 0) break;
    uintValue4 = uintValue4 - 1;
    charPtr8 = criteria + 1;
    charValue1 = *criteria;
    criteria = charPtr8;
  } while (charValue1 != '\0');
  uintValue4 = ~uintValue4;
  ptrVal7 = (int32_t *)(charPtr8 - uintValue4);
  ptrVal9 = (int32_t *)nodeView->criteria;
  for (uintValue5 = uintValue4 >> 2; uintValue5 != 0; uintValue5 = uintValue5 - 1) {
    *ptrVal9 = *ptrVal7;
    ptrVal7 = ptrVal7 + 1;
    ptrVal9 = ptrVal9 + 1;
  }
  for (uintValue4 = uintValue4 & 3; uintValue4 != 0; uintValue4 = uintValue4 - 1) {
    *(char *)ptrVal9 = (char)*ptrVal7;
    ptrVal7 = (int32_t *)((int32_t)ptrVal7 + 1);
    ptrVal9 = (int32_t *)((int32_t)ptrVal9 + 1);
  }
  ptrVal7 = (int32_t *)nodeView->position;
  for (node = 6; node != 0; node = node + -1) {
    *ptrVal7 = *position;
    position = position + 1;
    ptrVal7 = ptrVal7 + 1;
  }
  nodeView->graph = group;
  node = Script_EvalExpr((const char *)(uintptr_t)(nodeView->criteria));
  nodeView->expression = node;
  nodeView->material = material;
  ptrVal7 = (int32_t *)nodeView->field13c;
  for (node = 0x40; node != 0; node = node + -1) {
    *ptrVal7 = 0;
    ptrVal7 = ptrVal7 + 1;
  }
  if ((CodePointer *)(uintptr_t)(int64_t)((&globalData_00a96ae0)[(uint32_t)g_graph_node_add_event * 0x180 + (uint32_t)graphView->taskType]) !=
      (CodePointer *)0x0) {
    (*(CodePointer *)(uintptr_t)(int64_t)((&globalData_00a96ae0)[(uint32_t)g_graph_node_add_event * 0x180 + (uint32_t)graphView->taskType]))
              (group,ptrVal6);
  }
  graphView->nodeCount = graphView->nodeCount + 1;
  return ptrVal6;
}
