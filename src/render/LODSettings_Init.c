/*
 * Project I.G.I. (2000) - decompiled function 004ED6B0
 *
 * Name      : LODSettings_Init
 * Module    : render
 * Signature : void LODSettings_Init(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"

void LODSettings_Init(void)
{
  uint32_t rootType;
  uint16_t extraOutVar;
  uint16_t extraOutVar00;
  uint16_t extraOutVar01;
  uint16_t extraOutVar02;
  uint16_t extraOutVar03;
  uint16_t extraOutVar04;
  uint16_t extraOutVar05;
  uint8_t localVar_84 [32];
  uint8_t localVar_64 [4];
  uint8_t localVar_60 [4];
  uint8_t localVar_5c [4];
  uint8_t localVar_58 [4];
  uint8_t localVar_54 [4];
  uint8_t localVar_50 [4];
  uint8_t localVar_4c [4];
  uint8_t localVar_48 [4];
  uint8_t localVar_44 [32];
  uint8_t localVar_24 [16];
  uint8_t localVar_14 [4];
  uint8_t localVar_10 [4];
  uint8_t localVar_c [4];
  uint8_t localVar_8 [4];
  uint8_t localVar_4 [4];

  _globalData_00a5efa8 = 0;
  _globalData_00a5efac = 0x447a0000;
  _globalData_00a5efc0 = 0;
  _globalData_00a5efc4 = 0x44bb8000;
  _globalData_00a5efb8 = 0;
  _globalData_00a5efbc = 0x461c4000;
  _globalData_00a5efb0 = 0;
  _globalData_00a5efb4 = 0x3f800000;
  rootType = Task_GetRootType(0,0);
  g_lod_settings_type = TaskType_New(string_LODSettings_0054dc14,0x40,rootType);
  rootType = Task_GetRootType(0,0);
  g_model_lod_settings_type = TaskType_New(string_ModelLODSettings_0054dc00,0x44,rootType);
  rootType = Task_GetRootType(0,0);
  g_model_lod_settings_container_type = TaskType_New(string_ModelLODSettingsContainer_0054dbe4,0x20,rootType);
  TaskType_SetHandler(g_lod_settings_type,0,LODSettings_Create);
  rootType = Param_GetChangedEvent(LODSettings_Changed);
  TaskType_SetHandler(((uint32_t)(((uint64_t)(extraOutVar00) << 16) | ((uint64_t)(g_lod_settings_type) & 0xFFFFULL))),rootType);
  rootType = Param_GetTableEvent(LODSettings_GetParams);
  TaskType_SetHandler(((uint32_t)(((uint64_t)(extraOutVar03) << 16) | ((uint64_t)(g_lod_settings_type) & 0xFFFFULL))),rootType);
  TaskType_SetHandler(((uint32_t)(((uint64_t)(extraOutVar) << 16) | ((uint64_t)(g_model_lod_settings_type) & 0xFFFFULL))),0,ModelLODSettings_Create);
  TaskType_SetHandler2(((uint32_t)(((uint64_t)(extraOutVar01) << 16) | ((uint64_t)(g_model_lod_settings_type) & 0xFFFFULL))),2,ModelLODSettings_Delete);
  rootType = Param_GetChangedEvent(ModelLODSettings_Changed);
  TaskType_SetHandler(((uint32_t)(((uint64_t)(extraOutVar04) << 16) | ((uint64_t)(g_model_lod_settings_type) & 0xFFFFULL))),rootType);
  rootType = Param_GetTableEvent(ModelLODSettings_GetParams);
  TaskType_SetHandler(g_model_lod_settings_type,rootType);
  TaskType_SetHandler(((uint32_t)(((uint64_t)(extraOutVar02) << 16) | ((uint64_t)(g_model_lod_settings_container_type) & 0xFFFFULL))),0,ModelLODSettingsContainer_Create);
  TaskType_SetHandler2(((uint32_t)(((uint64_t)(extraOutVar05) << 16) | ((uint64_t)(g_model_lod_settings_container_type) & 0xFFFFULL))),3,ModelLODSettingsContainer_PreDelete);
  g_lod_settings_params = ParamTable_New((int)(8));
  g_model_lod_settings_params = ParamTable_New((int)(6));
  rootType = Param_Real32(7,&g_lod_detail_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_64,rootType);
  rootType = Param_Real32(7,&g_lod_detail_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_60,rootType);
  rootType = Param_Real32(7,&g_lod_detail_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_5c,rootType);
  rootType = Param_Real32(7,&g_lod_cull_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_58,rootType);
  rootType = Param_Real32(7,&g_lod_cull_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_54,rootType);
  rootType = Param_Real32(7,&g_lod_cull_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_50,rootType);
  rootType = Param_Real32(7,&g_lod_blend_range);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_4c,rootType);
  rootType = Param_Real32(7,0);
  ParamTable_Add(g_lod_settings_params,localVar_84,localVar_48,rootType);
  rootType = Param_String16(7,0);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_24,rootType);
  rootType = Param_Real32(7,&g_model_lod_dist_range);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_14,rootType);
  rootType = Param_Real32(7,&g_model_lod_dist_range);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_10,rootType);
  rootType = Param_Real32(7,&g_model_lod_dist_range);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_c,rootType);
  rootType = Param_Real32(7,&g_model_lod_dist_range);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_8,rootType);
  rootType = Param_Real32(7,&g_model_lod_dist_range);
  ParamTable_Add(g_model_lod_settings_params,localVar_44,localVar_4,rootType);
  return;

}
