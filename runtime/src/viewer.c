/* Game Runtime viewer: window + device + renderer with no flow screen.
 *
 * The game's own boot brings up the window (AppMain_WinMain), then `Game_Start`
 * runs `Modules_Open` (which initialises the engine, including the single
 * `Display_Open`) and finally starts the flow screen (`Flow_New` +
 * `Flow_SetRequest`), which is what begins the intro, the menus and the level.
 *
 * A viewer run replaces `Game_Start` (0x00401000) with `rt_viewer_game_start`:
 * it runs `Modules_Open` and `Game_SetDisplayMode` (the display mode creates the
 * Direct3D device and the renderer), then runs a frame loop that draws what the
 * `[viewer]` section asks for and presents it. `Flow_New`/`Flow_SetRequest` are
 * never reached, so no flow screen starts and no level loads.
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

/* Default frame budget: 30 frames so a status message (shown from its second
 * frame) and the model are on screen when the last frame is captured. */
#define VIEWER_DEFAULT_FRAMES 30

static ViewerConfig g_viewer = { "", "", "", "", "", "", "", "viewer", 0 };
static char g_ini_path[1100];

/* shim/src/render_gl.c: save the next presented frame to a path. */
void render_request_capture(const char *path);
static int g_viewer_requested;

/* CLI values override the ini section; they live for the whole run. */
static char g_cli_model[256], g_cli_model_dir[512], g_cli_model_file[256], g_cli_sound[256],
    g_cli_message[512], g_cli_capture[512];
static char g_cli_ini[512], g_cli_section[128];
static int g_cli_frames;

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
    return g_viewer_requested;
}

const ViewerConfig *viewer_config(void)
{
    return &g_viewer;
}

/* ---- CLI ---------------------------------------------------------------- */

static int option_value(char **argv, int *index, int argc, const char *name, const char **value)
{
    const char *a = argv[*index];
    size_t n = strlen(name);
    if (strcmp(a, name) == 0) {
        if (*index + 1 >= argc)
            return 1;
        *value = argv[++(*index)];
        return 1;
    }
    if (strncmp(a, name, n) == 0 && a[n] == '=') {
        *value = a + n + 1;
        return 1;
    }
    return 0;
}

int viewer_cli_option(char **argv, int *index, int argc)
{
    const char *value = NULL;
    if (strcmp(argv[*index], "--viewer") == 0) {
        g_viewer_requested = 1;
        /* `--viewer <section>` names the ini block; a path or the next flag is
         * left alone (the ordinary `--viewer` alone picks [viewer]). */
        if (*index + 1 < argc && argv[*index + 1][0] != '-' && !strchr(argv[*index + 1], '/') &&
            !strchr(argv[*index + 1], '\\'))
            snprintf(g_cli_section, sizeof(g_cli_section), "%s", argv[++(*index)]);
        return 1;
    }
    if (option_value(argv, index, argc, "--viewer", &value)) {
        g_viewer_requested = 1;
        if (value && *value)
            snprintf(g_cli_section, sizeof(g_cli_section), "%s", value);
        return 1;
    }
    if (option_value(argv, index, argc, "--runtime", &value)) {
        snprintf(g_cli_section, sizeof(g_cli_section), "%s", value ? value : "viewer");
        g_viewer_requested = 1;
        return 1;
    }
    if (option_value(argv, index, argc, "--capture", &value)) {
        snprintf(g_cli_capture, sizeof(g_cli_capture), "%s", value ? value : "");
        return 1;
    }
    if (option_value(argv, index, argc, "--model", &value)) {
        snprintf(g_cli_model, sizeof(g_cli_model), "%s", value ? value : "");
        return 1;
    }
    if (option_value(argv, index, argc, "--model-dir", &value)) {
        snprintf(g_cli_model_dir, sizeof(g_cli_model_dir), "%s", value ? value : "");
        return 1;
    }
    if (option_value(argv, index, argc, "--model-file", &value)) {
        snprintf(g_cli_model_file, sizeof(g_cli_model_file), "%s", value ? value : "");
        return 1;
    }
    if (option_value(argv, index, argc, "--ini", &value)) {
        snprintf(g_cli_ini, sizeof(g_cli_ini), "%s", value ? value : "");
        return 1;
    }
    if (option_value(argv, index, argc, "--frames", &value)) {
        g_cli_frames = value ? atoi(value) : 0;
        if (g_cli_frames < 1)
            g_cli_frames = VIEWER_DEFAULT_FRAMES;
        return 1;
    }
    return 0;
}

