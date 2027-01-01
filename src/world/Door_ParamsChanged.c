/*
 * Project I.G.I. (2000) - decompiled function 00447830
 *
 * Name      : Door_ParamsChanged
 * Module    : world
 * Signature : void Door_ParamsChanged(Door * door, char * text)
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

void Door_ParamsChanged(Door * door, char * text)
{
  int32_t data = (int32_t)igi_guest_addr((const void *)(door));
  GuestDoor *self = (GuestDoor *)igi_ptr((uintptr_t)(door));
  char * arg = (char *)igi_ptr((uintptr_t)(text));
  char charValue1;
  int32_t * ptrVal2;
  float floatValue3;
  int32_t find;
  uint32_t uintValue5;
  uint32_t changedEvent;
  uint32_t uintValue7;
  char * charPtr8;
  uint32_t * uintPtr9;
  uint32_t * uintPtr10;
  char * charPtr11;
  uint32_t * uintPtr12;
  char acStack_100 [128];
  uint8_t stackBytes_80 [128];

  charPtr8 = (char *)self->model;
  find = VirModel_Find((const char *)(uintptr_t)(charPtr8));
  if (((find == 0) && (charPtr8 != (char *)0x0)) && (self->model[1] != '*')) {
    Game_DataSymbolLoad(stackBytes_80,string_Model_s_not_available_0053bcac,charPtr8);
    changedEvent = 0xffffffff;
    do {
      charPtr11 = charPtr8;
      if (changedEvent == 0) break;
      changedEvent = changedEvent - 1;
      charPtr11 = charPtr8 + 1;
      charValue1 = *charPtr8;
      charPtr8 = charPtr11;
    } while (charValue1 != '\0');
    changedEvent = ~changedEvent;
    charPtr8 = charPtr11 - changedEvent;
    charPtr11 = acStack_100;
    for (uintValue7 = changedEvent >> 2; uintValue7 != 0; uintValue7 = uintValue7 - 1) {
      *(uint32_t *)charPtr11 = *(uint32_t *)charPtr8;
      charPtr8 = charPtr8 + 4;
      charPtr11 = charPtr11 + 4;
    }
    for (changedEvent = changedEvent & 3; changedEvent != 0; changedEvent = changedEvent - 1) {
      *charPtr11 = *charPtr8;
      charPtr8 = charPtr8 + 1;
      charPtr11 = charPtr11 + 1;
    }
    Game_DataSymbolLoad((char *)self->model,string_s_0053bca0,acStack_100);
  }
  RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(data), (void **)(uintptr_t)(find));
  Door_Place((Door *)(uintptr_t)(data));
  memcpy(&self->obj.matrix, &self->base, sizeof(Matrix));
  if ((arg != (char *)0x0) && (*arg != '\0')) {
    memcpy(&self->lastPos, &self->obj.pos, sizeof(GuestVec3d));
    memcpy(&self->lastMatrix, &self->base, sizeof(Matrix));
  }
  VarString_Bind((VarString *)&self->openExpr, (Task *)(uintptr_t)(data));
  VarString_Bind((VarString *)&self->closeExpr, (Task *)(uintptr_t)(data));
  VarString_Bind((VarString *)&self->lockExpr, (Task *)(uintptr_t)(data));
  self->isClosed = 1;
  self->isLastClosed = 1;
  self->isOpen = 0;
  self->opening = 0;
  self->isLastOpen = 0;
  floatValue3 = SQRT(self->slide[1] * self->slide[1] +
               self->slide[0] * self->slide[0]);
  if (floatValue3 < 0.0) {
    floatValue3 = -floatValue3;
  }
  self->slideLen = floatValue3;
  Door_UpdateLocal((Door *)(uintptr_t)(data));
  if (self->moveSound != 0) {
    Sound_Stop(self->moveSound);
    self->moveSound = 0;
  }
  if (self->obj.attached != 0) {
    Task_Delete((Task *)(uintptr_t)(self->obj.attached));
  }
  uintValue5 = MagicObjContainer_New((Task *)(uintptr_t)(0), (void *)(uintptr_t)(data));
  self->obj.attached = uintValue5;
  RigidDynCubeObj_CreateMagicObjs(uintValue5,data,data);
  uintPtr9 = *(uint32_t **)(data + 8);
  if ((*uintPtr9 != 0) && (uintPtr9 != (uint32_t *)0x0)) {
    do {
      ptrVal2 = (int32_t *)*uintPtr9;
      if (ptrVal2 == (int32_t *)0x0) {
        changedEvent = 0;
      }
      else {
        changedEvent = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[globalData_00afa7e0] = changedEvent;
      globalData_00afa7e0 = globalData_00afa7e0 + 1;
      changedEvent = Param_GetChangedEvent();
      if ((CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr9[7]] != (CodePointer *)0x0)
      {
        (*(CodePointer *)(&globalData_00a96ae0)[(changedEvent & 0xff) * 0x180 + (uint32_t)(uint16_t)uintPtr9[7]])(uintPtr9,arg)
        ;
      }
      globalData_00afa7e0 = globalData_00afa7e0 + -1;
      uintPtr9 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[globalData_00afa7e0]);
    } while (uintPtr9 != (uint32_t *)0x0);
  }
  memcpy(&self->lastPos, &self->obj.pos, sizeof(GuestVec3d));
  memcpy(&self->lastMatrix, &self->obj.matrix, sizeof(Matrix));
  return;

}
