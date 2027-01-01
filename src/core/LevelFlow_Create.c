/*
 * Project I.G.I. (2000) - decompiled function 00488ED0
 *
 * Name      : LevelFlow_Create
 * Module    : core
 * Signature : void LevelFlow_Create(LevelFlow * levelFlow)
 * Evidence  : CFG gate PASS, structural score 0.714, confidence 5/6
 * Naming    : us-multisignal-verified (callgraph)
 * Target    : IGI.EXE, US retail v1.0
 * Binary    : SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01
 *
 * Recovered with Ghidra 12.2 and BinaryNinja from the retail executable. The C below is a
 * reading aid for the original machine code, not the original source.
 * See docs/EVIDENCE.md for how each function was recovered and named.
 */
#include "core.h"
#include "../us_guest_types.h"

void LevelFlow_Create(LevelFlow * levelFlow)
{
  int32_t left = (int32_t)igi_guest_addr(((const void *)igi_ptr((uintptr_t)((levelFlow)))));
  GuestLevelFlow *flow = (GuestLevelFlow *)igi_ptr((uintptr_t)left);
  int32_t get;
  GuestPlayerProfile *profile;

  g_level_flow = left;
  Game_ResetState();
  VarString_Init((VarString *)(uintptr_t)igi_guest_addr(flow->completeVarString));
  VarString_Init((VarString *)(uintptr_t)igi_guest_addr(flow->failedVarString));
  flow->pos.x = 0.0;
  flow->pos.y = 0.0;
  flow->pos.z = 0.0;
  flow->matrix.m[0] = 0.0;
  flow->matrix.m[1] = 0.0;
  flow->matrix.m[2] = 0.0;
  flow->matrix.m[3] = 0.0;
  flow->matrix.m[4] = 1.0;
  flow->matrix.m[5] = 0.0;
  flow->matrix.m[6] = 0.0;
  flow->matrix.m[7] = 0.0;
  flow->matrix.m[8] = 1.0;
  flow->matrix.count = 0;
  flow->unk70 = 0;
  flow->timeLimit = 0.0;
  flow->registered = 0;
  flow->isComplete = 0;
  flow->isFailed = 0;
  flow->nTick = 0;
  flow->wasFailed = 0;
  profile = (GuestPlayerProfile *)igi_ptr((uintptr_t)(Profile_GetActive()));
  if (profile == (GuestPlayerProfile *)0x0) {
    Warning_Show(((const char *)igi_ptr((uintptr_t)((string_LevelFlow_No_player_profile_fou_00541180)))));
    flow->eDifficulty = 1;
  }
  else {
    flow->eDifficulty = profile->difficulty;
  }
  get = Game_Get();
  GuestGame *game = (GuestGame *)igi_ptr((uintptr_t)get);
  flow->menu = MenuManager_New(game->root);
  return;

}
