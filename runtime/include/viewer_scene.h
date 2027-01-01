/* Game Runtime viewer scene: world, camera, viewport, clear colour and light.
 *
 * `ViewportQTask_DrawHandler` draws nothing without a scene: the game's own
 * level start builds one with `World_New` (the terrain/world container),
 * `Camera_Init` + `Camera_Set` (the camera record the viewport's draw handler
 * reads), `Viewport_New` (the render target the draw handler renders through)
 * and `TerraDrawTask_New` (the terrain draw task that draws the world into the
 * viewport). This module builds that chain for the viewer and owns the three
 * presentation values that make a lone model readable instead of a black frame:
 *
 *   - the camera, framed automatically from the model's own bound (or placed
 *     explicitly with `camera_pos` / `camera_target`),
 *   - the clear colour (`Display_SetClearColor`; `Game_SetDisplayMode` leaves
 *     its pinkish default in place),
 *   - one directional light (`Light_Add`, applied to Direct3D by the engine's
 *     own lit render state, `Direct3DRender_SetLitState`).
 *
 * The camera values are exposed in the `[viewer]` ini block:
 *
 *   camera_pos    = X Y Z      eye position, world coordinates
 *   camera_target = X Y Z      look-at point, world coordinates
 *   auto_frame    = 1|0        frame the model by its bound (default 1; when off
 *                              `camera_pos` and `camera_target` are used as given)
 *   camera_fov    = degrees    vertical field of view (default 45; the engine's
 *                              field-of-view tangent is tan(camera_fov / 2)).
 *                              With auto_frame on, the field of view is widened
 *                              as far as the model needs to fill the frame; a
 *                              wider configured value is kept.
 *   clear_color   = R G B      background, 0..255 per channel
 *   light_dir     = X Y Z      direction from the scene towards the light
 *   light_color   = R G B      light colour, 0..255 per channel
 *   light         = 1|0        add the directional light (default 1)
 *
 * The free camera (viewer_camera.c) reads its own keys out of the game's
 * `config.qvm`; these keys only tune what it does with them:
 *
 *   input         = 1|0        move the camera from the player's input (default 1;
 *                              0 keeps the camera where the scene placed it)
 *   move_speed    = N          world units per frame (default: 2% of the model radius)
 *   turn_speed    = N          radians per unit of normalised mouse delta (default 2)
 *   fast_scale    = N          move multiplier while the run key is held (default 4)
 *   zoom_step     = N          field-of-view tangent divisor per zoom notch (default 1.25)
 */
#ifndef IGI_VIEWER_SCENE_H
#define IGI_VIEWER_SCENE_H

#include <stdint.h>

typedef struct ViewerSceneConfig {
    float camera_pos[3];    /* eye position (world) */
    float camera_target[3]; /* look-at point (world) */
    float camera_fov;       /* vertical field of view, degrees */
    int auto_frame;         /* 1: frame the model by its bound; 0: use camera_pos/target */
    int clear_color[3];     /* background, 0..255 per channel */
    float light_dir[3];     /* from the scene towards the light (world) */
    int light_color[3];     /* light colour, 0..255 per channel */
    int light;              /* 1: add the directional light */
    int input;              /* 1: free camera reads the player's input */
    float move_speed;       /* world units per frame; 0: 2% of the model radius */
    float turn_speed;       /* radians per unit of normalised mouse delta */
    float fast_scale;       /* move multiplier while the run key is held */
    float zoom_step;        /* field-of-view tangent divisor per zoom notch */
} ViewerSceneConfig;

/* Built-in defaults (auto-frame on, 45 degree field of view, slate clear
 * colour, one directional light from above and in front of the camera). */
void viewer_scene_defaults(ViewerSceneConfig *config);

/* Apply the scene keys of the `[section]` block of `ini_path` on top of the
 * current configuration. Keys the section does not name keep their value; an
 * unreadable file or a missing section leaves the configuration unchanged. */
void viewer_scene_load_config(const char *ini_path, const char *section, ViewerSceneConfig *config);

/* Build the scene for the model loaded as `vir_model` (the VirModel pointer, 0
 * when no model is loaded). Runs the recovered chain
 *   World_New -> Camera_Init -> Camera_Set -> Viewport_New -> TerraDrawTask_New
 * and applies the clear colour and directional light. Returns 0 on success. */
int viewer_scene_init(const ViewerSceneConfig *config, uint32_t vir_model);

uint32_t viewer_scene_world(void);    /* Terrain/World the object is added to */
uint32_t viewer_scene_camera(void);   /* the camera record (guest address) */
uint32_t viewer_scene_viewport(void); /* the viewport task (guest address) */

/* The camera the viewport draws through: eye position, forward direction and
 * vertical field of view (degrees). */
void viewer_scene_camera_state(double eye[3], double forward[3], float *fov_degrees);

/* Move that camera to a new eye/forward/field of view and re-submit it to the
 * engine (`Camera_Set` for the current frame), so the next drawn frame looks
 * from the new pose. */
void viewer_scene_camera_move(const double eye[3], const double forward[3], float fov_degrees);

/* The model's bounding radius the scene framed (1.0 when there is no model). */
float viewer_scene_model_bound(void);

/* Draw one frame through the viewport: Display_NextFrame, the viewport's own
 * draw handler (ViewportQTask_DrawHandler) and Display_EndFrame. */
void viewer_scene_frame(void);

#endif
