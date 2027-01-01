/*
 * Project I.G.I. (2000) - decompiled function 004825C0
 *
 * Name      : HumanCamera_Init
 * Module    : human
 * Signature : uint32_t HumanCamera_Init(void)
 * Evidence  : CFG gate PASS, structural score n/a, confidence 5/6
 * Naming    : catalog (catalog-only)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"

uint32_t HumanCamera_Init(void)
{
  uint32_t rootType;
  uint8_t * uintPtr2;
  uint16_t extraOutVar;
  uint16_t extraOutVar00;

  rootType = Task_GetRootType(0,0);
  g_human_camera_type = TaskType_New(string_HumanCamera_00540994,0x128,rootType);
  g_human_camera_event = TaskEvent_Alloc(0);
  TaskType_SetHandler(g_human_camera_type,0,HumanCamera_Create);
  TaskType_SetHandler2(((uint32_t)(((uint64_t)(extraOutVar) << 16) | ((uint64_t)(g_human_camera_type) & 0xFFFFULL))),1,HumanCamera_RunHandler);
  TaskType_SetHandler2(((uint32_t)(((uint64_t)(extraOutVar00) << 16) | ((uint64_t)(g_human_camera_type) & 0xFFFFULL))),2,HumanCamera_CleanupList);
  uintPtr2 = &globalData_005c118d;
  do {
    *(uint32_t *)(uintPtr2 + -5) = 0;
    *uintPtr2 = 0;
    uintPtr2 = uintPtr2 + 8;
  } while ((int32_t)uintPtr2 < 0x5c158d);
  return 0;
}
