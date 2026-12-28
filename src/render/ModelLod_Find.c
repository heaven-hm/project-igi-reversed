/*
 * Project I.G.I. (2000) - decompiled function 004CEE30
 *
 * Name      : ModelLod_Find
 * Module    : render
 * Signature : ModelLod * ModelLod_Find(const char * text)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "render.h"

ModelLod * ModelLod_Find(const char * text)
{
  rt_native_method_enter(0x004CEE30u, "ModelLod_Find", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(text)));
  const char * search_name = (const char *)igi_ptr((uintptr_t)(text));
  /* Retail keeps the registry cursor in eax: it starts at the registry head (0x00A4EC60)
     and, at the end of each entry pass, eax takes the entry it just scanned (0x004CEE85),
     so every entry reads its own +0x28 chain. */
  uint32_t registry_address = *((uint32_t *)igi_ptr((uintptr_t)(0x00A4EC60u)));
  uint32_t entry_address = *((uint32_t *)igi_ptr((uintptr_t)(registry_address)));
  uint32_t scan_address = registry_address;

  while (entry_address != 0) {
    uint32_t chain_address = *((uint32_t *)igi_ptr((uintptr_t)(scan_address + 0x28)));
    uint32_t next_address = *((uint32_t *)igi_ptr((uintptr_t)(chain_address)));
    uint32_t node_address = chain_address;
    while (next_address != 0) {
      uint32_t node_name_address = *((uint32_t *)igi_ptr((uintptr_t)(node_address + 8)));
      const char * node_name = (const char *)igi_ptr((uintptr_t)(node_name_address));
      const char * probe = search_name;
      const char * candidate = node_name;
      while (*probe == *candidate && *probe != '\0') {
        probe = probe + 1;
        candidate = candidate + 1;
      }
      if (*probe == *candidate) {
        return (ModelLod *)igi_ptr((uintptr_t)(node_address));
      }
      node_address = next_address;
      next_address = *((uint32_t *)igi_ptr((uintptr_t)(node_address)));
    }
    scan_address = entry_address;
    entry_address = *((uint32_t *)igi_ptr((uintptr_t)(entry_address)));
  }
  return (ModelLod *)0;
}
