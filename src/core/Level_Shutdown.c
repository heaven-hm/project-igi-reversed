/*
 * Project I.G.I. (2000) - decompiled function 004F0A60
 *
 * Name      : Level_Shutdown
 * Module    : core
 * Signature : void Level_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 0.833, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"

void Level_Shutdown(void)
{
  uint32_t * uintPtr1;
  uint32_t * uintPtr2;
  uint16_t extraOutVar;
  uint16_t extraOutVar00;
  uint16_t extraOutVar01;
  uint16_t extraOutVar02;
  uint16_t extraOutVar03;
  int32_t * ptrVal3;
  uint32_t * uintPtr4;

  uintPtr4 = &g_task_notes;
  do {
    uintPtr1 = (uint32_t *)*uintPtr4;
    for (uintPtr2 = *(uint32_t **)*uintPtr4; uintPtr2 != (uint32_t *)0x0;
        uintPtr2 = (uint32_t *)*uintPtr2) {
      TaskNote_Free((TaskNote *)(uintptr_t)(uintPtr1));
      uintPtr1 = uintPtr2;
    }
    uintPtr4 = uintPtr4 + 3;
  } while ((int32_t)uintPtr4 < 0xa7186c);
  ParamType_Free((int)(g_param_drop_down_combo));
  ParamType_Free((int)(g_param_script_file));
  ParamType_Free((int)(g_param_push_button));
  ParamType_Free((int)(g_param_object_pos));
  ParamType_Free((int)(g_param_angle));
  ParamType_Free((int)(g_param_degrees));
  ParamType_Free((int)(g_param_rgb));
  ParamType_Free((int)(g_param_pitch_graph));
  ParamType_Free((int)(g_param_bitfield));
  ParamType_Free((int)(g_param_graph_envelope));
  ParamType_Free((int)(g_param_graph));
  ParamType_Free((int)(g_param_quat32));
  ParamType_Free((int)(g_param_real64));
  ParamType_Free((int)(g_param_real64x3));
  ParamType_Free((int)(g_param_real32));
  ParamType_Free((int)(g_param_real32x3));
  ParamType_Free((int)(g_param_real32x9));
  ParamType_Free((int)(g_param_int32));
  ParamType_Free((int)(g_param_int16));
  ParamType_Free((int)(g_param_var_string));
  ParamType_Free((int)(g_param_string16));
  ParamType_Free((int)(g_param_string32));
  ParamType_Free((int)(g_param_string256));
  ParamType_Free((int)(g_param_level_expression));
  ParamType_Free((int)(g_param_q_task_note));
  ParamType_Free((int)(g_param_bool8));
  TaskEvent_Free(g_level_debug_info_event);
  TaskEvent_Free(g_level_name_event);
  TaskEvent_Free2(globalData_0054dda8);
  TaskEvent_Free2(g_level_deactivate_event);
  TaskEvent_Free2(g_level_unused_new_task_event);
  g_level_debug_info_event = 0xff;
  g_level_name_event = 0xff;
  globalData_0054dda8 = 0xff;
  g_level_deactivate_event = 0xff;
  g_level_unused_new_task_event = 0xff;
  TaskType_Free((uint16_t)(((uint32_t)(((uint64_t)(extraOutVar00) << 16) | ((uint64_t)(g_static_type) & 0xFFFFULL)))));
  TaskType_Free((uint16_t)(((uint32_t)(((uint64_t)(extraOutVar02) << 16) | ((uint64_t)(g_dynamic_type) & 0xFFFFULL)))));
  TaskType_Free((uint16_t)(((uint32_t)(((uint64_t)(extraOutVar) << 16) | ((uint64_t)(g_idle_type) & 0xFFFFULL)))));
  TaskType_Free((uint16_t)(((uint32_t)(((uint64_t)(extraOutVar01) << 16) | ((uint64_t)(g_camera_base_type) & 0xFFFFULL)))));
  TaskType_Free((uint16_t)(((uint32_t)(((uint64_t)(extraOutVar03) << 16) | ((uint64_t)(g_level_type) & 0xFFFFULL)))));
  ptrVal3 = &globalData_00a71890;
  do {
    if (*ptrVal3 != 0) {
      TaskRef_Remove((Task **)(uintptr_t)(*ptrVal3));
      *ptrVal3 = 0;
    }
    ptrVal3 = ptrVal3 + 1;
  } while ((int32_t)ptrVal3 < 0xa75890);
  return;

}
