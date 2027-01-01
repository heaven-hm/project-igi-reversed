/*
 * Project I.G.I. (2000) - decompiled function 004FEB80
 *
 * Name      : TagItem_Shutdown
 * Module    : tagitem
 * Signature : void TagItem_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "tagitem.h"

void TagItem_Shutdown(void)
{
  rt_native_method_enter(0x004FEB80u, "TagItem_Shutdown", 0u);

  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_tag_item_string256_params)))));
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_tag_item_string16_params)))));
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_tag_item_real32_params)))));
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_tag_item_int32_params)))));
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_tag_item_params)))));
  TaskType_Free(g_tag_item_type);
  TaskType_Free(_globalData_00a7a4f6);
  TaskType_Free(g_tag_item_real32_type);
  TaskType_Free(g_tag_item_string16_type);
  TaskType_Free(g_tag_item_string256_type);
  TaskEvent_Free(g_tag_item_event);
  return;

}
