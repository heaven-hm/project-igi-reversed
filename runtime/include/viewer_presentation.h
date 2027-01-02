/* VM Runtime viewer: the presentation a section's `kind` selects.
 *
 * igi1vm.ini names what a run presents with `kind`, and the kind alone decides
 * the presentation — never the keys a section happens to carry:
 *
 *   model          3D view of the asset with the free camera, no HUD
 *   human / player the player's 3PP/1PP view of the asset, no HUD
 *   hud            the HUD view (weapon, ammo, health), no 3D scene
 *   sound          the section's sound alone, no HUD
 *   script         the section's asset with its script run first, no HUD
 *   status / message the section's status message, no HUD
 *   game           playable mode: the real game runs
 *
 * `viewer_presentation_for_kind` is the one place the kind is mapped to what
 * the run shows.  `viewer.c` fills the run's configuration from the returned
 * flags, and every gate in the run (scene, HUD, sound, message, script,
 * playable) reads those flags, so a section cannot draw a HUD it did not
 * select.
 */
#ifndef IGI_VIEWER_PRESENTATION_H
#define IGI_VIEWER_PRESENTATION_H

/* The normalised kind, one per presentation (`human` and `player` are the same
 * selection, `status` and `message` are the same selection). */
typedef enum ViewerKind {
    VIEWER_KIND_MODEL,
    VIEWER_KIND_HUMAN,
    VIEWER_KIND_HUD,
    VIEWER_KIND_SOUND,
    VIEWER_KIND_SCRIPT,
    VIEWER_KIND_STATUS,
    VIEWER_KIND_GAME
} ViewerKind;

typedef struct ViewerPresentation {
    const char *kind;           /* the ini value this row matches ("human", ...) */
    ViewerKind selection;       /* the normalised kind */
    const char *label;          /* the view named in the log ("3D view", ...) */
    int shows_scene;            /* a 3D scene: world, viewport, model */
    int free_camera;            /* the free camera look (model view) */
    int player_view;            /* the player's 3PP/1PP camera (human view) */
    int shows_hud;              /* the game's HUD (weapon, ammo, health) */
    int shows_sound;            /* the section's sound */
    int shows_message;          /* the section's status message */
    int runs_script;            /* run the section's script image first */
    int playable;               /* playable mode: the game's own Game_Start runs */
} ViewerPresentation;

/* The presentation `kind` selects. An empty or unknown kind selects the model
 * presentation, the viewer's historical default. Never NULL. */
const ViewerPresentation *viewer_presentation_for_kind(const char *kind);

/* 1 when `kind` names a row of the table, 0 when it is empty or unknown (the
 * model fallback). The run logs a defaulted kind so a typo is visible at once. */
int viewer_presentation_known(const char *kind);

#endif