/* ---- [viewer] ini section ----------------------------------------------- */

static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1]))
        *--e = '\0';
    return s;
}

static int file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

/* Reads the `[section]` block of an ini file into `g_viewer`. Returns 1 when
 * the file was read (the section may still be missing from it). */
static int viewer_read_section(const char *path, const char *section, ViewerConfig *config)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char line[1024];
    int in_section = 0;
    while (fgets(line, sizeof(line), f)) {
        char *text = trim(line);
        if (!*text || *text == ';' || *text == '#')
            continue;
        if (*text == '[') {
            char *end = strchr(text, ']');
            if (end)
                *end = '\0';
            in_section = strcmp(trim(text + 1), section) == 0;
            continue;
        }
        if (!in_section)
            continue;
        char *eq = strchr(text, '=');
        if (!eq)
            continue;
        *eq = '\0';
        char *key = trim(text);
        char *value = trim(eq + 1);
        /* A `key = value ; comment` keeps the value only. */
        for (char *p = value; *p; p++) {
            if (*p == ';' || *p == '#') {
                *p = '\0';
                break;
            }
        }
        value = trim(value);
        size_t len = strlen(value);
        if (len >= 2 && ((value[0] == '"' && value[len - 1] == '"') || (value[0] == '\'' && value[len - 1] == '\''))) {
            value[len - 1] = '\0';
            value++;
        }
        if (strcmp(key, "model") == 0)
            snprintf(g_cli_model, sizeof(g_cli_model), "%s", value);
        else if (strcmp(key, "model_dir") == 0)
            snprintf(g_cli_model_dir, sizeof(g_cli_model_dir), "%s", value);
        else if (strcmp(key, "model_file") == 0)
            snprintf(g_cli_model_file, sizeof(g_cli_model_file), "%s", value);
        else if (strcmp(key, "sound") == 0)
            snprintf(g_cli_sound, sizeof(g_cli_sound), "%s", value);
        else if (strcmp(key, "message") == 0)
            snprintf(g_cli_message, sizeof(g_cli_message), "%s", value);
        else if (strcmp(key, "capture") == 0)
            snprintf(g_cli_capture, sizeof(g_cli_capture), "%s", value);
        else if (strcmp(key, "frames") == 0) {
            g_cli_frames = atoi(value);
            if (g_cli_frames < 1)
                g_cli_frames = VIEWER_DEFAULT_FRAMES;
        }
        (void)config;
    }
    fclose(f);
    return 1;
}

/* Where the viewer reads its section from: --ini, IGI_VIEWER_INI, then
 * igi-mods.ini / igi1vm.ini in the game folder and in the working directory. */
static int viewer_find_ini(const char *game_dir, char *out, size_t out_size)
{
    if (g_cli_ini[0]) {
        snprintf(out, out_size, "%s", g_cli_ini);
        return 1;
    }
    const char *env = getenv("IGI_VIEWER_INI");
    if (env && *env) {
        snprintf(out, out_size, "%s", env);
        return 1;
    }
    static const char *names[] = { "igi-mods.ini", "igi1vm.ini" };
    char candidate[1100];
    for (int i = 0; i < 2; i++) {
        if (game_dir && *game_dir) {
            snprintf(candidate, sizeof(candidate), "%s/%s", game_dir, names[i]);
            if (file_exists(candidate)) {
                snprintf(out, out_size, "%s", candidate);
                return 1;
            }
        }
        if (file_exists(names[i])) {
            snprintf(out, out_size, "%s", names[i]);
            return 1;
        }
    }
    return 0;
}

