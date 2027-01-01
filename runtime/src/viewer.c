/* Game viewer host: the runtime's window, device and renderer with no flow
 * screen, drawing one named model loaded through the game's own loader.
 *
 * The entry is the recompiler's host replacement for Game_Start (0x00401000,
 * tools/recomp/gen.py RUNTIME_HOOKS): when the command line asked for a
 * viewer, this file runs Game_Start's own prologue, Modules_Open (which opens
 * the display, once, and initialises the engine and renderer), the display
 * mode, the model, the frame loop and the capture; the game then tears the
 * window down itself.  With no viewer requested the hook declines and the
 * game boots as it always does.
 */
#include "viewer.h"
#include "runtime.h"
#include "native.h"
#include "../../src/igi.h"

#include <stdio.h>
#include <string.h>

ViewerConfig g_viewer_config;

/* Recovered US retail addresses the viewer drives (IGI.EXE v1.0, SHA-256
 * dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01). */
#define VIEWER_GAME_START         0x00401000u  /* Game_Start(void) */
#define VIEWER_MODULES_OPEN       0x00402930u  /* Modules_Open(void) */
#define VIEWER_SET_NAME           0x0048F100u  /* AppContext_SetName(const char *) */
#define VIEWER_SET_QVM_ONLY       0x0048F330u  /* AppContext_SetQvmOnly(int) */
#define VIEWER_SET_DISPLAY_MODE   0x00416010u  /* Game_SetDisplayMode(void) */
#define VIEWER_PROFILE_ACTIVE     0x00406220u  /* Profile_GetActive(void) */
#define VIEWER_DISPLAY_MODE       0x00C28B40u  /* Display_GetMode(): the current DisplayMode */
#define VIEWER_APP_NAME           0x00536144u  /* the application name string */

static void viewer_write_string(uint32_t address, const char *text)
{
    uint32_t index = 0;
    for (; text[index] != '\0'; index++)
        WR8(address + index, (uint32_t)(uint8_t)text[index]);
    WR8(address + index, 0u);
}

int viewer_requested(void)
{
    return g_viewer_config.model && g_viewer_config.model[0] != '\0';
}

uint32_t viewer_run(void)
{
    const char *model = g_viewer_config.model;
    int frames = g_viewer_config.frames > 0 ? g_viewer_config.frames : 3;

    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model '%s' (no level, no flow)", model);

    /* Game_Start's own prologue: the application name and the QVM-only flag,
     * then Modules_Open -- which is the one and only place the display is
     * opened (Modules_Open -> AllTaskTypes_Open -> TaskTypes_Open ->
     * Engine_Init -> ViewModules_Init -> ... -> Core_Init -> Display_Open).
     * Calling Core_Init or Engine_Init here again would be the second open. */
    const uint32_t app_name = VIEWER_APP_NAME;
    (void)igi_call_guest(VIEWER_SET_NAME, 1u, &app_name);
    const uint32_t qvm_only = 1u;
    (void)igi_call_guest(VIEWER_SET_QVM_ONLY, 1u, &qvm_only);
    (void)igi_call_guest(VIEWER_MODULES_OPEN, 0u, NULL);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: engine up (Modules_Open)");

    /* The display mode is where the Direct3D device and its texture formats
     * are created.  Game_SetDisplayMode takes the resolution and the device
     * name from the active profile, which the menu flow normally loads from
     * disk; with no flow the 640x480x16 window mode and the DirectDraw
     * driver name stand in for it. */
    const uint32_t profile = igi_call_guest(VIEWER_PROFILE_ACTIVE, 0u, NULL);
    WR32(profile + 0x0Cu, 640u);
    WR32(profile + 0x10u, 480u);
    WR32(profile + 0x14u, 16u);
    viewer_write_string(profile + 0x1Fu, "{00000000-0000-0000-0000-000000000000}");
    viewer_write_string(profile + 0x11Fu, "{00000000-0000-0000-0000-000000000000}");
    (void)igi_call_guest(VIEWER_SET_DISPLAY_MODE, 0u, NULL);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: display mode set w %u h %u", RD32(VIEWER_DISPLAY_MODE + 0x04u), RD32(VIEWER_DISPLAY_MODE + 0x08u));

    if (viewer_model_init(model) != 0) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "viewer: could not load model '%s'", model);
        return 0;
    }

    for (int frame = 0; frame < frames; frame++) {
        if (frame == frames - 1 && g_viewer_config.capture && g_viewer_config.capture[0])
            render_request_capture(g_viewer_config.capture);
        viewer_model_frame();
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: presented %d frame(s) of '%s'%s%s",
                   frames, model, g_viewer_config.capture && g_viewer_config.capture[0] ? ", captured " : "",
                   g_viewer_config.capture && g_viewer_config.capture[0] ? g_viewer_config.capture : "");
    return 0;
}

/* Host replacement for Game_Start, called by the recompiled guest entry before
 * its body would run.  Returns 1 when it handled the call (and wrote the
 * result *ret with the caller's esp), 0 to let the game's own body run. */
int rt_viewer_game_start(Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    (void)c;
    (void)ecx;
    (void)eax;
    if (!viewer_requested())
        return 0;
    uint32_t result = viewer_run();
    *ret = ((uint64_t)(esp + 4u) << 32) | (uint64_t)(result & 0xFFu);
    return 1;
}
