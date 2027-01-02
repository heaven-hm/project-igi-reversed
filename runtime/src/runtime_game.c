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
#include <string.h>

/* shim/src/render_gl.c: frames presented so far. */
extern uint32_t g_frame_serial;
/* shim/src/gl_compat.c: console mode has no window, so there is no frame to read. */
int igi_is_headless(void);
/* shim/src/render_gl.c: save the next presented frame to a path. */
void render_request_capture(const char *path, int width, int height);

static int g_game_active;
static int g_game_level;
static int g_game_frames;               /* --frames budget (0 = none: the run ends when its window is closed) */
static char g_game_capture[RT_VM_CAPTURE_MAX];
static int g_game_capture_width;
static int g_game_capture_height;
static uint32_t g_game_start_frame;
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

    g_game_level = section->level;
    /* A playable run never ends on its own: the section's frames/seconds keys
     * are the viewer sections' budgets and do not apply to the game. Only an
     * explicit --frames on the command line bounds the run; otherwise it ends
     * when the window is closed (or the console run is stopped). */
    g_game_frames = runtime_cli_frames();
    snprintf(g_game_capture, sizeof(g_game_capture), "%s", section->capture);
    g_game_capture_width = section->width;
    g_game_capture_height = section->height;
    if (runtime_cli_capture()[0])
        snprintf(g_game_capture, sizeof(g_game_capture), "%s", runtime_cli_capture());
    if (g_game_capture[0] && (g_game_capture_width <= 0 || g_game_capture_height <= 0)) {
        g_game_capture_width = 0;
        g_game_capture_height = 0;
    }
    g_game_start_frame = g_frame_serial;
    g_game_active = 1;
    if (section->frames > 0 || section->seconds > 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "runtime-game: section [%s] frames %d seconds %d do not bound a playable "
                       "run: it ends when its window is closed (--frames N bounds it)",
                       section->name, section->frames, section->seconds);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "runtime-game: level %d (the game's own level start and 30 fps loop) | "
                   "%s | capture '%s' | shadow %s",
                   g_game_level,
                   g_game_frames > 0 ? "frame budget from --frames"
                                     : "no budget (ends when its window is closed)",
                   g_game_capture, rt_shadow_dir());
    return 0;
}

int rt_game_frame_tick(void)
{
    if (!g_game_active || g_game_finished)
        return g_game_finished;
    if (g_game_frames <= 0 && !g_game_capture[0])
        return 0;
    uint32_t presented = g_frame_serial - g_game_start_frame;
    int frames_done = g_game_frames > 0 && presented >= (uint32_t)g_game_frames;
    /* A capture run without a --frames budget is bounded by its picture: the
     * first presented frame is saved, then the run ends. */
    int capture_done = g_game_frames <= 0 && g_game_capture[0] && presented >= 1u;
    if (!frames_done && !capture_done)
        return 0;

    /* The frame the run ends on is the picture of the run: ask the renderer
     * for that frame and let its present land before the loop is ended. The
     * console mode window has no rendered frame to read. */
    if (g_game_capture[0] && !g_game_capture_requested) {
        g_game_capture_requested = 1;
        g_game_capture_frame = presented;
        if (igi_is_headless())
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "runtime-game: capture %s skipped: console mode has no rendered frame",
                           g_game_capture);
        else {
            render_request_capture(g_game_capture, g_game_capture_width, g_game_capture_height);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "runtime-game: capture %s", g_game_capture);
        }
        return 0;
    }
    if (g_game_capture_requested && presented == g_game_capture_frame)
        return 0;

    g_game_finished = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "runtime-game: done - %u frames presented, ending the run", presented);
    /* AppMain_WinMain's loop flag (the recovered global gRunning): clearing it
     * ends the game's own loop the way closing the window does. */
    gRunning = 0;
    return 1;
}