/* Writes a NUL-terminated string into guest memory (a profile field). */
static void viewer_write_text(uint32_t address, const char *text)
{
    uint32_t index = 0;
    for (; text[index] != '\0'; index++)
        WR8(address + index, (uint32_t)(uint8_t)text[index]);
    WR8(address + index, 0u);
}

void viewer_load_config(const char *game_dir)
{
    char ini[1100];
    const char *section = g_cli_section[0] ? g_cli_section : "viewer";
    if (viewer_find_ini(game_dir, ini, sizeof(ini))) {
        if (viewer_read_section(ini, section, &g_viewer)) {
            snprintf(g_ini_path, sizeof(g_ini_path), "%s", ini);
            g_viewer.ini_path = g_ini_path;
        } else if (g_cli_ini[0]) {
            viewer_print("viewer: warning: cannot read ini %s", ini);
        }
    }
    g_viewer.model = g_cli_model;
    g_viewer.model_dir = g_cli_model_dir;
    g_viewer.model_file = g_cli_model_file;
    g_viewer.sound = g_cli_sound;
    g_viewer.message = g_cli_message;
    g_viewer.capture = g_cli_capture;
    g_viewer.section = section;
    g_viewer.frames = g_cli_frames > 0 ? g_cli_frames : VIEWER_DEFAULT_FRAMES;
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

/* ---- Game Runtime bring-up ---------------------------------------------- */

int rt_viewer_game_start(Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    (void)ecx;
    (void)eax;
    if (!g_viewer_requested)
        return 0;

    const ViewerConfig *config = &g_viewer;
    viewer_print("viewer: section [%s]%s%s | model '%s' sound '%s' message '%s' frames %d",
                 config->section, config->ini_path[0] ? " from " : "", config->ini_path,
                 config->model ? config->model : "", config->sound ? config->sound : "",
                 config->message ? config->message : "", config->frames);

    /* The engine and renderer bring-up: Modules_Open opens the display exactly
     * once (Core_Init -> Display_Open) and initialises Direct3D and the render
     * modules. This is the only Display_Open of the run. */
    viewer_print("viewer: Modules_Open (window + display + renderer)");
    guest_call(c, ADDR_MODULES_OPEN, 0, NULL);
    /* The display mode is where the Direct3D device and its texture formats are
     * created.  Game_SetDisplayMode takes the resolution and the DirectDraw
     * driver name from the active profile, which the menu flow normally loads
     * from disk; with no flow, 640x480x16 and the all-zero DirectDraw driver
     * GUID stand in for it.  Retail's Display_EnumDriverCB accepts only a driver
     * whose description is exactly that GUID string, so the shim enumerates the
     * single driver under that description. */
    uint32_t profile = guest_call(c, ADDR_PROFILE_ACTIVE, 0, NULL);
    WR32(profile + 0x0Cu, 640u);
    WR32(profile + 0x10u, 480u);
    WR32(profile + 0x14u, 16u);
    viewer_write_text(profile + 0x1Fu, "{00000000-0000-0000-0000-000000000000}");
    viewer_write_text(profile + 0x11Fu, "{00000000-0000-0000-0000-000000000000}");
    viewer_print("viewer: Game_SetDisplayMode (Direct3D device)");
    guest_call(c, ADDR_GAME_SET_DISPLAY_MODE, 0, NULL);
    viewer_print("viewer: display mode set w %u h %u", RD32(ADDR_DISPLAY_MODE + 0x04u),
                 RD32(ADDR_DISPLAY_MODE + 0x08u));

    if (config->model && config->model[0]) {
        int loaded = viewer_model_init(config->model);
        viewer_print("viewer: model '%s' %s", config->model, loaded ? "loaded" : "not loaded");
    }
    viewer_features_start();

    int frames = config->frames > 0 ? config->frames : VIEWER_DEFAULT_FRAMES;
    for (int frame = 0; frame < frames; frame++) {
        guest_call(c, ADDR_DISPLAY_CLEAR, 0, NULL);
        viewer_model_frame();
        viewer_features_frame();
        if (frame == frames - 1 && config->capture && config->capture[0])
            render_request_capture(config->capture);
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
