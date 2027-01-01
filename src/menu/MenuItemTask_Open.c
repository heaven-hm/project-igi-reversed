/*
 * Project I.G.I. (2000) - decompiled function 00504E10
 *
 * Name      : MenuItemTask_Open
 * Module    : menu
 * Signature : void MenuItemTask_Open(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "menu.h"

void MenuItemTask_Open(void)
{
  rt_native_method_enter(0x00504E10u, "MenuItemTask_Open", 0u);
  uint32_t rootType;

  /* Retail builds the task type from Task_GetRootType() with pool_count 0 and stores it at
     0x54E708, allocates two task events through TaskEvent_Alloc(0) at 0x54E70B and
     0x54E70A, registers slot 1 with MenuItemTask_Run, the draw event through
     Screen_GetDrawEvent with MenuWindow_Draw, the sync events through Sync_GetEvent1 and
     Sync_GetEvent0 with MenuItemTask_ForwardSyncEvent1 / ForwardSyncEvent0, the list event
     through MenuItemTask_GetListEvent with MenuItemTask_ForwardList and the pointer event
     through MenuItemTask_GetPointerEvent with MenuItemTask_SetPointer. The decompiled body
     built the slot types from uninitialised host locals and passed bare callbacks; the
     body now passes the 16-bit type global and igi_guest_function callbacks. */
  rootType = Task_GetRootType();
  g_menu_item_task_type = (uint16_t)TaskType_New(string_MenuItemTask_0054e70c,0x44,rootType,0,0);
  g_menu_item_task_list_event = (uint8_t)TaskEvent_Alloc(0);
  g_menu_item_task_pointer_event = (uint8_t)TaskEvent_Alloc(0);
  TaskType_SetHandler2(g_menu_item_task_type,1,(uint32_t)igi_guest_function("MenuItemTask_Run"));
  TaskType_SetHandler2(g_menu_item_task_type,Screen_GetDrawEvent(),(uint32_t)igi_guest_function("MenuWindow_Draw"));
  TaskType_SetHandler(g_menu_item_task_type,Sync_GetEvent1(),(uint32_t)igi_guest_function("MenuItemTask_ForwardSyncEvent1"));
  TaskType_SetHandler(g_menu_item_task_type,Sync_GetEvent0(),(uint32_t)igi_guest_function("MenuItemTask_ForwardSyncEvent0"));
  TaskType_SetHandler(g_menu_item_task_type,MenuItemTask_GetListEvent(),(uint32_t)igi_guest_function("MenuItemTask_ForwardList"));
  TaskType_SetHandler(g_menu_item_task_type,MenuItemTask_GetPointerEvent(),(uint32_t)igi_guest_function("MenuItemTask_SetPointer"));
  return;
}
