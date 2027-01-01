/*
 * Project I.G.I. (2000) - decompiled function 004F3E40
 *
 * Name      : AnimTask_Close
 * Module    : anim
 * Signature : void AnimTask_Close(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"

void AnimTask_Close(void)
{
  rt_native_method_enter(0x004F3E40u, "AnimTask_Close", 0u);
  TaskType_Free((uint16_t)(g_anim_task_type));
  g_anim_task_type = 0x181;
  ParamType_Free((int)(g_anim_data_type));
  g_anim_data_type = 0xffffffff;
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_anim_task_params)))));
  TaskEvent_Free(g_vehicle_control_event);
  TaskEvent_Free(g_anim_event_db);
  TaskEvent_Free(g_vehicle_input_info_event);
  TaskEvent_Free(g_vehicle_state_size_event);
  TaskEvent_Free(g_vehicle_save_event);
  TaskEvent_Free(g_vehicle_load_event);
  TaskEvent_Free(g_vehicle_keys_event);
  g_vehicle_control_event = 0xff;
  g_anim_event_db = 0xff;
  g_vehicle_input_info_event = 0xff;
  g_vehicle_state_size_event = 0xff;
  g_vehicle_save_event = 0xff;
  g_vehicle_load_event = 0xff;
  return;

}
