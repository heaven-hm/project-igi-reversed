/* Game Runtime viewer: window + device + renderer with no flow screen.
 *
 * The game's own boot brings up the window (AppMain_WinMain), then `Game_Start`
 * runs `Modules_Open` (which initialises the engine, including the single
 * `Display_Open`) and finally starts the flow screen (`Flow_New` +
 * `Flow_SetRequest`), which is what begins the intro, the menus and the level.
 *
 * A viewer run replaces `Game_Start` (0x00401000) with `rt_viewer_game_start`:
 * it runs `Game_Start`'s own preamble (`AppContext_SetName` and
 * `AppContext_SetQvmOnly`), then `Modules_Open`, the config load
 * (`Config_Read`, the first call `Flow_CreateHandler` makes) and
 * `Game_SetDisplayMode` (the display mode creates the Direct3D device and the
 * renderer), then runs a frame loop that draws what the `[viewer]` section asks
 * for and presents it. `Flow_New`/`Flow_SetRequest` are never reached, so no
 * flow screen starts and no level loads.
 *
 * `Modules_Open` is the one owner of `Display_Open` (through
 * AllTaskTypes_Open -> TaskTypes_Open -> Engine_Init -> ... -> Core_Init):
 * nobody calls `Core_Init` or `Engine_Init` again after it, because the game's
 * own Display_Open guard stops the process with "Display can only be opened
 * once!" on a second call.
 *
 * `Game_Start` is an active C11 native, and `AppMain_WinMain` (also C11) calls
 * it as a plain C call, which would never reach the recompiled entry hook. The
 * viewer therefore declines `AppMain_WinMain`'s C11 body for its run
 * (`g_native_decline`): AppMain_WinMain runs as its recompiled guest code, as
 * retail does, and its `call 0x401000` reaches the hook.
 */
#include "recomp.h"
#include "runtime.h"
#include "native.h"
#include "viewer.h"
#include "viewer_script.h"
#include "runtime_cli.h"
#include "runtime_vm.h"
#include "platform.h"
#include "ddraw_priv.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ADDR_GAME_START 0x00401000u
#define ADDR_MODULES_OPEN 0x00402930u
#define ADDR_GAME_SET_DISPLAY_MODE 0x00416010u
#define ADDR_PROFILE_ACTIVE 0x00406220u  /* Profile_GetActive(void) */
#define ADDR_DISPLAY_MODE 0x00C28B40u    /* Display_GetMode(): the live DisplayMode record */
#define ADDR_DISPLAY_CLEAR 0x00491A30u
#define ADDR_DISPLAY_SWAP_BUFFERS 0x00491CC0u
#define ADDR_APP_MAIN_WINMAIN 0x0048F530u

/* Game_Start's own preamble and Flow_CreateHandler's config load: the viewer
 * takes Game_Start's place, so it calls the same natives with the same
 * arguments the game pushes (the app name string at 0x00536144 and the
 * "LOCAL:config.qsc" string at 0x005362F4). */
#define ADDR_APP_CONTEXT_SET_NAME 0x0048F100u
#define ADDR_APP_CONTEXT_SET_QVM_ONLY 0x0048F330u
#define ADDR_CONFIG_READ 0x00405850u
#define ADDR_APP_NAME 0x00536144u        /* "IGI", the string Game_Start passes */
#define ADDR_GAME_CONFIG_PATH 0x005362F4u /* "LOCAL:config.qsc" */

/* Default frame budget: 30 frames so a status message (shown from its second
 * frame) and the model are on screen when the last frame is captured. */
#define VIEWER_DEFAULT_FRAMES 30

static ViewerConfig g_viewer;
static char g_viewer_model[RT_VM_ASSET_MAX];
static char g_viewer_sound[RT_VM_ASSET_MAX];
static char g_viewer_message[RT_VM_ASSET_MAX];
static char g_viewer_hud_weapon[RT_VM_ASSET_MAX];
static char g_viewer_script[RT_VM_CAPTURE_MAX];

/* shim/src/render_gl.c: save the next presented frame as a width x height image
 * (0 keeps the game's render size). */
void render_request_capture(const char *path, int width, int height);

static void viewer_print(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}

int viewer_requested(void)
{
    return runtime_cli_requested();
}

/* The presentation selector: the view a section's kind names.  A kind that
 * asks for nothing (a sound, a status message) is not given a 3D view, and a
 * model view is not given a HUD. */
ViewerPresentation viewer_presentation_for_kind(const char *kind)
{
    if (!kind)
        return VIEWER_PRESENT_MODEL;
    if (strcmp(kind, "hud") == 0)
        return VIEWER_PRESENT_HUD;
    if (strcmp(kind, "human") == 0 || strcmp(kind, "player") == 0)
        return VIEWER_PRESENT_PLAYER;
    if (strcmp(kind, "sound") == 0)
        return VIEWER_PRESENT_SOUND;
    if (strcmp(kind, "status") == 0 || strcmp(kind, "message") == 0)
        return VIEWER_PRESENT_STATUS;
    if (strcmp(kind, "script") == 0)
        return VIEWER_PRESENT_SCRIPT;
    if (strcmp(kind, "game") == 0)
        return VIEWER_PRESENT_PLAYABLE;
    return VIEWER_PRESENT_MODEL;
}

