/*
 * Project I.G.I. (2000) - decompiled function 00402260
 *
 * Name      : Flow_RunHandler
 * Module    : core
 * Signature : void Flow_RunHandler(Flow * flow2)
 * Evidence  : CFG gate PASS, structural score 0.857, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void Flow_RunHandler(Flow * flow2)
{
  GuestFlow *flow = (GuestFlow *)igi_ptr((uintptr_t)(flow2));
  GuestFlow *globalFlow = (GuestFlow *)igi_ptr((uintptr_t)us_guest_read_u32_global(US_FLOW_PTR_ADDR));
  int32_t frameCount;
  int32_t * ptrVal2;
  char playing;
  int32_t drawEvent;
  uint32_t uintValue5;
  uint32_t * uintPtr6;
  uint32_t get;
  uint32_t uintValue8;
  int32_t stackInt_8;

  drawEvent = Timer_GetMs();
  if (((globalData_005c8e00 == '\0') && (playing = ScreenGrab_IsActive(), playing == '\0')) &&
     (playing = Movie_IsPlaying(), playing == '\0')) {
    frameCount = globalFlow->frames;
    stackInt_8 = (int32_t)(int64_t)
                    ROUND((double)(globalFlow->pauseAccum + globalFlow->startTime) +
                          (1000.0 / (double)globalFlow->fps) * (double)frameCount);
    if (((stackInt_8 < drawEvent) && (globalFlow->ticksSinceRender < 0xb)) &&
       ((globalFlow->needRender != '\0' || (2 < frameCount)))) {
      globalData_00a4438c = 0;
      globalData_00a44390 = 0;
      globalData_00a44394 = 0;
      DebugText_Clear();
      DebugText_SetCursor((int)(0), (int)(0));
      if (frameCount < 2) {
        Flow_PauseBegin();
      }
      Sound_SetSilent(frameCount < 2);
      uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)flow->task.head);
      if ((*uintPtr6 != 0) && (uintPtr6 != (uint32_t *)0x0)) {
        do {
          ptrVal2 = (int32_t *)*uintPtr6;
          if (ptrVal2 == (int32_t *)0x0) {
            uintValue5 = 0;
          }
          else {
            uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
          }
          (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
          globalData_00afa7e0 = globalData_00afa7e0 + 1;
          if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4) != (CodePointer *)0x0) {
            (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4))(uintPtr6);
          }
          uintPtr6 = *(uint32_t **)(&globalData_00afa6dc + globalData_00afa7e0 * 4);
          globalData_00afa7e0 = globalData_00afa7e0 + -1;
        } while (uintPtr6 != (uint32_t *)0x0);
      }
      uintPtr6 = (uint32_t *)igi_ptr(((GuestTask *)igi_ptr((uintptr_t)globalFlow->root))->head);
      if (*uintPtr6 != 0) {
        while (uintPtr6 != (uint32_t *)0x0) {
          ptrVal2 = (int32_t *)*uintPtr6;
          if (ptrVal2 == (int32_t *)0x0) {
            uintValue5 = 0;
          }
          else {
            uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
          }
          (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
          globalData_00afa7e0 = globalData_00afa7e0 + 1;
          if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4) != (CodePointer *)0x0) {
            (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4))(uintPtr6);
          }
          drawEvent = globalData_00afa7e0 * 4;
          globalData_00afa7e0 = globalData_00afa7e0 + -1;
          uintPtr6 = *(uint32_t **)(&globalData_00afa6dc + drawEvent);
        }
      }
      if (frameCount < 2) {
        Flow_PauseEnd();
      }
      globalFlow->frames = globalFlow->frames + 1;
      globalFlow->needRender = 0;
      globalFlow->ticksSinceRender = globalFlow->ticksSinceRender + 1;
    }
    else if (globalFlow->needRender == '\0') {
      if (globalFlow->renders < 2) {
        Flow_PauseBegin();
      }
      uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)flow->task.head);
      if ((*uintPtr6 != 0) && (uintPtr6 != (uint32_t *)0x0)) {
        do {
          ptrVal2 = (int32_t *)*uintPtr6;
          if (ptrVal2 == (int32_t *)0x0) {
            uintValue5 = 0;
          }
          else {
            uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
          }
          (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
          globalData_00afa7e0 = globalData_00afa7e0 + 1;
          drawEvent = Screen_GetDrawEvent();
          if ((CodePointer *)(&globalData_00a96ae0)[drawEvent * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]] != (CodePointer *)0x0) {
            (*(CodePointer *)(&globalData_00a96ae0)[drawEvent * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]])(uintPtr6);
          }
          globalData_00afa7e0 = globalData_00afa7e0 + -1;
          uintPtr6 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[globalData_00afa7e0]);
        } while (uintPtr6 != (uint32_t *)0x0);
      }
      if (globalFlow->renders < 2) {
        Flow_PauseEnd();
      }
      globalFlow->renders = globalFlow->renders + 1;
      globalFlow->needRender = 1;
      globalFlow->ticksSinceRender = 0;
    }
  }
  else {
    uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)flow->task.head);
    if ((*uintPtr6 != 0) && (uintPtr6 != (uint32_t *)0x0)) {
      do {
        ptrVal2 = (int32_t *)*uintPtr6;
        if (ptrVal2 == (int32_t *)0x0) {
          uintValue5 = 0;
        }
        else {
          uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
        }
        (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
        globalData_00afa7e0 = globalData_00afa7e0 + 1;
        if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4) != (CodePointer *)0x0) {
          (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4))(uintPtr6);
        }
        uintPtr6 = *(uint32_t **)(&globalData_00afa6dc + globalData_00afa7e0 * 4);
        globalData_00afa7e0 = globalData_00afa7e0 + -1;
      } while (uintPtr6 != (uint32_t *)0x0);
    }
    uintPtr6 = (uint32_t *)igi_ptr(((GuestTask *)igi_ptr((uintptr_t)globalFlow->root))->head);
    if (*uintPtr6 != 0) {
      while (uintPtr6 != (uint32_t *)0x0) {
        ptrVal2 = (int32_t *)*uintPtr6;
        if (ptrVal2 == (int32_t *)0x0) {
          uintValue5 = 0;
        }
        else {
          uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
        }
        (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
        globalData_00afa7e0 = globalData_00afa7e0 + 1;
        if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4) != (CodePointer *)0x0) {
          (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr6[7] * 4))(uintPtr6);
        }
        drawEvent = globalData_00afa7e0 * 4;
        globalData_00afa7e0 = globalData_00afa7e0 + -1;
        uintPtr6 = *(uint32_t **)(&globalData_00afa6dc + drawEvent);
      }
    }
    globalFlow->frames = globalFlow->frames + 1;
    playing = Movie_IsPlaying();
    if (((playing == '\0') && (uintPtr6 = (uint32_t *)igi_ptr((uintptr_t)flow->task.head), *uintPtr6 != 0)) &&
       (uintPtr6 != (uint32_t *)0x0)) {
      do {
        ptrVal2 = (int32_t *)*uintPtr6;
        if (ptrVal2 == (int32_t *)0x0) {
          uintValue5 = 0;
        }
        else {
          uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
        }
        (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
        globalData_00afa7e0 = globalData_00afa7e0 + 1;
        drawEvent = Screen_GetDrawEvent();
        if ((CodePointer *)(&globalData_00a96ae0)[drawEvent * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]] != (CodePointer *)0x0) {
          (*(CodePointer *)(&globalData_00a96ae0)[drawEvent * 0x180 + (uint32_t)(uint16_t)uintPtr6[7]])(uintPtr6);
        }
        globalData_00afa7e0 = globalData_00afa7e0 + -1;
        uintPtr6 = (uint32_t *)(uintptr_t)(int64_t)((&globalData_00afa6e0)[globalData_00afa7e0]);
      } while (uintPtr6 != (uint32_t *)0x0);
    }
    globalFlow->renders = globalFlow->renders + 1;
    DebugText_Clear();
    DebugText_SetCursor((int)(0), (int)(0));
  }
  drawEvent = globalFlow->request;
  if (drawEvent == 0) goto switchTable_00402651_default;
  globalFlow->event = drawEvent;
  globalFlow->request = 0;
  switch(drawEvent) {
  case 1:
    Game_Quit();
    return;
  case 2:
    uintValue8 = 0;
    get = 0;
    goto label_004026d6;
  case 4:
    Game_New((uint32_t)igi_guest_addr((const void *)flow2));
    FramesSet((int)(0x1e));
    break;
  case 5:
    LevelRestart();
    FramesSet((int)(0x1e));
    globalFlow->event = 4;
    break;
  case 6:
    get = Game_Get();
    Task_Delete((Task *)(uintptr_t)(get));
    globalFlow->event = 3;
  case 3:
    get = Flow_GetScreen();
    MenuManager_New(get);
    break;
  case 7:
    uintValue8 = 0;
    get = 1;
    goto label_004026d6;
  case 8:
    uintValue8 = 1;
    get = 0;
label_004026d6:
    get = Flow_GetScreen();
    IntroScreen_New(get);
  }
switchTable_00402651_default:
  globalData_00c28c5c = (int32_t)globalFlow->frames;
  globalFlow->startTime = globalFlow->startTime + globalFlow->timeAdjust;
  drawEvent = Game_CheatKeyPressed((int)(0x43));
  if (drawEvent != 0) {
    GuestActiveProfile *profile = (GuestActiveProfile *)igi_ptr((uintptr_t)(uint32_t)drawEvent);
    profile->activeMission = 0xe;
  }
  return;

}
