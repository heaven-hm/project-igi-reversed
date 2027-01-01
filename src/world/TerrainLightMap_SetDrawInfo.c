/*
 * Project I.G.I. (2000) - decompiled function 004F8EF0
 *
 * Name      : TerrainLightMap_SetDrawInfo
 * Module    : world
 * Signature : void TerrainLightMap_SetDrawInfo(TerrainLightMap * terrainLightMap)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "world.h"
#include "../us_guest_types.h"

void TerrainLightMap_SetDrawInfo(TerrainLightMap * terrainLightMap)
{
  rt_native_method_enter(0x004F8EF0u, "TerrainLightMap_SetDrawInfo", 1u, (uint64_t)(uint32_t)igi_guest_addr((const void *)(terrainLightMap)));
  GuestTerrainLightMap *self = (GuestTerrainLightMap *)igi_ptr((uintptr_t)terrainLightMap);
  int32_t entryOffset = self->slot * 0x30;
  GuestLightmapDrawInfo *info = (GuestLightmapDrawInfo *)igi_ptr(US_LIGHTMAP_DRAW_INFO_BASE + entryOffset);
  uint32_t shifted;

  info->texture = self->texture;
  info->scale = 1.0f;
  int32_t shift = 0x17 - self->shift;
  info->shift = shift;
  shifted = 1u << (shift & 0x1f);
  info->scale = 1.0f / (float)(int32_t)shifted * info->scale;
  info->texelScale = 256.0f / (float)self->size * 0.5f;
  double originX = self->originX - (double)(int32_t)(0x40000000 >> ((uint8_t)self->shift & 0x1f));
  double originY = self->originY - (double)(int32_t)(0x40000000 >> ((uint8_t)self->shift & 0x1f));
  memcpy(info->originWords, &originX, sizeof originX);
  memcpy(info->originWords + 2, &originY, sizeof originY);
  return;

}