const char *viewer_presentation_name(ViewerPresentation presentation)
{
    switch (presentation) {
    case VIEWER_PRESENT_HUD:
        return "hud";
    case VIEWER_PRESENT_PLAYER:
        return "player";
    case VIEWER_PRESENT_SOUND:
        return "sound";
    case VIEWER_PRESENT_STATUS:
        return "status";
    case VIEWER_PRESENT_SCRIPT:
        return "script";
    case VIEWER_PRESENT_PLAYABLE:
        return "playable";
    case VIEWER_PRESENT_MODEL:
    default:
        return "model";
    }
}

/* The run's configuration is the igi1vm.ini block that runtime_vm.c resolved
 * (runtime_cli_apply_section) with the CLI's --frames and --capture applied on
 * top. `asset` is the model, the sound or the status message, by `kind`. */
const ViewerConfig *viewer_config(void)
{
    const RtVmSection *section = rt_vm_section();
    g_viewer.presentation = VIEWER_PRESENT_MODEL;
    g_viewer.hud = 0;
    g_viewer.hud_weapon = "";
    g_viewer.hud_ammo = 0;
    g_viewer.hud_mag = 0;
    g_viewer.hud_health = 0;
    g_viewer.model = "";
    g_viewer.model_dir = "";
    g_viewer.model_file = "";
    g_viewer.sound = "";
    g_viewer.message = "";
    g_viewer.capture = "";
    g_viewer.script = "";
    g_viewer.ini_path = rt_vm_ini_path();
    g_viewer.section = runtime_cli_section()[0] ? runtime_cli_section() : "viewer";
    g_viewer.frames = VIEWER_DEFAULT_FRAMES;
    g_viewer.width = 0;
    g_viewer.height = 0;
    if (section) {
        g_viewer.section = section->name;
        g_viewer.presentation = viewer_presentation_for_kind(section->kind);
        switch (g_viewer.presentation) {
        case VIEWER_PRESENT_HUD:
            g_viewer.hud = 1;
            snprintf(g_viewer_hud_weapon, sizeof(g_viewer_hud_weapon), "%s", section->hud_weapon);
            g_viewer.hud_weapon = g_viewer_hud_weapon;
            g_viewer.hud_ammo = section->hud_ammo;
            g_viewer.hud_mag = section->hud_mag;
            g_viewer.hud_health = section->hud_health;
            break;
        case VIEWER_PRESENT_SOUND:
            snprintf(g_viewer_sound, sizeof(g_viewer_sound), "%s", section->asset);
            g_viewer.sound = g_viewer_sound;
            break;
        case VIEWER_PRESENT_STATUS:
            snprintf(g_viewer_message, sizeof(g_viewer_message), "%s", section->asset);
            g_viewer.message = g_viewer_message;
            break;
        case VIEWER_PRESENT_PLAYABLE:
            break;   /* the game itself: nothing is drawn or driven here */
        case VIEWER_PRESENT_MODEL:
        case VIEWER_PRESENT_PLAYER:
        case VIEWER_PRESENT_SCRIPT:
        default:
            snprintf(g_viewer_model, sizeof(g_viewer_model), "%s", section->asset);
            g_viewer.model = g_viewer_model;
            break;
        }
        g_viewer.capture = section->capture;
        g_viewer.model_dir = section->model_dir;
        g_viewer.model_file = section->model_file;
        snprintf(g_viewer_script, sizeof(g_viewer_script), "%s", section->script);
        g_viewer.script = g_viewer_script;
        if (section->frames > 0)
            g_viewer.frames = section->frames;
        g_viewer.width = section->width;
        g_viewer.height = section->height;
    }
    if (runtime_cli_frames() > 0)
        g_viewer.frames = runtime_cli_frames();
    if (runtime_cli_capture()[0])
        g_viewer.capture = runtime_cli_capture();
    if (runtime_cli_script()[0])
        g_viewer.script = runtime_cli_script();
    return &g_viewer;
}

/* ---- feature hook defaults ----------------------------------------------
 * The feature modules (viewer_model.c, viewer_audio_status.c) provide the real
 * implementations; these weak defaults keep a build without them linkable and
 * the feature simply off. */
__attribute__((weak)) int viewer_model_init(const char *model)
{
    (void)model;
    return 0;
}

__attribute__((weak)) void viewer_model_frame(void)
{
}

__attribute__((weak)) void viewer_features_start(void)
{
}

__attribute__((weak)) void viewer_features_frame(void)
{
}

__attribute__((weak)) void viewer_hud_start(void)
{
}

__attribute__((weak)) void viewer_hud_frame(void)
{
}

/* ---- Game Runtime bring-up ---------------------------------------------- */

