/* Game Runtime viewer: window + Direct3D device + renderer with no flow screen.
 *
 * A viewer run boots the game as usual, but the game's `Game_Start` never starts
 * the flow screen: the bring-up runs the engine init (`Modules_Open`, which owns
 * the single `Display_Open`) and the display mode (`Game_SetDisplayMode`, which
 * creates the Direct3D device), then a frame loop draws whatever the `[viewer]`
 * section asks for and presents it. No intro, no menu, no level.
 *
 * CLI:  igi1 <gamedir> --viewer [--capture out.png] [--frames N] [--model NAME]
 *       igi1 <gamedir> --runtime <section>
 * Config: [viewer] section of igi-mods.ini / igi1vm.ini (or --ini <path>).
 */
#ifndef IGI_VIEWER_H
#define IGI_VIEWER_H

#include <stdint.h>

typedef struct ViewerConfig {
    const char *model;      /* [viewer] model: asset name to load and draw */
    const char *model_dir;  /* [viewer] model_dir: resource directory it lives in */
    const char *model_file; /* [viewer] model_file: .mtp container that holds it */
    const char *sound;      /* [viewer] sound: sound name to play */
    const char *message;    /* [viewer] message: status message text */
    const char *capture;    /* --capture <file>: save the last frame (.png/.bmp) */
    const char *ini_path;   /* the ini the section was read from ("" when none) */
    const char *section;    /* the ini section used ("viewer" by default) */
    int frames;             /* --frames <n>; 0 = viewer default */
} ViewerConfig;

/* Set when the run asked for the viewer (`--viewer` / `--runtime <section>`). */
int viewer_requested(void);

/* The resolved configuration (valid once viewer_requested() is true; the ini
 * section is applied when the run starts, see viewer_load_config). */
const ViewerConfig *viewer_config(void);

/* Parse the viewer CLI options. Returns 1 when argv[*index] was a viewer
 * option (the index is advanced past its value, if any). */
int viewer_cli_option(char **argv, int *index, int argc);

/* Apply the ini `[section]` (and the CLI overrides) to the configuration.
 * `game_dir` is where the ini file is looked for. */
void viewer_load_config(const char *game_dir);

/* The Game Runtime entry point, installed as the recompiled `Game_Start`
 * (0x00401000) entry hook. Returns 1 when the viewer handled the call (the
 * guest's Game_Start then returns 0 and AppMain_WinMain tears the window
 * down), 0 for a stock game run. */
int rt_viewer_game_start(Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret);

/* Feature hooks, one pair per viewer feature. Implementations live in the
 * feature modules (runtime/src/viewer_model.c, runtime/src/viewer_audio_status.c);
 * viewer.c carries weak no-op defaults so a missing feature is simply off. */
int viewer_model_init(const char *model);   /* load the named model; 0 = nothing drawn */
void viewer_model_frame(void);              /* draw one frame of the model */
void viewer_features_start(void);           /* once, before the first frame */
void viewer_features_frame(void);           /* once per frame, before the capture */

#endif
