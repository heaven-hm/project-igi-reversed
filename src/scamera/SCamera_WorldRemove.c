/*
 * Project I.G.I. (2000) - decompiled function 00443450
 *
 * Name      : SCamera_WorldRemove
 * Module    : scamera
 * Signature : void SCamera_WorldRemove(RigidDynCubeObj * rigidDynCubeObj, void ** dataPtr)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "scamera.h"
#include "../us_guest_types.h"

void SCamera_WorldRemove(RigidDynCubeObj * rigidDynCubeObj, void ** dataPtr)
{
  rt_native_method_enter(0x00443450u, "SCamera_WorldRemove", 2u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(rigidDynCubeObj)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(dataPtr)));
  GuestRigidDynCubeObj *self = (GuestRigidDynCubeObj *)igi_ptr((uintptr_t)(rigidDynCubeObj));
  uint32_t arg = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((dataPtr)))));
  uint32_t node = self->task.head;
  if (node != 0u && ((GuestTask *)igi_ptr((uintptr_t)node))->next != 0u) {
    do {
      GuestTask *node_task = (GuestTask *)igi_ptr((uintptr_t)node);
      uint32_t first = node_task->next;
      uint32_t value = 0u;
      if (first != 0u && ((GuestTask *)igi_ptr((uintptr_t)first))->next != 0u)
        value = first;
      *(uint32_t *)igi_ptr((uintptr_t)(0x00AFA6E0u + g_task_stack_top * 4u)) = value;
      g_task_stack_top = g_task_stack_top + 1u;
      uint32_t event_id = World_GetEvent1() & 0xffu;
      uint32_t event_slot = event_id * 0x180u + (uint32_t)node_task->type;
      GuestCodePointer handler = igi_guest_code_pointer(0x00A96AE0u + event_slot * 4u);
      if (handler != 0u) {
        uint32_t arguments[2] = { node, arg };
        (void)igi_call_guest(handler, 2u, arguments);
      }
      g_task_stack_top = g_task_stack_top - 1u;
      node = *(uint32_t *)igi_ptr((uintptr_t)(0x00AFA6E0u + g_task_stack_top * 4u));
    } while (node != 0u);
  }
  Sector_RemoveObject((uintptr_t)(((RigidDynCubeObj *)igi_ptr((uintptr_t)(self)))));
  DynCube_Remove((int32_t)*(uint32_t *)igi_ptr((uintptr_t)arg), (int32_t)(int32_t)igi_guest_addr(self));
  return;
}
