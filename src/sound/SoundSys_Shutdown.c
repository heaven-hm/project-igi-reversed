/*
 * Project I.G.I. (2000) - decompiled function 004E63E0
 *
 * Name      : SoundSys_Shutdown
 * Module    : sound
 * Signature : void SoundSys_Shutdown(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "sound.h"

void SoundSys_Shutdown(void)
{
  rt_native_method_enter(0x004E63E0u, "SoundSys_Shutdown", 0u);

  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_sound_tasks)))));
  QTaskList_Free(((QTaskList *)igi_ptr((uintptr_t)((g_sound_defs)))));
  Mem_Free(((void *)igi_ptr((uintptr_t)((g_sound_insts)))));
  g_sound_insts = 0;
  if (g_sound_list_event != 0xff) {
    TaskEvent_Free(g_sound_list_event);
  }
  if (g_sound_info_event != 0xff) {
    TaskEvent_Free(g_sound_info_event);
  }
  if (g_sound_find_event != 0xff) {
    TaskEvent_Free(g_sound_find_event);
  }
  if (g_sound_name_event != 0xff) {
    TaskEvent_Free(g_sound_name_event);
  }
  if (g_sound_set_pos_event != 0xff) {
    TaskEvent_Free(g_sound_set_pos_event);
  }
  if (g_sound_set_volume_event != 0xff) {
    TaskEvent_Free(g_sound_set_volume_event);
  }
  if (g_sound_set_pitch_event != 0xff) {
    TaskEvent_Free(g_sound_set_pitch_event);
  }
  if (g_sound_set_global_event != 0xff) {
    TaskEvent_Free(g_sound_set_global_event);
  }
  if (g_sound_range_event != 0xff) {
    TaskEvent_Free(g_sound_range_event);
  }
  if (g_sound_duration_event != 0xff) {
    TaskEvent_Free(g_sound_duration_event);
  }
  if (g_sound_stop_event != 0xff) {
    TaskEvent_Free2(g_sound_stop_event);
  }
  TaskType_Free((uint16_t)(g_sound_sys_controller_type));
  TaskType_Free(g_sound_sys_def_parent_type);
  TaskType_Free(g_sound_sys_def_type);
  Script_UnregisterSymbol(((const char *)igi_ptr((uintptr_t)((string_DefineGroup_00548858)))));
  Script_UnregisterSymbol(((const char *)igi_ptr((uintptr_t)((string_DefineSound_0054884c)))));
  Script_UnregisterSymbol(((const char *)igi_ptr((uintptr_t)((string_DefineGraph_00548840)))));
  Script_UnregisterSymbol(((const char *)igi_ptr((uintptr_t)((string_DefineTriggerOnce_0054882c)))));
  return;

}
