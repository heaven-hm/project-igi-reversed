/* VM Runtime viewer: window + Direct3D device + renderer with no flow screen.
 *
 * A viewer run boots the game as usual, but the game's `Game_Start` never starts
 * the flow screen: the bring-up runs the engine init (`Modules_Open`, which owns
 * the single `Display_Open`) and the display mode (`Game_SetDisplayMode`, which
 * creates the Direct3D device), then a frame loop draws whatever the `[viewer]`
 * section asks for and presents it. No intro, no menu, no level.
 *
 * CLI:  igi1 <gamedir> --viewer <name> [--capture out.png] [--frames N] [--logs]
 *       igi1vm start game <name> [--frames N] [--logs]
 * Config: the [<name>] block of igi1vm.ini (runtime/include/runtime_vm.h), read
 * through runtime/src/runtime_cli.c.  The block's `kind` selects the
 * presentation (runtime/include/viewer_presentation.h): the one table that
 * decides whether a run draws a 3D scene, a HUD, a sound, a status message, a
 * script or the game's playable mode.
 *
 * A section may also name a compiled script (`script = <path>.qvm`, see
 * viewer_script.h): the viewer runs it in the game's script VM once the
 * engine and display are up and before its frame loop.
 */
#ifndef IGI_VIEWER_H
#define IGI_VIEWER_H

#include <stdint.h>

#include "viewer_presentation.h"

typedef struct ViewerConfig {
    ViewerKind kind;                        /* the normalised section kind */
    const ViewerPresentation *presentation; /* what `kind` presents (never NULL) */
    int hud;                /* [hud] section: draw the game's HUD with the values below */
    const char *hud_weapon; /* [hud] weapon: game id or model key; "" = the WEAPONS/<name> file being run */
    int hud_ammo;           /* [hud] ammo: rounds in the magazine (0 = the weapon's clipSize) */
    int hud_mag;            /* [hud] mag: rounds in reserve */
    int hud_health;         /* [hud] health percent; -1 = the game's full starting health */
    int human;              /* [human] section: the game's human / player model */
    int human_view_third;   /* [human] view: 1 = third-person (default), 0 = first-person */
    int human_anim;         /* [human] anim: the animation item the game plays (default 2) */
    const char *model;      /* [viewer] model: asset name to load and draw */
    const char *model_dir;  /* [viewer] model_dir: resource directory it lives in */
    const char *model_file; /* [viewer] model_file: .mtp container that holds it */
    const char *sound;      /* [viewer] sound: sound name to play */
    const char *message;    /* [viewer] message: status message text */
    const char *script;     /* section script: compiled QVM run before the frame loop */
    const char *capture;    /* --capture <file>: save the last frame (.png/.bmp) */
    const char *ini_path;   /* the ini the section was read from ("" when none) */
    const char *section;    /* the ini section used ("viewer" by default) */
    const char *kind_text;  /* the section's own `kind` key ("" when none) */
    int kind_defaulted;     /* 1 when the kind fell back to the model default */
    int section_from_ini;   /* 1 when the section came from the ini file */
    int level;              /* kind = game: the mission the section names */
    int frames;             /* --frames <n>; 0 = viewer default */
    int width;              /* the section's capture width (0 = the render size) */
    int height;             /* the section's capture height */
    int display_width;      /* `display = WxH`: the display mode the run uses (0 = the game's config) */
    int display_height;
} ViewerConfig;

/* Set when the run asked for the viewer (`--viewer` / `--runtime <section>`). */
int viewer_requested(void);

/* The resolved configuration (valid once viewer_requested() is true): the
 * igi1vm.ini section resolved by runtime_cli_apply_section plus the CLI's
 * --frames and --capture. */
const ViewerConfig *viewer_config(void);

/* The VM Runtime entry point, installed as the recompiled `Game_Start`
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
void viewer_hud_start(void);                /* once, before the first frame of a hud section */
void viewer_hud_frame(void);                /* once per frame of a hud section */
int viewer_human_start(const char *model);  /* load the human model and build its object; 0 = not drawn */
void viewer_human_frame(void);              /* draw one frame of the human model */

#endif
