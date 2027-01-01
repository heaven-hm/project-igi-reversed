/* Game Runtime viewer: window + Direct3D device + renderer with no flow screen.
 *
 * A viewer run boots the game as usual, but the game's `Game_Start` never starts
 * the flow screen: the bring-up runs the engine init (`Modules_Open`, which owns
 * the single `Display_Open`) and the display mode (`Game_SetDisplayMode`, which
 * creates the Direct3D device), then a frame loop draws whatever the `[viewer]`
 * section asks for and presents it. No intro, no menu, no level.
 *
 * CLI:  igi1 <gamedir> --viewer <name> [--capture out.png] [--frames N] [--logs]
 *       igi1vm start runtime-cli <name> [--frames N] [--logs]
 * Config: the [<name>] block of igi1vm.ini (runtime/include/runtime_vm.h), read
 * through runtime/src/runtime_cli.c.
 *
 * A section may also name a compiled script (`script = <path>.qvm`, see
 * viewer_script.h): the viewer runs it in the game's script VM once the
 * engine and display are up and before its frame loop.
 */
#ifndef IGI_VIEWER_H
#define IGI_VIEWER_H

#include <stdint.h>

/* The view a section's kind picks.  Each kind names one presentation and gets
 * nothing more: a model view has no HUD, a sound draws nothing, and the
 * playable game is the game's own loop instead of a viewer frame loop. */
typedef enum ViewerPresentation {
    VIEWER_PRESENT_MODEL = 0, /* kind = model: the model in a 3D view, free camera, no HUD */
    VIEWER_PRESENT_HUD,       /* kind = hud: the game's health bar and weapon/ammo */
    VIEWER_PRESENT_PLAYER,    /* kind = human: the player model, shown as a model view */
    VIEWER_PRESENT_SOUND,     /* kind = sound: the sound, nothing drawn */
    VIEWER_PRESENT_STATUS,    /* kind = status: the status message */
    VIEWER_PRESENT_SCRIPT,    /* kind = script: the section's script, then its asset */
    VIEWER_PRESENT_PLAYABLE,  /* kind = game: the game's own loop on the section's level */
} ViewerPresentation;

typedef struct ViewerConfig {
    ViewerPresentation presentation; /* the view the section's kind picked */
    int hud;                /* [hud] section: draw the game's HUD with the values below */
    const char *hud_weapon; /* [hud] weapon: the weapon the HUD names */
    int hud_ammo;           /* [hud] ammo: rounds in the magazine */
    int hud_mag;            /* [hud] mag: rounds in reserve */
    int hud_health;         /* [hud] health: health percent */
    const char *model;      /* [viewer] model: asset name to load and draw */
    const char *model_dir;  /* [viewer] model_dir: resource directory it lives in */
    const char *model_file; /* [viewer] model_file: .mtp container that holds it */
    const char *sound;      /* [viewer] sound: sound name to play */
    const char *message;    /* [viewer] message: status message text */
    const char *script;     /* section script: compiled QVM run before the frame loop */
    const char *capture;    /* --capture <file>: save the last frame (.png/.bmp) */
    const char *ini_path;   /* the ini the section was read from ("" when none) */
    const char *section;    /* the ini section used ("viewer" by default) */
    int frames;             /* --frames <n>; 0 = viewer default */
    int width;              /* the section's capture width (0 = the render size) */
    int height;             /* the section's capture height */
} ViewerConfig;

/* Set when the run asked for the viewer (`--viewer` / `--runtime <section>`). */
int viewer_requested(void);

/* The resolved configuration (valid once viewer_requested() is true): the
 * igi1vm.ini section resolved by runtime_cli_apply_section plus the CLI's
 * --frames and --capture. */
const ViewerConfig *viewer_config(void);

/* The view a section kind picks (the presentation selector): `model`, `hud`,
 * `human`, `sound`, `status`, `script`, `game`; anything else is the model
 * view.  The name is what the run logs. */
ViewerPresentation viewer_presentation_for_kind(const char *kind);
const char *viewer_presentation_name(ViewerPresentation presentation);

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
void viewer_hud_start(void);                /* once, before the first frame of a hud section */
void viewer_hud_frame(void);                /* once per frame of a hud section */

#endif
