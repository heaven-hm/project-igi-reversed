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

extern uint32_t src_guest_stack_alloc(uint32_t size);
extern void src_guest_stack_free(uint32_t size);

void Human_SendPosition(Human * human2)
{
  rt_native_method_enter(0x00463080u, "Human_SendPosition", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(human2)));
  // Retail builds a 0x28-byte position message on its stack: human at +0, a copy
  // of the six dwords at human+0x20 at +8, the world id from human+0xa0 at +0x20.
  // It then walks the task list from slot 8 and dispatches each task's type
  // handler through the 0x00A96AE0 table, passing the task and the message.
  uint32_t human = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((human2)))));
  uint32_t frame = src_guest_stack_alloc(0x28u);
  uint32_t * message = (uint32_t *)igi_ptr((uintptr_t)(frame));
  int32_t task_index;
  uint32_t offset;
  int32_t task_count;
  int32_t element;

  /* Reversed Mods: teleport.  HumanPlayer_Update is a guest body, so apply
   * the armed target here, in the active body that sends the player's position
   * after movement; the jump/fall state (0x1c) keeps it armed until grounded. */
  if (human != 0 && Game_GetPlayer(0) == human) {
    int32_t player_state = *(int32_t *)igi_ptr((uintptr_t)(human + 0x2fc));
    double teleport_x, teleport_y, teleport_z;
    if (player_state != 0x1c && igi_teleport_take(&teleport_x, &teleport_y, &teleport_z)) {
      *(double *)igi_ptr((uintptr_t)(human + 0x20)) = teleport_x * 4096.0;
      *(double *)igi_ptr((uintptr_t)(human + 0x28)) = teleport_y * 4096.0;
      *(double *)igi_ptr((uintptr_t)(human + 0x30)) = teleport_z * 4096.0;
      igi_note_teleport_applied(teleport_x, teleport_y, teleport_z);
    }
  }
  message[0] = human;
  for (element = 0; element != 6; element = element + 1) {
    message[2 + element] = *(uint32_t *)igi_ptr((uintptr_t)(human + 0x20u + (uint32_t)element * 4u));
  }
  message[8] = *(uint32_t *)igi_ptr((uintptr_t)(human + 0xa0u));
  task_index = 0;
  task_count = *(int32_t *)igi_ptr((uintptr_t)(Game_GetTaskList1()));
  if (0 < task_count) {
    offset = 8;
    do {
      uint32_t task_list = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((Game_GetTaskList1())))));
      uint32_t task = *(uint32_t *)igi_ptr((uintptr_t)(task_list + offset));
      uint32_t type = (uint32_t)*(uint16_t *)igi_ptr((uintptr_t)(task + 0x1cu));
      uint32_t event = (uint32_t)Game_GetEvent0() & 0xffu;
      GuestCodePointer handler = igi_guest_code_pointer(0x00a96ae0u + (type + event * 0x180u) * 4u);
      uint32_t arguments[2] = { task, frame };
      (void)igi_call_guest(handler, 2u, arguments);
      task_index = task_index + 1;
      offset = offset + 4u;
      task_count = *(int32_t *)igi_ptr((uintptr_t)(Game_GetTaskList1()));
    } while (task_index < task_count);
  }
  src_guest_stack_free(0x28u);
  return;
}
