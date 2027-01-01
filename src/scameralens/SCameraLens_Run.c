/*
 * Project I.G.I. (2000) - decompiled function 00441770
 *
 * Name      : SCameraLens_Run
 * Module    : scameralens
 * Signature : void SCameraLens_Run(SCameraLens * sCameraLens)
 * Evidence  : CFG gate PASS, structural score 0.909, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scameralens.h"
#include "../us_guest_types.h"

void SCameraLens_Run(SCameraLens * sCameraLens)
{
  int32_t length = (int32_t)igi_guest_addr((const void *)(sCameraLens));
  GuestSCameraLens *self = (GuestSCameraLens *)igi_ptr((uintptr_t)(sCameraLens));
  GuestSCamera *camera = (GuestSCamera *)igi_ptr((uintptr_t)self->camera);
  int32_t * ptrVal2;
  float floatValue3;
  uint32_t find;
  uint32_t uintValue5;
  int32_t intValue6;
  int32_t get;
  uint32_t * uintPtr8;
  double * doublePtr9;
  uint32_t * uintPtr10;
  uint32_t * uintPtr11;
  double stackDouble_18;
  double stackDouble_10;
  double stackDouble_8;

  if (self->blinkWait == 0) {
    self->blinkWait = 7;
    self->blink = self->blink ^ 1;
  }
  else {
    self->blinkWait = self->blinkWait - 1;
  }
  if (self->frameWait == 0) {
    GuestComputerRes *computer_res = (GuestComputerRes *)igi_ptr((uintptr_t)ComputerRes_Get());
    intValue6 = self->frame + 1;
    self->frameWait = 7;
    self->frame = intValue6;
    if ((int32_t)(computer_res->frameCount - 1) < intValue6) {
      self->frame = 0;
    }
  }
  else {
    self->frameWait = self->frameWait - 1;
  }
  camera->lastDetect = camera->detect;
  /* Reversed Mods: Camera toggle.  While the security cameras are off the
   * lens takes the inactive path: it parks, stops its beeps and never runs
   * the AIDetector that spots the player. */
  if (igi_scamera_mode() != 0 && camera->on != '\0') {
    if (camera->pitch <= self->pitch) {
      if ((camera->pitch < self->pitch) &&
         (floatValue3 = self->pitch - 0.043633234, self->pitch = floatValue3,
         floatValue3 < camera->pitch)) {
        self->pitch = camera->pitch;
      }
    }
    else {
      floatValue3 = self->pitch + 0.043633234;
      self->pitch = floatValue3;
      if (camera->pitch < floatValue3) {
        self->pitch = camera->pitch;
      }
    }
    Model_GetPoint((int *)(uintptr_t)(&stackDouble_18), (ModelTask *)(uintptr_t)(length), (int)(1));
    stackDouble_18 = stackDouble_18 + self->object.pos.x;
    stackDouble_10 = stackDouble_10 + self->object.pos.y;
    stackDouble_8 = stackDouble_8 + self->object.pos.z;
    doublePtr9 = &stackDouble_18;
    uintPtr10 = self->eye.posWords;
    for (get = 6; get != 0; get = get + -1) {
      *uintPtr10 = *(uint32_t *)doublePtr9;
      doublePtr9 = (double *)(uintptr_t)(int64_t)(((int32_t)doublePtr9 + 4));
      uintPtr10 = uintPtr10 + 1;
    }
    self->eye.matrix = self->object.matrix;
    self->eye.unk180 = 0;
    AIDetector_Update((AIDetector *)&self->detector, (DetectView *)&self->eye, (Task *)igi_ptr((uintptr_t)self->camera), (int)(1));
    SCameraLens_Track((SCameraLens *)(uintptr_t)(length));
    SCameraLens_UpdateSounds((SCameraLens *)(uintptr_t)(length));
    goto label_004419dd;
  }
  if (-1.3089969 <= self->pitch) {
    if ((-1.3089969 < self->pitch) &&
       (floatValue3 = self->pitch - 0.043633234, self->pitch = floatValue3,
       floatValue3 < -1.3089969)) goto label_0044186e;
  }
  else {
    floatValue3 = self->pitch + 0.043633234;
    self->pitch = floatValue3;
    if (-1.3089969 < floatValue3) {
label_0044186e:
      self->pitch = igi_bits_float(0xbfa78d36u);
    }
  }
  camera->detect = 0;
  if (self->moveSound != 0) {
    Sound_Stop((int32_t)self->moveSound);
    self->moveSound = 0;
  }
  if (self->beep != 0) {
    int32_t beep_value = *(int32_t *)igi_ptr((uintptr_t)self->beep);
    if (beep_value != 0) {
      Sound_Stop(beep_value);
    }
    TaskRef_Remove((Task **)igi_ptr((uintptr_t)self->beep));
    self->beep = 0;
  }
  if (self->beepLoop != 0) {
    Sound_Stop((int32_t)self->beepLoop);
    self->beepLoop = 0;
  }
label_004419dd:
  if (self->explode != '\0') {
    self->explode = 0;
    camera->exploded = 1;
    find = (uint32_t)VirModel_Find((const char *)igi_ptr((uintptr_t)igi_guest_addr(camera->brokenModel)));
    RigidDynCubeObj_SetModel((RigidDynCubeObj *)(uintptr_t)(length), (void **)igi_ptr((uintptr_t)(find)));
    self->object.lightmapRefs = 0;
    Explosion_Spawn(length + 0x20,1,0,0x3e800000,0x45000000,0,0,7,3,0,string_1009_01_1_0053bc88,
                 string_explo_camera_0053c5e8,0x15,2,0x47c80000,0);
  }
  Matrix_SetEuler
            ((Matrix *)&self->object.matrix, (float)igi_float_bits(self->pitch), (float)(0), (float)(self->yaw + camera->yaw + camera->yawOffset));
  uintPtr8 = (uint32_t *)igi_ptr((uintptr_t)self->object.task.head);
  if ((*uintPtr8 != 0) && (uintPtr8 != (uint32_t *)0x0)) {
    do {
      ptrVal2 = (int32_t *)*uintPtr8;
      if (ptrVal2 == (int32_t *)0x0) {
        uintValue5 = 0;
      }
      else {
        uintValue5 = -(uint32_t)(*ptrVal2 != 0) & (uint32_t)ptrVal2;
      }
      (&globalData_00afa6e0)[globalData_00afa7e0] = uintValue5;
      globalData_00afa7e0 = globalData_00afa7e0 + 1;
      if (*(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr8[7] * 4) != (CodePointer *)0x0) {
        (**(CodePointer **)(&globalData_00a970e0 + (uint32_t)(uint16_t)uintPtr8[7] * 4))(uintPtr8);
      }
      uintPtr8 = *(uint32_t **)(&globalData_00afa6dc + globalData_00afa7e0 * 4);
      globalData_00afa7e0 = globalData_00afa7e0 + -1;
    } while (uintPtr8 != (uint32_t *)0x0);
  }
  return;

}
