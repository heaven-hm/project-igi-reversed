/*
 * project-igi-reversed — the Game Runtime playable mode.  See
 * runtime/include/runtime_game.h for the contract.
 */
#include "runtime_game.h"
#include "runtime.h"
#include "runtime_cli.h"
#include "runtime_shadow.h"
#include "runtime_vm.h"
#include "recomp.h"
#include "../../src/typed_globals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* shim/src/render_gl.c: frames presented so far. */
extern uint32_t g_frame_serial;
/* shim/src/kernel32.c: the guest's own millisecond tick. */
uint32_t win32_tick_count(void);
/* shim/src/render_gl.c: save the next presented frame to a path. */
void render_request_capture(const char *path, int width, int height);

static int g_game_active;
static int g_game_console;              /* 1: mode = console (headless, logs only) */
static int g_game_level;
static int g_game_frames;               /* presented frames budget (0 = none) */
static int g_game_seconds;              /* wall-clock budget (0 = none) */
static char g_game_capture[RT_VM_CAPTURE_MAX];
static int g_game_capture_width;
static int g_game_capture_height;
static uint32_t g_game_start_frame;
static uint32_t g_game_start_ms;
static int g_game_clock_started;
static int g_game_capture_requested;
static uint32_t g_game_capture_frame;
static int g_game_finished;
static char g_game_error[256];

int rt_game_active(void)
{
    return g_game_active;
}

int rt_game_level(void)
{
    return g_game_level;
}

int rt_game_console(void)
{
    return g_game_console;
}

const char *rt_game_error(void)
{
    return g_game_error;
}

int rt_game_configure(void)
{
    g_game_active = 0;
    g_game_level = 0;
    g_game_finished = 0;
    g_game_capture_requested = 0;
    g_game_clock_started = 0;
    g_game_error[0] = '\0';

    const RtVmSection *section = rt_vm_section();
    if (!section) {
        snprintf(g_game_error, sizeof(g_game_error),
                 "kind = game needs a [<name>] section in igi1vm.ini");
        return -1;
    }
    if (section->level <= 0) {
        snprintf(g_game_error, sizeof(g_game_error),
                 "section [%s] kind = game names no mission: add 'level = <n>'", section->name);
        return -1;
    }
    if (!rt_shadow_configured()) {
        snprintf(g_game_error, sizeof(g_game_error),
                 "section [%s] kind = game needs a shadow directory (--shadow <dir>): the game "
                 "loads the edited files from there and its own writes land there, never in the "
                 "game install", section->name);
        return -1;
    }
    if (section->mode[0] && strcmp(section->mode, "game") != 0 &&
        strcmp(section->mode, "console") != 0) {
        snprintf(g_game_error, sizeof(g_game_error),
                 "section [%s] kind = game has mode '%s': use mode = game (the game window) or "
                 "mode = console (the same run headless, logs only)", section->name, section->mode);
        return -1;
    }

    g_game_console = strcmp(rt_vm_game_mode(), "console") == 0;
    if (g_game_console) {
#if defined(_WIN32)
        _putenv("IGI_HEADLESS=1");
#else
        setenv("IGI_HEADLESS", "1", 1);
#endif
    }

    g_game_level = section->level;
    g_game_frames = section->frames;
    g_game_seconds = section->seconds;
    snprintf(g_game_capture, sizeof(g_game_capture), "%s", section->capture);
    g_game_capture_width = section->width;
    g_game_capture_height = section->height;
    if (runtime_cli_capture()[0])
        snprintf(g_game_capture, sizeof(g_game_capture), "%s", runtime_cli_capture());
    if (g_game_capture[0] && (g_game_capture_width <= 0 || g_game_capture_height <= 0)) {
        g_game_capture_width = 0;
        g_game_capture_height = 0;
    }
    /* The clock starts on the first game scheduler pass: the guest's tick
     * counter is not live yet when the section is resolved. */
    g_game_start_frame = g_frame_serial;
    g_game_start_ms = 0;
    g_game_active = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "runtime-game: level %d (the game's own level start and 30 fps loop) | "
                   "mode %s%s | frames %d seconds %d capture '%s' | shadow %s",
                   g_game_level, rt_vm_game_mode(),
                   g_game_console ? " (headless: no window, logs only)" : "", g_game_frames,
                   g_game_seconds, g_game_capture, rt_shadow_dir());
    return 0;
}

int rt_game_frame_tick(void)
{
    if (!g_game_active || g_game_finished)
        return g_game_finished;
    uint32_t now_ms = win32_tick_count();
    if (!g_game_clock_started) {
        g_game_clock_started = 1;
        g_game_start_ms = now_ms;
    }
    uint32_t presented = g_frame_serial - g_game_start_frame;
    uint32_t elapsed_ms = now_ms - g_game_start_ms;
    int frames_done = g_game_frames > 0 && presented >= (uint32_t)g_game_frames;
    int seconds_done = g_game_seconds > 0 && elapsed_ms >= (uint32_t)g_game_seconds * 1000u;
    if (!frames_done && !seconds_done)
        return 0;

    /* The frame the budget ends on is the picture of the run: ask the renderer
     * for that frame and let its present land before the loop is ended. */
    if (g_game_capture[0] && !g_game_capture_requested) {
        g_game_capture_requested = 1;
        g_game_capture_frame = presented;
        render_request_capture(g_game_capture, g_game_capture_width, g_game_capture_height);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "runtime-game: capture %s", g_game_capture);
        return 0;
    }
    if (g_game_capture_requested && presented == g_game_capture_frame)
        return 0;

    g_game_finished = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "runtime-game: done - %u frames presented in %.1f s, ending the run",
                   presented, (double)elapsed_ms / 1000.0);
    /* AppMain_WinMain's loop flag (the recovered global gRunning): clearing it
     * ends the game's own loop the way closing the window does. */
    gRunning = 0;
    return 1;
}
