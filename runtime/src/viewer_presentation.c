/* VM Runtime viewer: the section-kind presentation table.
 * See runtime/include/viewer_presentation.h for the contract. */
#include "viewer_presentation.h"

#include <string.h>

/* The presentation each sort of section selects. Order matters only for the
 * default at index 0: the model view is what a section without a kind (or
 * with an unknown one) presents. */
static const ViewerPresentation g_viewer_presentations[] = {
    { .kind = "model", .selection = VIEWER_KIND_MODEL, .label = "3D view",
      .shows_scene = 1, .free_camera = 1, .player_view = 0, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "human", .selection = VIEWER_KIND_HUMAN, .label = "3PP/1PP player view",
      .shows_scene = 1, .free_camera = 0, .player_view = 1, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "player", .selection = VIEWER_KIND_HUMAN, .label = "3PP/1PP player view",
      .shows_scene = 1, .free_camera = 0, .player_view = 1, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "hud", .selection = VIEWER_KIND_HUD, .label = "HUD view",
      .shows_scene = 0, .free_camera = 0, .player_view = 0, .shows_hud = 1,
      .shows_sound = 0, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "sound", .selection = VIEWER_KIND_SOUND, .label = "sound",
      .shows_scene = 0, .free_camera = 0, .player_view = 0, .shows_hud = 0,
      .shows_sound = 1, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "script", .selection = VIEWER_KIND_SCRIPT, .label = "asset with script",
      .shows_scene = 1, .free_camera = 1, .player_view = 0, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 0, .runs_script = 1, .playable = 0 },
    { .kind = "status", .selection = VIEWER_KIND_STATUS, .label = "status message",
      .shows_scene = 0, .free_camera = 0, .player_view = 0, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 1, .runs_script = 1, .playable = 0 },
    { .kind = "message", .selection = VIEWER_KIND_STATUS, .label = "status message",
      .shows_scene = 0, .free_camera = 0, .player_view = 0, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 1, .runs_script = 1, .playable = 0 },
    { .kind = "game", .selection = VIEWER_KIND_GAME, .label = "playable mode",
      .shows_scene = 0, .free_camera = 0, .player_view = 0, .shows_hud = 0,
      .shows_sound = 0, .shows_message = 0, .runs_script = 0, .playable = 1 },
};

#define VIEWER_PRESENTATION_COUNT \
    (sizeof(g_viewer_presentations) / sizeof(g_viewer_presentations[0]))

int viewer_presentation_known(const char *kind)
{
    if (!kind || !*kind)
        return 0;
    for (size_t index = 0; index < VIEWER_PRESENTATION_COUNT; index++)
        if (strcmp(g_viewer_presentations[index].kind, kind) == 0)
            return 1;
    return 0;
}

const ViewerPresentation *viewer_presentation_for_kind(const char *kind)
{
    if (kind && *kind) {
        for (size_t index = 0; index < VIEWER_PRESENTATION_COUNT; index++)
            if (strcmp(g_viewer_presentations[index].kind, kind) == 0)
                return &g_viewer_presentations[index];
    }
    return &g_viewer_presentations[0];
}
