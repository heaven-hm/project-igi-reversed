/*
 * Project I.G.I. (2000) - decompiled function 00416F40
 *
 * Name      : Game_ClearPlayers
 * Module    : core
 * Signature : void Game_ClearPlayers(void)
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

void Game_ClearPlayers(void)
{
  GuestGame *game = (GuestGame *)igi_ptr((uintptr_t)g_game);
  GuestStatusScreen *status = (GuestStatusScreen *)igi_ptr((uintptr_t)StatusScreen_Get());

  if (status != (GuestStatusScreen *)0) {
    StatusMessageScreen_Clear(status->messages);
  }
  if (*(uint32_t *)igi_ptr((uintptr_t)game->ref54) != 0) {
    Task_DeleteChildren((Task *)(uintptr_t)(*(uint32_t *)igi_ptr((uintptr_t)game->ref54)));
  }
  for (int32_t index = 0; index < 4; index++) {
    if (game->players[index] != 0) {
      TaskRef_Remove((Task **)igi_ptr((uintptr_t)game->players[index]));
      game->players[index] = 0;
    }
  }
  return;

}
