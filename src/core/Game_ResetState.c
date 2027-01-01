/*
 * Project I.G.I. (2000) - decompiled function 00416D90
 *
 * Name      : Game_ResetState
 * Module    : core
 * Signature : void Game_ResetState(void)
 * Evidence  : CFG gate PASS, structural score 1.0, confidence 5/6
 * Naming    : reference-placeholder-resolution (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void Game_ResetState(void)
{
  int32_t byId;
  uint32_t player_ref;
  uint32_t uintValue3;
  long double musicVolume;
  GuestGame *game = (GuestGame *)igi_ptr((uintptr_t)g_game);

  Random_Init((Random *)&game->random1);
  Random_Init((Random *)&game->random2);
  Random_Seed((Random *)&game->random1, (unsigned int)(0x19111911));
  Random_Seed((Random *)&game->random2, (unsigned int)(0x19111911));
  game->paused = 0;
  game->healthMode = 0;
  for (int32_t index = 0; index < 4; index++) {
    game->players[index] = 0;
    game->unkD0[index] = 0;
  }
  byId = Task_FindById((int)(0));
  if (game->players[0] != 0) {
    TaskRef_Remove((Task **)igi_ptr((uintptr_t)game->players[0]));
    game->players[0] = 0;
  }
  if (byId != 0) {
    game->players[0] = TaskRef_Add((Task *)(uintptr_t)byId);
  }
  player_ref = *(uint32_t *)igi_ptr((uintptr_t)game->ref54);
  game->unk58 = 0;
  game->camera = HumanCamera_New((void *)(uintptr_t)player_ref, (void *)&game->unk60);
  if (byId != 0) {
    HumanCamera_SetHuman((HumanCamera *)igi_ptr((uintptr_t)game->camera), (Task *)(uintptr_t)byId);
  }
  musicVolume = (long double)Profile_GetMusicVolume();
  musicVolume = (long double)Profile_GetMusicVolume();
  Music_SetVolume((float)((float)((float)musicVolume)), (float)((float)0));
  musicVolume = (long double)Profile_GetSfxVolume();
  Music_SetSfxVolume((float)((float)musicVolume));
  byId = AppContext_GetTerrainLightmapsUsed();
  if (byId == 0) {
    uintValue3 = Level_GetStatic();
    Game_DeleteTasksOfType((Task *)(uintptr_t)(uintValue3));
  }
  return;

}
