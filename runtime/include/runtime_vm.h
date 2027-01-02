/*
 * project-igi-reversed — VM Runtime ini schema (igi1vm.ini).
 *
 * The VM Runtime is the runtime with its own job: a window, the display and
 * the game's own renderer, and one asset (a model, a sound, a material, a
 * status message).  It starts from the command line (`igi1vm start
 * game <name>` or `igi1 <game> --viewer <name>`) and from the GUI's
 * Runtime pane later, both through the same entry.
 *
 * The section named on the command line is read from igi1vm.ini, one block per
 * runtime:
 *
 *     [runtime]              ; igi1vm start game human
 *     active = human         ; default when no name is given
 *
 *     [human]                ; the runtime named "human"
 *     kind   = model         ; what the runtime shows: model | human | player |
 *                            ; hud | sound | script | status | game
 *                            ; (the presentation table is viewer_presentation.h)
 *     asset  = human         ; the asset's name
 *     capture = out.png      ; frame to save (--capture overrides)
 *     width  = 1280          ; capture size (0 = the game's render size)
 *     height = 960
 *     display = 640x480      ; display mode to run at (left out: the active
 *                            ; profile's resolution from the game's config)
 *     frames = 0             ; viewer frame budget (0 = the viewer's own default, 30;
 *                            ; --frames overrides); ignored when kind = game
 *     seconds = 0            ; viewer run time in seconds (0 = until closed);
 *                            ; ignored when kind = game
 *     shadow = shadow/       ; script shadow directory (relative to the game folder;
 *                            ; a [runtime] shadow = ... is the default for every block)
 *     mode   = game          ; VM Runtime mode: game (the real game's window) |
 *                            ; console (no UI window, logs only; the CLI default)
 *     level  = 3             ; kind = game: the mission the playable mode boots
 *     level = 3              ; kind = game: the mission the playable mode boots
 *
 * A playable section (kind = game) must not carry a frames/seconds budget: the
 * real game runs its own 30 fps loop until its window closes.  The reader drops
 * those two keys for that kind; an explicit --frames on the command line still
 * bounds a playable run (used by test runs and screenshots).
 *
 * The ini is a second file beside igi-mods.ini on purpose: igi-mods.ini is the
 * mods build's switches, igi1vm.ini is which runtime the CLI host opens.
 */
#ifndef RUNTIME_VM_H
#define RUNTIME_VM_H

#include <stddef.h>

#define RT_VM_NAME_MAX 64
#define RT_VM_KIND_MAX 32
#define RT_VM_ASSET_MAX 256
#define RT_VM_CAPTURE_MAX 512
#define RT_VM_SHADOW_MAX 1024
#define RT_VM_MAX_SECTIONS 32

/* One [<name>] block of igi1vm.ini. */
typedef struct RtVmSection {
    char name[RT_VM_NAME_MAX];
    char kind[RT_VM_KIND_MAX];       /* model | human | player | hud | sound | script | status | game */
    char asset[RT_VM_ASSET_MAX];
    char model_dir[RT_VM_CAPTURE_MAX];  /* the resource directory a model lives in */
    char model_file[RT_VM_ASSET_MAX];   /* the .mtp container that holds it */
    char capture[RT_VM_CAPTURE_MAX]; /* "" = no capture */
    char hud_weapon[RT_VM_ASSET_MAX]; /* [hud] weapon: game id or model key; "" = the file being run */
    int hud_ammo;                    /* [hud] ammo: rounds in the magazine (0 = the weapon's clipSize) */
    int hud_mag;                     /* [hud] mag: rounds in reserve */
    int hud_health;                  /* [hud] health percent; -1 = the game's full starting health */
    char human_view[16];             /* [human] view: first | third */
    int human_anim;                  /* [human] anim: the animation item the game plays */
    char shadow[RT_VM_SHADOW_MAX];   /* script shadow directory ("" = none) */
    char script[RT_VM_CAPTURE_MAX];  /* compiled script the viewer runs ("" = none) */
    int level;                       /* kind = game: the mission the playable mode boots (0 = none) */
    char mode[16];                   /* game | console: the windowed game or the headless console */
    int width;
    int height;
    int display_width;               /* display mode WxH the run uses (0 = the game's config) */
    int display_height;
    int frames;                      /* viewer frame budget (0 = default 30); 0 for kind = game */
    int seconds;                     /* viewer run-time budget (0 = until closed); 0 for kind = game */
} RtVmSection;

/* Read `ini_path` and resolve `section_name` (NULL or "" picks the [runtime]
 * block's `active` key).  Returns 0 on success, -1 with the message in
 * rt_vm_error(). */
int rt_vm_load_file(const char *ini_path, const char *section_name);

/* Read <game_dir>/igi1vm.ini and resolve `section_name`.  Returns 0 on success,
 * -1 with the message in rt_vm_error(). */
int rt_vm_load(const char *game_dir, const char *section_name);

/* Read every `[<name>]` block of `ini_path` into `sections` without selecting
 * one, and copy the [runtime] block's `active` name to `active_out`.  The
 * `[runtime]` block itself is not listed.  Returns the number of blocks, or -1
 * with the message in rt_vm_error(). */
int rt_vm_scan(const char *ini_path, RtVmSection *sections, int max_sections,
               char *active_out, size_t active_size);

/* Select a section that did not come from the ini (the viewer's direct
 * `--viewer <name>` form, where <name> also names the asset when igi1vm.ini
 * has no such block). */
void rt_vm_select(const char *name, const char *kind, const char *asset);

/* The resolved section, or NULL when no runtime was selected. */
const RtVmSection *rt_vm_section(void);

/* 1 when a runtime section was selected. */
int rt_vm_active(void);

/* 1 when the selected section was read from the ini file, 0 when it came from
 * the command line (rt_vm_select, the direct `--viewer <name>` form). */
int rt_vm_section_from_ini(void);

/* --capture <path>: override the section's own capture path. */
void rt_vm_set_capture(const char *path);

/* --frames <n>: override the section's own frame budget. */
void rt_vm_set_frames(int frames);

/* --script <path>: override the section's own script image. */
void rt_vm_set_script(const char *path);

/* --level <n>: override the playable section's mission number. */
void rt_vm_set_level(int level);

/* The ini file the last successful rt_vm_load_file read ("" when none). */
const char *rt_vm_ini_path(void);

/* Why the last rt_vm_load* or rt_vm_scan failed ("" when it succeeded). */
const char *rt_vm_error(void);

#endif