int rt_viewer_game_start(Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    (void)ecx;
    (void)eax;
    if (!viewer_requested())
        return 0;

    const ViewerConfig *config = viewer_config();
    viewer_print("viewer: section [%s]%s%s | kind %s (%s) | model '%s' sound '%s' message '%s' frames %d",
                 config->section, config->ini_path[0] ? " from " : "", config->ini_path,
                 viewer_presentation_name(config->presentation),
                 config->presentation == VIEWER_PRESENT_PLAYABLE ? "playable game" : "viewer",
                 config->model ? config->model : "", config->sound ? config->sound : "",
                 config->message ? config->message : "", config->frames);
    /* The playable mode is the game itself: decline the viewer's Game_Start so
     * the guest's own Game_Start runs, requests the level the command line
     * named and enters the game's own 30 fps loop (runtime_game.h). */
    if (config->presentation == VIEWER_PRESENT_PLAYABLE)
        return 0;

    /* Game_Start's own preamble, before Modules_Open: the application name the
     * window carries and the qvm-only script load flag. */
    uint32_t app_name = ADDR_APP_NAME;
    guest_call(c, ADDR_APP_CONTEXT_SET_NAME, 1, &app_name);
    uint32_t qvm_only = 1u;
    guest_call(c, ADDR_APP_CONTEXT_SET_QVM_ONLY, 1, &qvm_only);

    /* The engine and renderer bring-up: Modules_Open opens the display exactly
     * once (Core_Init -> Display_Open) and initialises Direct3D and the render
     * modules. This is the only Display_Open of the run. */
    viewer_print("viewer: Modules_Open (window + display + renderer)");
    guest_call(c, ADDR_MODULES_OPEN, 0, NULL);
    /* The active profile's resolution, render device and language: the game's
     * own config loader, the first call Flow_CreateHandler makes, reads them
     * from the game folder's config.qvm and applies the language alias. */
    uint32_t config_path = ADDR_GAME_CONFIG_PATH;
    guest_call(c, ADDR_CONFIG_READ, 1, &config_path);
    viewer_print("viewer: Game_SetDisplayMode (Direct3D device)");
    guest_call(c, ADDR_GAME_SET_DISPLAY_MODE, 0, NULL);
    viewer_print("viewer: display mode set w %u h %u", RD32(ADDR_DISPLAY_MODE + 0x04u),
                 RD32(ADDR_DISPLAY_MODE + 0x08u));

    /* The section's width/height are the capture size, not the render size: the
     * game keeps its own display mode. Resizing the window to the section size
     * doubled the window again (the window is opened at twice the game mode
     * for a readable size) and a Retina drawable doubled it once more, so a
     * 1280x960 section rendered a 5120x3840 drawable and the first frame cost
     * seconds. The capture is resampled from the viewport to this size. */
    const int capture_width = config->width > 0 ? config->width : 0;
    const int capture_height = config->height > 0 ? config->height : 0;
    if (capture_width > 0 && capture_height > 0)
        viewer_print("viewer: capture size %dx%d (section; display mode stays %ux%u)", capture_width,
                     capture_height, RD32(ADDR_DISPLAY_MODE + 0x04u), RD32(ADDR_DISPLAY_MODE + 0x08u));

    /* The section's script runs in the game's script VM with the engine and the
     * display up and before the first frame; an edited copy in the shadow
     * directory is the one loaded. A script that would boot a level is refused
     * there (viewer_script.c). */
    if (config->script && config->script[0]) {
        int ran = viewer_script_run(c, config->script);
        viewer_print("viewer: script '%s' %s", config->script, ran == 0 ? "ran" : "refused");
    }

    if (config->model && config->model[0]) {
        int loaded = viewer_model_init(config->model);
        viewer_print("viewer: model '%s' %s", config->model, loaded ? "loaded" : "not loaded");
    }
    viewer_features_start();
    if (config->hud)
        viewer_hud_start();

    int frames = config->frames > 0 ? config->frames : VIEWER_DEFAULT_FRAMES;
    for (int frame = 0; frame < frames; frame++) {
        guest_call(c, ADDR_DISPLAY_CLEAR, 0, NULL);
        if (config->hud)
            viewer_hud_frame();
        viewer_model_frame();
        viewer_features_frame();
        if (frame == frames - 1 && config->capture && config->capture[0])
            render_request_capture(config->capture, capture_width, capture_height);
        guest_call(c, ADDR_DISPLAY_SWAP_BUFFERS, 0, NULL);
        if (frame == 0 || frame == frames - 1)
            viewer_print("viewer: frame %d/%d presented", frame + 1, frames);
    }
    if (config->capture && config->capture[0])
        viewer_print("viewer: capture %s", config->capture);
    viewer_print("viewer: done (%d frames)", frames);

    /* Game_Start returns 0: AppMain_WinMain then tears the window down and
     * returns to the CRT startup, so the process ends as a stock run does. */
    *ret = ((uint64_t)(esp + 4u) << 32) | 0u;
    return 1;
}
