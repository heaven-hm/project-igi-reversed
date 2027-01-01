/*
 * Project I.G.I. (2000) - decompiled function 004F4EE0
 *
 * Name      : CutScene_CreateHandler
 * Module    : cutscene
 * Signature : void CutScene_CreateHandler(CutScene * cutScene)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "cutscene.h"

void CutScene_CreateHandler(CutScene * cutScene)
{
  rt_native_method_enter(0x004F4EE0u, "CutScene_CreateHandler", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(cutScene)));
  GuestCutScene *self = (GuestCutScene *)igi_ptr((uintptr_t)cutScene);
  uint32_t uintValue1;

  VarString_Init((VarString *)self->variables[0]);
  VarString_Init((VarString *)self->variables[1]);
  VarString_Init((VarString *)self->variables[2]);
  VarString_Init((VarString *)self->variables[3]);
  VarString_Init((VarString *)self->variables[4]);
  self->coordinate[0] = 0;
  self->coordinate[2] = 0;
  self->coordinate[4] = 0;
  self->coordinate[1] = 0;
  self->coordinate[3] = 0;
  self->coordinate[5] = 0;
  self->axes[0] = 0x3f800000;
  self->axes[1] = 0;
  self->axes[2] = 0;
  self->axes[3] = 0;
  self->axes[4] = 0x3f800000;
  self->axes[5] = 0;
  self->axes[6] = 0;
  self->axes[7] = 0;
  self->axes[8] = 0x3f800000;
  self->axes[9] = 0;
  self->field62 = 0;
  uintValue1 = g_cut_scene_camera;
  self->field70 = 0x3f800000;
  self->field6c = 0x3f800000;
  self->field258 = uintValue1;
  self->show = 1;
  self->field26d = 0;
  self->skip = 0;
  self->field64 = 0;
  self->field68 = 0;
  self->defaultDuration = 0.0f;
  self->currentKeyIndex = 0xffffffff;
  self->field25c = 0;
  self->field264 = 0;
  self->field260 = 0;
  self->field268 = 0;
  self->lastFrame = -1;
  return;

}
