/*
 * Project I.G.I. (2000) - decompiled function 00416550
 *
 * Name      : LevelQuit
 * Module    : core
 * Signature : void LevelQuit(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-verified-callgraph (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void LevelQuit(void)
{
  char mode;
  int32_t deinitMethod;
  GuestGame *game = (GuestGame *)igi_ptr((uintptr_t)g_game);

  mode = Mem_GetMode();
  if (mode == '\0') {
    Mem_SetDefaultMode();
  }
  Sound_StopAll();
  Level_Clear();
  TaskRef_Remove((Task **)(uintptr_t)game->ref54);
  if (game->unk48 != 0) {
    Task_Delete((Task *)(uintptr_t)game->unk48);
  }
  Task_Delete((Task *)(uintptr_t)game->root);
  Game_FreeSprites();
  Resource_Flush((void *)(uintptr_t)game->sprites);
  Game_FreeTextures();
  Resource_Flush((void *)(uintptr_t)game->textures);
  ComputerRes_Free();
  StatusMessages_Free();
  deinitMethod = Model_GetDeinitMethod();
  if ((&globalData_00a94e84)[deinitMethod] != 0) {
    deinitMethod = Model_GetDeinitMethod();
    (*(CodePointer *)(uintptr_t)(int64_t)((&globalData_00a94e84)[deinitMethod]))(0);
  }
  Level_FreeModels();
  SoundFree((const char *)(uintptr_t)(string_MISSION_sounds_00539728));
  SoundFree((const char *)(uintptr_t)(string_LOCAL_common_sounds_00539738));
  BoneObj_FreeAll();
  ModelFile_Free((ModelFile *)(uintptr_t)game->models);
  World_Free((Terrain *)(uintptr_t)game->world);
  Debug_Log(0);
  Alias_Remove((const char *)(uintptr_t)(string_MISSION_00539770));
  g_game = 0;
  return;

}
