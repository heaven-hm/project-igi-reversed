/*
 * Project I.G.I. (2000) - decompiled function 00443840
 *
 * Name      : Terminal_Create
 * Module    : terminal
 * Signature : void Terminal_Create(Terminal * terminal, void * dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : catalog (name-agrees)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "terminal.h"

void Terminal_Create(Terminal * terminal, void * dataPtr)
{
  int32_t task = (int32_t)igi_guest_addr((const void *)(terminal));
  GuestTerminal * self = (GuestTerminal *)(uintptr_t)task;
  uint32_t arg = (uint32_t)igi_guest_addr((const void *)(dataPtr));
  uint32_t taskList0;
  uint32_t type;

  taskList0 = Game_GetTaskList0();
  QTaskList_Add((QTaskList *)(uintptr_t)((QTaskList *)(taskList0)), (void *)(uintptr_t)(terminal));
  type = ExplodeObject_GetType();
  (*(CodePointer *)(&globalData_00a96ae0)[type & 0xffff])(task,arg);
  ExplodeObject_Setup(task,0x3f800000,0x3f000000,0x3f000000,0x3f800000,0,5,4,
                      string_explo_02_m_0053c690);
  self->field24c = 0x40800000;
  self->in_use = 0;
  self->last_in_use = 0;
  self->use_tick = 0;
  self->on = 1;
  self->hacked = 0;
  self->hacked_tick = 0;
  self->hack_tick = 0;
  self->field248 = 0;
  VarString_Init((VarString *)(uintptr_t)(task + 0x250));
  return;

}
