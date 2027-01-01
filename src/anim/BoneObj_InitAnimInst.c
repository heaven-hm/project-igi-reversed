/*
 * Project I.G.I. (2000) - decompiled function 004D4F60
 *
 * Name      : BoneObj_InitAnimInst
 * Module    : anim
 * Signature : void BoneObj_InitAnimInst(AnimInst * animInst, AnimDesc * animDesc, unsigned int uintValue, int intValue, int intValue2, int intValue3)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "anim.h"
#include "../us_guest_types.h"

void BoneObj_InitAnimInst(AnimInst * animInst, AnimDesc * animDesc, unsigned int uintValue, int intValue, int intValue2, int intValue3)
{
  rt_native_method_enter(0x004D4F60u, "BoneObj_InitAnimInst", 6u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(animInst)), (uint64_t)(uint32_t)igi_guest_addr((const void *)(animDesc)), (uint64_t)(uint32_t)(uintValue), (uint64_t)(uint32_t)(intValue), (uint64_t)(uint32_t)(intValue2), (uint64_t)(uint32_t)(intValue3));
  uint32_t inst = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((animInst)))));
  uint32_t desc = (uint32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((animDesc)))));
  GuestAnimInst *state = (GuestAnimInst *)igi_ptr((uintptr_t)inst);
  GuestAnimDesc *animDescState = (GuestAnimDesc *)igi_ptr((uintptr_t)desc);
  uint32_t skel = (uint32_t)intValue;
  uint32_t bone = (uint32_t)intValue2;
  uint32_t item = (uint32_t)intValue3;
  int32_t entry_offset = (int32_t)(skel * 0x28u);

  if (*(int32_t *)igi_ptr((uintptr_t)(0x00a53910u + (uint32_t)entry_offset)) == 0) {
    state->cache = 0u;
  } else {
    uint32_t table = *(uint32_t *)igi_ptr((uintptr_t)(0x00a538fcu + (uint32_t)entry_offset));
    uint32_t index = *(uint32_t *)igi_ptr((uintptr_t)(0x00a53900u + (uint32_t)entry_offset));
    int32_t stride = *(int32_t *)igi_ptr((uintptr_t)(0x00a53908u + (uint32_t)entry_offset));
    int32_t base = *(int32_t *)igi_ptr((uintptr_t)(0x00a538f8u + (uint32_t)entry_offset));
    int32_t entry = *(int32_t *)igi_ptr((uintptr_t)(table + index * 4u)) * stride + base;
    uint32_t entry_map = *(uint32_t *)igi_ptr((uintptr_t)(0x00a5390cu + (uint32_t)entry_offset));
    *(uint32_t *)igi_ptr((uintptr_t)(entry_map + (uint32_t)entry)) = index;
    *(uint32_t *)igi_ptr((uintptr_t)(0x00a53900u + (uint32_t)entry_offset)) = index + 1u;
    state->cache = (uint32_t)entry;
    *(uint32_t *)igi_ptr((uintptr_t)((uint32_t)entry + 0xcu)) = (uint32_t)entry + 0x10u;
    *(uint32_t *)igi_ptr((uintptr_t)(uint32_t)entry) = skel;
    *(uint32_t *)igi_ptr((uintptr_t)((uint32_t)entry + 4u)) = 0u;
    *(uint32_t *)igi_ptr((uintptr_t)((uint32_t)entry + 8u)) = 0u;
    entry_offset = *(int32_t *)igi_ptr((uintptr_t)(0x00a542f0u + skel * 0x0cu));
    for (int32_t bone_index = 1; bone_index <= entry_offset; bone_index++) {
      uint32_t node_base = *(uint32_t *)igi_ptr((uintptr_t)((uint32_t)entry + 0xcu));
      *(uint32_t *)igi_ptr((uintptr_t)(node_base + (uint32_t)bone_index * 4u - 4u)) = 0u;
    }
  }
  state->bone = (int32_t)bone;
  state->id = (int32_t)item;
  state->desc = desc;
  state->delta[0] = 0u;
  state->delta[1] = 0u;
  state->delta[2] = 0u;
  state->flags = (uint32_t)uintValue;
  GuestAnimPosTrack *track = (GuestAnimPosTrack *)igi_ptr((uintptr_t)animDescState->pos);
  if ((uintValue & 2u) == 0u) {
    uint32_t source = track->keys;
    for (int word_index = 0; word_index < 3; word_index++) {
      memcpy(&state->pos[word_index], (uint8_t *)igi_ptr((uintptr_t)(source + (uint32_t)word_index * 4u)), sizeof(uint32_t));
    }
    state->time = 0u;
    state->speed = igi_bits_float(g_ticks_per_frame);
  } else {
    uint32_t node_count = track->unk0;
    uint32_t node_base = track->keys;
    uint32_t source = node_base + node_count * 0x28u - 0x28u;
    for (int word_index = 0; word_index < 3; word_index++) {
      memcpy(&state->pos[word_index], (uint8_t *)igi_ptr((uintptr_t)(source + (uint32_t)word_index * 4u)), sizeof(uint32_t));
    }
    state->speed = igi_bits_float(g_ticks_per_frame ^ 0x80000000u);
    memcpy(&state->time, &animDescState->unk0[0], sizeof(uint32_t));
  }
  return;

}
