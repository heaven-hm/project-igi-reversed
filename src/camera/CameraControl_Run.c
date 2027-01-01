/*
 * Project I.G.I. (2000) - decompiled function 004E7C90
 *
 * Name      : CameraControl_Run
 * Module    : camera
 * Signature : void CameraControl_Run(CameraControl * cameraControl)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "camera.h"

void CameraControl_Run(CameraControl * cameraControl)
{
  /* Reversed Mods sandbox: the camera module runs only while its ini switch is on. */
  if (!igi_sandbox_module(IGI_SANDBOX_MODULE_CAMERA))
    return;
  int32_t callConv = (int32_t)igi_guest_addr((const void *)(cameraControl));
  GuestCameraControl *self = (GuestCameraControl *)(uintptr_t)callConv;
  int32_t * ptrVal1;
  uint32_t uintValue2;
  uint32_t * uintPtr3;

  _globalData_00a5ebdc = callConv;
  uintPtr3 = (uint32_t *)(uintptr_t)self->task.head;
  if ((*uintPtr3 != 0) && (uintPtr3 != (uint32_t *)0x0)) {
    do {
      ptrVal1 = (int32_t *)*uintPtr3;
      if (ptrVal1 == (int32_t *)0x0) {
        uintValue2 = 0;
      }
      else {
        uintValue2 = -(uint32_t)(*ptrVal1 != 0) & (uint32_t)ptrVal1;
      }
      (&globalData_00afa6e0)[g_task_stack_top] = uintValue2;
      g_task_stack_top = g_task_stack_top + 1;
      if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr3[7] * 4) != (CodePointer *)0x0) {
        (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr3[7] * 4))(uintPtr3);
      }
      uintPtr3 = *(uint32_t **)(&globalData_00afa6dc + g_task_stack_top * 4);
      g_task_stack_top = g_task_stack_top + -1;
    } while (uintPtr3 != (uint32_t *)0x0);
  }
  _globalData_00a5ebdc = 0;
  if (self->microphone != 0) {
    SoundSysMicrophone_Set
              ((SoundSysMicrophone *)(uintptr_t)(self->microphone), (float *)(uintptr_t)(self->camera), (double *)(uintptr_t)(self->camera + 0x28));
  }
  return;

}
