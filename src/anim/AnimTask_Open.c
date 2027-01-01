/*
 * Project I.G.I. (2000) - decompiled function 004F3440
 *
 * Name      : AnimTask_Open
 * Module    : anim
 * Signature : void AnimTask_Open(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"

void AnimTask_Open(void)
{
  uint32_t type;

  type = EditorRigidObj_GetType(0,0);
  g_anim_task_type = TaskType_New(string_AnimTask_0054e1f4,0x20160,type);
  g_vehicle_control_event = TaskEvent_Alloc(0);
  g_anim_event_db = TaskEvent_Alloc(0);
  g_vehicle_input_info_event = TaskEvent_Alloc(0);
  g_vehicle_state_size_event = TaskEvent_Alloc(0);
  g_vehicle_save_event = TaskEvent_Alloc(0);
  g_vehicle_load_event = TaskEvent_Alloc(0);
  g_vehicle_keys_event = TaskEvent_Alloc(0);
  g_anim_data_type = ParamType_New(string_AnimData_0054e1e8,0xffffffff);
  type = ParamOp_Parse(AnimData_Parse);
  ParamType_SetOp(g_anim_data_type,type);
  type = ParamOp_Format(Task_Nothing);
  ParamType_SetOp(g_anim_data_type,type);
  type = ParamOp_Copy(AnimData_Copy);
  ParamType_SetOp(g_anim_data_type,type);
  type = ParamOp_Paste(AnimData_Paste);
  ParamType_SetOp(g_anim_data_type,type);
  type = ParamOp_Size(AnimData_GetSize);
  ParamType_SetOp(g_anim_data_type,type);
  type = ParamOp_ArgCount(AnimData_ArgCount);
  ParamType_SetOp(g_anim_data_type,type);
  return;

}
