/* Reversed Mods - modular sandbox: load a real level with only the game
 * modules the ini asks for.
 *
 * The sandbox is a set of gates the recovered C11 bodies read, one per game
 * module.  With [sandbox] enabled = false (the default) every gate reads 1 and
 * the game takes the stock path; with the sandbox on, a gate reads its
 * [modules] toggle, so a level boots with only the switched-on subsystems
 * updating.  The level itself is the retail one - the same data and the same
 * scripts - so the script VM and the task system always run unless the
 * `script` module is switched off too.
 *
 * The scene knobs in [sandbox] are the same mechanism for the things that are
 * not a gameplay module: whether the 3D scene is drawn, whether models and
 * geometry load, whether the player's input reaches the game, and whether the
 * game clock advances.
 */
#ifndef IGI_TOOLKIT_SANDBOX_H
#define IGI_TOOLKIT_SANDBOX_H

#include <stddef.h>
#include <stdint.h>

/* Game modules, in the order the [modules] section lists them.  Mirrored by the
 * IGI_SANDBOX_MODULE_* enum in src/igi.h (static-asserted in toolkit_sandbox.c
 * so the two cannot drift). */
enum {
    TOOLKIT_SANDBOX_HUMAN = 0,   /* the human player's per-frame update */
    TOOLKIT_SANDBOX_WEAPONS,     /* weapon input, gun tasks, firing and reloading */
    TOOLKIT_SANDBOX_AMMO,        /* the ammo pool and the ammo pickups */
    TOOLKIT_SANDBOX_AI,          /* soldiers: their run handler and AI think */
    TOOLKIT_SANDBOX_VEHICLES,    /* cars, helicopters, planes, trains, rotors, wheels */
    TOOLKIT_SANDBOX_WORLD,       /* world objects: sectors, magic objects, doors, switches */
    TOOLKIT_SANDBOX_SCRIPT,      /* the level script task and the script VM */
    TOOLKIT_SANDBOX_CAMERA,      /* the player camera, camera control and the security cameras */
    TOOLKIT_SANDBOX_HUD,         /* the status message screen */
    TOOLKIT_SANDBOX_MODULE_COUNT
};

/* The non-gameplay scene knobs ([sandbox] render, models, input, time). */
enum {
    TOOLKIT_SANDBOX_SCENE_RENDER = 0,  /* draw the 3D scene */
    TOOLKIT_SANDBOX_SCENE_MODELS,      /* load models, buildings and geometry */
    TOOLKIT_SANDBOX_SCENE_INPUT,       /* deliver the player's input */
    TOOLKIT_SANDBOX_SCENE_TIME,        /* advance the game clock */
    TOOLKIT_SANDBOX_SCENE_COUNT
};

/* 1 when the sandbox is on: [toolkit] enabled and [sandbox] enabled. */
int toolkit_sandbox_enabled(void);

/* The gates the recovered bodies read.  Both return 1 when the sandbox is off
 * (the stock path) or the switch is on, 0 when the sandbox switched it off. */
int toolkit_sandbox_module_enabled(int module_index);
int toolkit_sandbox_scene_enabled(int scene_index);

/* Names for the log, the status line and the documentation (config.c owns the
 * name tables, so the ini parser and the sandbox report the same words). */
const char *rt_sandbox_module_name(int module_index);
const char *rt_sandbox_scene_name(int scene_index);
/* The recovered natives a switch gates, as one comma-separated string. */
const char *toolkit_sandbox_module_natives(int module_index);
const char *toolkit_sandbox_scene_natives(int scene_index);

/* The resolved table as one line: "L3 script hud" style, for the HUD status
 * message.  Returns 0 when the text did not fit. */
int toolkit_sandbox_state_text(char *buffer, size_t size);

/* Startup hook (runtime/src/main.c): log the resolved table so a run shows the
 * switches it was configured with. */
void toolkit_sandbox_init(void);
/* Frame-boundary tick: reports the level the sandbox started and keeps the
 * status line in front of the player when [sandbox] status is on. */
void toolkit_sandbox_tick(void);
/* Drop the per-run counters ([modules] toggles are configuration, not state). */
void toolkit_sandbox_reset(void);

#endif
