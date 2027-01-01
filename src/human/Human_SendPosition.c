/*
 * Project I.G.I. (2000) - decompiled function 00463080
 *
 * Name      : Human_SendPosition
 * Module    : human
 * Signature : void Human_SendPosition(Human * human2)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "human.h"
#include "../us_guest_types.h"

extern uint32_t src_guest_stack_alloc(uint32_t size);
extern void src_guest_stack_free(uint32_t size);

void Human_SendPosition(Human * human2)
{
  rt_native_method_enter(0x00463080u, "Human_SendPosition", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human2)));
  // Retail builds a 0x28-byte position message on its stack: human at +0, a copy
  // of the six dwords at human+0x20 at +8, the radius at human+0xa0 at +0x20.
  // It then walks the task list from slot 8 and dispatches each task's type
  // handler through the 0x00A96AE0 table, passing the task and the message.
  uint32_t human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2)))));
  GuestHuman *self = (GuestHuman *)igi_ptr((uintptr_t)human2);
  uint32_t frame = src_guest_stack_alloc(0x28u);
  GuestPositionMessage *message = (GuestPositionMessage *)igi_ptr((uintptr_t)(frame));
  int32_t task_index;
  int32_t task_count;

  message->human = human;
  /* Reversed Mods: teleport.  HumanPlayer_Update calls this native after
   * movement every frame, and the position vector at +0x20 is the one
   * Human_UpdateMove writes.  Moving the local player's position here sends
   * the armed target through the same task-list message as normal movement.
   * The jump/fall state (0x2fc == 0x1c) leaves the target armed until grounded. */
  if (Human_IsPlayer(human2) && self->sm.state != 0x1c) {
    uint64_t teleport_x, teleport_y, teleport_z;
    if (igi_teleport_take_scaled_bits(&teleport_x, &teleport_y, &teleport_z)) {
      self->pos.x = igi_bits_double(teleport_x);
      self->pos.y = igi_bits_double(teleport_y);
      self->pos.z = igi_bits_double(teleport_z);
      igi_note_teleport_scaled_bits(teleport_x, teleport_y, teleport_z);
    }
  }
  for (int element = 0; element != 6; element++) {
    message->position[element] = self->posWords[element];
  }
  message->radius = igi_float_bits(self->radius);
  task_index = 0;
  GuestQTaskList *task_list = (GuestQTaskList *)igi_ptr((uintptr_t)(Game_GetTaskList1()));
  task_count = task_list->count;
  if (0 < task_count) {
    do {
      task_list = (GuestQTaskList *)igi_ptr((uintptr_t)(Game_GetTaskList1()));
      uint32_t task = task_list->items[task_index];
      uint32_t type = ((GuestTask *)igi_ptr((uintptr_t)task))->type;
      uint32_t event = (uint32_t)Game_GetEvent0() & 0xffu;
      GuestCodePointer handler = igi_guest_code_pointer(0x00a96ae0u + (type + event * 0x180u) * 4u);
      uint32_t arguments[2] = { task, frame };
      (void)igi_call_guest(handler, 2u, arguments);
      task_index = task_index + 1;
      task_count = ((GuestQTaskList *)igi_ptr((uintptr_t)(Game_GetTaskList1())))->count;
    } while (task_index < task_count);
  }
  src_guest_stack_free(0x28u);
  return;
}
