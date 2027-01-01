/*
 * Project I.G.I. (2000) - decompiled function 0043DF20
 *
 * Name      : Elevator_Activate
 * Module    : world
 * Signature : void Elevator_Activate(Elevator * elevator)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void Elevator_Activate(Elevator * elevator)
{
  int32_t entry = (int32_t)igi_guest_addr((const void *)(elevator));
  GuestElevator *self = (GuestElevator *)igi_ptr((uintptr_t)(elevator));
  int32_t intValue2;
  uint8_t stackBytes_c0 [64];
  uint8_t stackBytes_80 [128];

  if (self->registered == '\0') {
    self->registered = 1;
    Task_GetName((char *)(uintptr_t)(stackBytes_c0), (Task *)(uintptr_t)(entry));
    Game_DataSymbolLoad(stackBytes_80,string_s_vFloor_0053c460,stackBytes_c0);
    Script_RegisterReal((const char *)(uintptr_t)(stackBytes_80), &self->floorPos);
    Game_DataSymbolLoad(stackBytes_80,string_s_vLastFloor_0053c450,stackBytes_c0);
    Script_RegisterReal((const char *)(uintptr_t)(stackBytes_80), &self->lastFloorPos);
    for (intValue2 = 0; intValue2 < 10; intValue2 = intValue2 + 1) {
      Game_DataSymbolLoad(stackBytes_80,string_s_isWantedFloor_d_0053c43c,stackBytes_c0,intValue2);
      Script_RegisterBool8((const char *)(uintptr_t)(stackBytes_80), (char *)&self->request[intValue2]);
    }
    Game_DataSymbolLoad(stackBytes_80,string_s_nInactive_0053c42c,stackBytes_c0);
    Script_RegisterInt((const char *)(uintptr_t)(stackBytes_80), (int *)&self->restTicks);
    Game_DataSymbolLoad(stackBytes_80,string_s_nWantedFloor_0053c41c,stackBytes_c0);
    Script_RegisterInt((const char *)(uintptr_t)(stackBytes_80), (int *)&self->wanted);
    Game_DataSymbolLoad(stackBytes_80,string_s_isMoving_0053c410,stackBytes_c0);
    Script_RegisterBool8((const char *)(uintptr_t)(stackBytes_80), (char *)&self->isMoving);
    Game_DataSymbolLoad(stackBytes_80,string_s_isStart_0053c404,stackBytes_c0);
    Script_RegisterBool8((const char *)(uintptr_t)(stackBytes_80), (char *)&self->isStarting);
    Game_DataSymbolLoad(stackBytes_80,string_s_isStop_0053c3f8,stackBytes_c0);
    Script_RegisterBool8((const char *)(uintptr_t)(stackBytes_80), (char *)&self->isStopping);
  }
  return;

}
