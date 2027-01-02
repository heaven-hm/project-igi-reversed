/*
 * project-igi-reversed — the Game Runtime playable mode (`kind = game`).
 *
 * Every other section kind shows one asset in the viewport. A `kind = game`
 * section is the game itself: the section's `level = <n>` goes onto the guest
 * command line as the retail `levelN` token, which `Game_Init` (0x00415B10)
 * parses into the mission id and turns the intro off, so `Game_Start` requests
 * the level and the game's own flow loads it — the game's own loop, its own
 * input and its own HUD. Nothing is drawn or driven by the viewer.
 *
 *     [level3]
 *     kind    = game
 *     level   = 3            ; the retail `level3` mission token
 *     frames  = 300          ; presented frames before the run ends (0 = until closed)
 *     seconds = 0            ; wall-clock time (0 = none)
 *
 * The run needs a shadow directory (`--shadow <dir>` or the section's `shadow`
 * key): the edited files the person wrote are the ones the game loads and the
 * game's own writes land there, never in the retail install
 * (runtime/include/runtime_shadow.h).
 */
#ifndef IGI_RUNTIME_GAME_H
#define IGI_RUNTIME_GAME_H

/* Configure the playable run from the resolved [<name>] section and the CLI
 * overrides.  Returns 0 on success, -1 with the message in rt_game_error(). */
int rt_game_configure(void);

/* 1 when this run is the playable mode. */
int rt_game_active(void);

/* The mission the section names (0 when none). */
int rt_game_level(void);

/* 1 when the run is `mode = console`: the same game run with no UI window
 * (IGI_HEADLESS=1), printing the same log lines. */
int rt_game_console(void);

/* Called once per game scheduler pass (0x00402260, Flow_RunHandler): counts the
 * presented frames and the elapsed time, saves the capture when the budget is
 * spent and ends the run the way closing the window does.  Returns 1 when the
 * run was ended. */
int rt_game_frame_tick(void);

/* Why the last rt_game_configure failed ("" when it succeeded). */
const char *rt_game_error(void);

#endif
