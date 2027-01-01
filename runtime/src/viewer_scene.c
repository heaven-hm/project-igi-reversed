/* Game Runtime viewer scene: world, camera, viewport, clear colour and light.
 *
 * A model is only drawn when the viewport's own draw handler runs inside a
 * scene. The game's level start assembles it the same way the model view box
 * (`ModelViewBox_Create`, 0x00422C90) does:
 *
 *   World_New(0x1000)          the world container (terrain cubes + dynamic list)
 *   Camera_Init + Camera_Set   the camera record the draw handler reads
 *   Viewport_New(...)          the render target (a `ViewportQTask` task)
 *   TerraDrawTask_New(...)     the terrain draw task bound to that viewport
 *
 * `ViewportQTask_DrawHandler` copies the camera record into the transform
 * context (ten words of axes from +0, six words of eye position from +0x28, the
 * field-of-view tangent from +0x40). The eye is stored as three doubles because
 * the engine renders camera-relative (it subtracts the eye from world
 * coordinates in double precision), and the axis block is stored transposed:
 * after the engine's own transpose in `TransContext_Create` and
 * `Direct3D_MakeMatrix`, the Direct3D view matrix is the block read row-major,
 * so the columns of the block are the view basis (right, up, forward).
 *
 * The camera can frame the model automatically: the bound is the model's own
 * radius (the value `VirModel_GetRadius` returns, the float at the mesh header
 * +0x78 of the first LOD), placed on the -Y side with a 20 degree elevation,
 * at the distance where a sphere of that radius fills the field of view.
 *
 * Two presentation values finish the scene: the clear colour the display clears
 * to (`Display_SetClearColor`, which `Game_SetDisplayMode` leaves at the game's
 * pinkish default) and one directional light (`Light_Add`; the engine's lit
 * render state `Direct3DRender_SetLitState` feeds every added light to the
 * device, and a scene without one renders a model black).
 *
 * Everything here is the recovered US retail code driven through guest calls;
 * the addresses are the US retail v1.0 addresses (IGI.EXE SHA-256
 * dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01).
 */
#include "viewer_scene.h"
#include "runtime.h"
#include "recomp.h"
#include "native.h"
#include "../../src/igi.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Recovered US retail entry points the scene drives. */
#define ADDR_WORLD_NEW            0x004C5B20u /* World_New(int) */
#define ADDR_CAMERA_INIT          0x004D9950u /* Camera_Init(Camera *) */
#define ADDR_CAMERA_SET           0x004D9870u /* Camera_Set(cam, pos, axes, fov, aspect, priority, frame, ...) */
#define ADDR_VIEWPORT_NEW         0x004E8110u /* Viewport_New(parent, x, y, w, h, world, camera, ..., fovScale) */
#define ADDR_TERRA_DRAW_TASK_NEW  0x004E8370u /* TerraDrawTask_New(viewport, world) */
#define ADDR_VIEWPORT_DRAW        0x004E7E30u /* ViewportQTask_DrawHandler(viewport) */
#define ADDR_VIEWPORT_SET_DRAW_WORLD 0x004E8250u /* Viewport_SetDrawWorld(viewport, enabled) */
#define ADDR_VIEWPORT_SET_FOG     0x004E8270u /* Viewport_SetFog(viewport, enabled) */
#define ADDR_DISPLAY_NEXT_FRAME   0x00491D00u /* Display_NextFrame(void) */
#define ADDR_DISPLAY_END_FRAME    0x00491D20u /* Display_EndFrame(void) */
#define ADDR_DISPLAY_SET_CLEAR    0x00491E70u /* Display_SetClearColor(r, g, b) */
#define ADDR_SCREEN_GET_FRAME     0x004E75A0u /* Screen_GetFrame(void) */
#define ADDR_LIGHT_ADD            0x004DAA60u /* Light_Add(dir, color, attenuation, kind, enabled) */

/* The renderer's ambient colour (the model view box sets 0.5 grey before it
 * draws; the light callback reads these three globals for every draw). */
#define ADDR_AMBIENT_RED          0x00B818ACu
#define ADDR_AMBIENT_GREEN        0x00B818B0u
#define ADDR_AMBIENT_BLUE         0x00B818B4u
#define VIEWER_AMBIENT            0.5f

/* The world's terrain pool needs a guest scratch pointer; the model view box
 * passes 0x1000, the level start 0xdc4/0xdac sized values. 0x1000 is the model
 * viewer's own choice. */
#define VIEWER_WORLD_POOL 0x1000u

/* Camera record (`Camera`, 0x54 bytes as the viewport reads it). */
#define CAMERA_RECORD_BYTES 0x60u
#define CAMERA_AXES         0x00u /* ten floats: view basis (right/up/forward columns) + pad */
#define CAMERA_EYE          0x28u /* three doubles: eye position */
#define CAMERA_FOV          0x40u /* field-of-view tangent */
#define CAMERA_ASPECT       0x44u
#define CAMERA_PRIORITY     0x48u
#define CAMERA_FRAME        0x4Cu
#define CAMERA_COUNT        0x50u

/* The camera priority the game's model view box and cameras submit with. */
#define VIEWER_CAMERA_PRIORITY 300.0

/* The directional light kind the engine's lit state builds (D3DLIGHT_DIRECTIONAL). */
#define LIGHT_KIND_DIRECTIONAL 3

/* Auto-framing: the eye is 1.04 model radii from the model centre and the
 * vertical field of view is widened so a sphere of that radius fills 90% of
 * the frame height. Two engine constraints fix the distance: closer than the
 * radius and the eye is inside the model (and the near plane clips it), and
 * farther than about one radius the renderer's object exclusion drops the
 * model (measured: a radius-1452 model is drawn at 1600 but not at 1650, a
 * radius-1212 model at 1300 but not at 1400). The eye sits 20 degrees above
 * the horizon on the -Y side so the model is seen from the front-above, as the
 * game's own model view box does. */
#define VIEWER_FRAME_DISTANCE_SCALE 1.04
#define VIEWER_FRAME_FILL 0.9
#define VIEWER_FRAME_ELEVATION_DEG 20.0
/* The renderer drops a model whose eye distance is past its own draw distance:
 * a level mesh of radius 8453 (210_01_1) draws at 6000 and is gone at 8000. */
#define VIEWER_FRAME_MAX_DISTANCE 5000.0

static uint32_t g_world;
static uint32_t g_camera;
static uint32_t g_viewport;

/* The live camera pose. `Camera_Set` copies the position and the axis block
 * out of guest buffers this module owns, so the buffers are kept beside the
 * values: a free-camera step rewrites them and re-submits for the next frame. */
static double g_camera_eye[3];
static double g_camera_forward[3];
static float g_camera_fov;
static uint32_t g_camera_position; /* guest buffer: three doubles */
static uint32_t g_camera_axes;     /* guest buffer: ten words */
static float g_model_radius = 1.0f;

static void viewer_scene_print(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}

static uint32_t viewer_scene_call(uint32_t address, uint32_t argument_count, const uint32_t *arguments)
{
    return igi_call_guest(address, argument_count, arguments);
}

static uint32_t viewer_scene_call1(uint32_t address, uint32_t argument)
{
    uint32_t arguments[1];
    arguments[0] = argument;
    return viewer_scene_call(address, 1u, arguments);
}

static uint32_t viewer_scene_call2(uint32_t address, uint32_t argument0, uint32_t argument1)
{
    uint32_t arguments[2];
    arguments[0] = argument0;
    arguments[1] = argument1;
    return viewer_scene_call(address, 2u, arguments);
}

/* ---- configuration ------------------------------------------------------ */

void viewer_scene_defaults(ViewerSceneConfig *config)
{
    if (!config)
        return;
    memset(config, 0, sizeof(*config));
    config->camera_target[0] = 0.0f;
    config->camera_target[1] = 0.0f;
    config->camera_target[2] = 0.0f;
    config->camera_pos[0] = 0.0f;
    config->camera_pos[1] = -4.0f;
    config->camera_pos[2] = 1.5f;
    config->camera_fov = 45.0f;
    config->auto_frame = 1;
    config->clear_color[0] = 48;
    config->clear_color[1] = 56;
    config->clear_color[2] = 72;
    /* From above, to the right and on the camera's side of the model: the
     * model view box looks along +Z, so a light on the -Z side lights the
     * faces the viewer sees. */
    config->light_dir[0] = 0.35f;
    config->light_dir[1] = 0.55f;
    config->light_dir[2] = -1.0f;
    config->light_color[0] = 255;
    config->light_color[1] = 255;
    config->light_color[2] = 255;
    config->light = 1;
    config->input = 1;
    config->move_speed = 0.0f; /* 2% of the model radius, resolved at init */
    config->turn_speed = 2.0f;
    config->fast_scale = 4.0f;
    config->zoom_step = 1.25f;
}

static char *viewer_scene_trim(char *text)
{
    while (*text && isspace((unsigned char)*text))
        text++;
    char *end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1]))
        *--end = '\0';
    return text;
}

static int viewer_scene_parse_floats(const char *value, float *out, int count)
{
    int parsed = 0;
    const char *cursor = value;
    while (parsed < count) {
        char *end = NULL;
        double number = strtod(cursor, &end);
        if (end == cursor)
            return parsed;
        out[parsed++] = (float)number;
        cursor = end;
    }
    return parsed;
}

static int viewer_scene_parse_ints(const char *value, int *out, int count)
{
    int parsed = 0;
    const char *cursor = value;
    while (parsed < count) {
        char *end = NULL;
        long number = strtol(cursor, &end, 10);
        if (end == cursor)
            return parsed;
        out[parsed++] = (int)number;
        cursor = end;
    }
    return parsed;
}

void viewer_scene_load_config(const char *ini_path, const char *section, ViewerSceneConfig *config)
{
    if (!config || !ini_path || !*ini_path)
        return;
    FILE *file = fopen(ini_path, "rb");
    if (!file)
        return;
    const char *wanted = (section && *section) ? section : "viewer";
    int in_section = 0;
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        char *text = viewer_scene_trim(line);
        if (!*text || *text == ';' || *text == '#')
            continue;
        if (*text == '[') {
            char *close = strchr(text, ']');
            if (close)
                *close = '\0';
            in_section = strcmp(viewer_scene_trim(text + 1), wanted) == 0;
            continue;
        }
        if (!in_section)
            continue;
        char *equals = strchr(text, '=');
        if (!equals)
            continue;
        *equals = '\0';
        char *key = viewer_scene_trim(text);
        char *value = viewer_scene_trim(equals + 1);
        for (char *cursor = value; *cursor; cursor++) {
            if (*cursor == ';' || *cursor == '#') {
                *cursor = '\0';
                break;
            }
        }
        value = viewer_scene_trim(value);
        size_t length = strlen(value);
        if (length >= 2 && ((value[0] == '"' && value[length - 1] == '"') ||
                            (value[0] == '\'' && value[length - 1] == '\''))) {
            value[length - 1] = '\0';
            value++;
        }
        if (strcmp(key, "camera_pos") == 0) {
            viewer_scene_parse_floats(value, config->camera_pos, 3);
        } else if (strcmp(key, "camera_target") == 0) {
            viewer_scene_parse_floats(value, config->camera_target, 3);
        } else if (strcmp(key, "camera_fov") == 0) {
            float fov = 0.0f;
            if (viewer_scene_parse_floats(value, &fov, 1) == 1 && fov > 0.0f)
                config->camera_fov = fov;
        } else if (strcmp(key, "auto_frame") == 0) {
            config->auto_frame = atoi(value) != 0;
        } else if (strcmp(key, "clear_color") == 0) {
            viewer_scene_parse_ints(value, config->clear_color, 3);
        } else if (strcmp(key, "light_dir") == 0) {
            viewer_scene_parse_floats(value, config->light_dir, 3);
        } else if (strcmp(key, "light_color") == 0) {
            viewer_scene_parse_ints(value, config->light_color, 3);
        } else if (strcmp(key, "light") == 0) {
            config->light = atoi(value) != 0;
        } else if (strcmp(key, "input") == 0) {
            config->input = atoi(value) != 0;
        } else if (strcmp(key, "move_speed") == 0) {
            float speed = 0.0f;
            if (viewer_scene_parse_floats(value, &speed, 1) == 1 && speed >= 0.0f)
                config->move_speed = speed;
        } else if (strcmp(key, "turn_speed") == 0) {
            float speed = 0.0f;
            if (viewer_scene_parse_floats(value, &speed, 1) == 1 && speed > 0.0f)
                config->turn_speed = speed;
        } else if (strcmp(key, "fast_scale") == 0) {
            float scale = 0.0f;
            if (viewer_scene_parse_floats(value, &scale, 1) == 1 && scale > 0.0f)
                config->fast_scale = scale;
        } else if (strcmp(key, "zoom_step") == 0) {
            float step = 0.0f;
            if (viewer_scene_parse_floats(value, &step, 1) == 1 && step > 1.0f)
                config->zoom_step = step;
        }
    }
    fclose(file);
}

/* ---- model bound -------------------------------------------------------- */

/* The model's own bounding radius: the value `VirModel_GetRadius` reads out of
 * the first LOD's mesh header. It is read here instead of calling that function
 * because the recovered signature returns a long double on the x87 stack, which
 * a guest call through the integer register file cannot return. */
static float viewer_scene_model_radius(uint32_t vir_model)
{
    if (vir_model == 0u)
        return 1.0f;
    uint32_t lod = RD32(vir_model);
    if (lod == 0u)
        return 1.0f;
    uint32_t mesh = RD32(lod + 0x0Cu);
    if (mesh == 0u)
        return 1.0f;
    uint32_t header = RD32(mesh + 0x0Cu);
    if (header == 0u)
        return 1.0f;
    float radius = (float)RDF32(header + 0x78u);
    if (!(radius > 0.0f) || !(radius < 1.0e6f))
        return 1.0f;
    return radius;
}

/* ---- camera ------------------------------------------------------------- */

/* Fills the ten-word axis block the viewport reads. The block is the transpose
 * of the view basis: its columns are right, up and forward (see the header
 * comment), which the engine's two transposes turn back into the Direct3D view
 * matrix rows. */
static void viewer_scene_write_axes(uint32_t record, const double forward[3])
{
    /* The game's model view box looks along +Z with +Y up (identity camera
     * axes); models are modelled in that frame, so the right vector comes from
     * the +Y up axis. */
    const double world_up[3] = { 0.0, 1.0, 0.0 };
    double right[3];
    double up[3];

    /* right = cross(world_up, forward) */
    right[0] = world_up[1] * forward[2] - world_up[2] * forward[1];
    right[1] = world_up[2] * forward[0] - world_up[0] * forward[2];
    right[2] = world_up[0] * forward[1] - world_up[1] * forward[0];
    double right_length = sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
    if (right_length < 1.0e-6) {
        /* Looking straight along the up axis: fall back to +Z as the reference
         * for the right vector instead. */
        right[0] = -forward[1];
        right[1] = forward[0];
        right[2] = 0.0;
        right_length = sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
    }
    right[0] /= right_length;
    right[1] /= right_length;
    right[2] /= right_length;

    /* up = cross(forward, right) */
    up[0] = forward[1] * right[2] - forward[2] * right[1];
    up[1] = forward[2] * right[0] - forward[0] * right[2];
    up[2] = forward[0] * right[1] - forward[1] * right[0];

    WRF32(record + CAMERA_AXES + 0u, right[0]);
    WRF32(record + CAMERA_AXES + 4u, up[0]);
    WRF32(record + CAMERA_AXES + 8u, forward[0]);
    WRF32(record + CAMERA_AXES + 12u, right[1]);
    WRF32(record + CAMERA_AXES + 16u, up[1]);
    WRF32(record + CAMERA_AXES + 20u, forward[1]);
    WRF32(record + CAMERA_AXES + 24u, right[2]);
    WRF32(record + CAMERA_AXES + 28u, up[2]);
    WRF32(record + CAMERA_AXES + 32u, forward[2]);
    WRF32(record + CAMERA_AXES + 36u, 0u);
}

/* Copies the live camera pose into the guest transform buffers and submits it
 * to the engine for the current frame (`Camera_Set` resets the record's
 * priority every new frame, so a frame that submits again with the same
 * priority replaces the pose the viewport draws through). */
static void viewer_scene_submit_camera(void)
{
    WRF64(g_camera_position + 0u, g_camera_eye[0]);
    WRF64(g_camera_position + 8u, g_camera_eye[1]);
    WRF64(g_camera_position + 16u, g_camera_eye[2]);
    viewer_scene_write_axes(g_camera_axes, g_camera_forward);
    WR32(g_camera_axes + 36u, 0u);

    const float fov_tangent = (float)tan((double)g_camera_fov * 0.5 * 3.14159265358979323846 / 180.0);

    const int frame = (int)viewer_scene_call(ADDR_SCREEN_GET_FRAME, 0u, NULL);
    uint32_t set_arguments[11];
    set_arguments[0] = g_camera;      /* cam */
    set_arguments[1] = g_camera_position; /* position (three doubles) */
    set_arguments[2] = g_camera_axes;     /* axes (ten words) */
    memcpy(&set_arguments[3], &fov_tangent, 4u);
    set_arguments[4] = 0x3F800000u;   /* aspect 1.0 */
    /* the double priority occupies two words in the cdecl frame */
    uint64_t priority_bits = 0;
    memcpy(&priority_bits, &(double){ VIEWER_CAMERA_PRIORITY }, sizeof(priority_bits));
    set_arguments[5] = (uint32_t)(priority_bits & 0xFFFFFFFFull);
    set_arguments[6] = (uint32_t)(priority_bits >> 32);
    set_arguments[7] = (uint32_t)frame;
    set_arguments[8] = 0u;            /* owner */
    set_arguments[9] = 0u;
    set_arguments[10] = 0u;
    (void)viewer_scene_call(ADDR_CAMERA_SET, 11u, set_arguments);
}

static uint32_t viewer_scene_place_camera(const ViewerSceneConfig *config, uint32_t vir_model)
{
    uint32_t camera = heap_alloc(CAMERA_RECORD_BYTES);
    if (camera == 0u)
        return 0u;
    for (uint32_t offset = 0; offset < CAMERA_RECORD_BYTES; offset += 4u)
        WR32(camera + offset, 0u);
    (void)viewer_scene_call1(ADDR_CAMERA_INIT, camera);

    double target[3] = { config->camera_target[0], config->camera_target[1], config->camera_target[2] };
    double eye[3] = { config->camera_pos[0], config->camera_pos[1], config->camera_pos[2] };
    float radius = viewer_scene_model_radius(vir_model);
    float fov = config->camera_fov;
    if (fov < 5.0f)
        fov = 5.0f;
    if (fov > 150.0f)
        fov = 150.0f;

    if (config->auto_frame) {
        double distance = (double)radius * VIEWER_FRAME_DISTANCE_SCALE;
        if (distance > VIEWER_FRAME_MAX_DISTANCE)
            distance = VIEWER_FRAME_MAX_DISTANCE;
        const double elevation = VIEWER_FRAME_ELEVATION_DEG * 3.14159265358979323846 / 180.0;
        target[0] = config->camera_target[0];
        target[1] = config->camera_target[1];
        target[2] = config->camera_target[2];
        eye[0] = target[0];
        eye[1] = target[1] + distance * sin(elevation);
        eye[2] = target[2] - distance * cos(elevation);
        /* Widen the configured field of view only as far as the model needs to
         * fill the frame; a wider configured value is kept. */
        double fit_tangent = (double)radius / (distance * VIEWER_FRAME_FILL);
        float fit_fov = (float)(2.0 * atan(fit_tangent) * 180.0 / 3.14159265358979323846);
        if (fit_fov > fov)
            fov = fit_fov > 150.0f ? 150.0f : fit_fov;
    }

    double forward[3] = { target[0] - eye[0], target[1] - eye[1], target[2] - eye[2] };
    double forward_length = sqrt(forward[0] * forward[0] + forward[1] * forward[1] + forward[2] * forward[2]);
    if (forward_length < 1.0e-6) {
        forward[0] = 0.0;
        forward[1] = 1.0;
        forward[2] = 0.0;
        forward_length = 1.0;
    }
    forward[0] /= forward_length;
    forward[1] /= forward_length;
    forward[2] /= forward_length;

    g_camera_position = heap_alloc(24u);
    g_camera_axes = heap_alloc(40u);
    if (g_camera_position == 0u || g_camera_axes == 0u) {
        viewer_scene_print("viewer: scene: cannot allocate the camera transform buffers");
        return 0u;
    }
    memcpy(g_camera_eye, eye, sizeof(g_camera_eye));
    memcpy(g_camera_forward, forward, sizeof(g_camera_forward));
    g_camera_fov = fov;
    g_camera = camera;
    viewer_scene_submit_camera();

    viewer_scene_print("viewer: camera eye (%.2f %.2f %.2f) target (%.2f %.2f %.2f) fov %.1f deg%s",
                       eye[0], eye[1], eye[2], target[0], target[1], target[2], fov,
                       config->auto_frame ? " auto-framed" : " manual");
    if (config->auto_frame)
        viewer_scene_print("viewer: model bound radius %.2f, camera distance %.2f",
                           radius, forward_length);
    return camera;
}

/* ---- scene -------------------------------------------------------------- */

int viewer_scene_init(const ViewerSceneConfig *config, uint32_t vir_model)
{
    ViewerSceneConfig fallback;
    if (!config) {
        viewer_scene_defaults(&fallback);
        config = &fallback;
    }

    g_model_radius = viewer_scene_model_radius(vir_model);

    g_world = viewer_scene_call1(ADDR_WORLD_NEW, VIEWER_WORLD_POOL);
    if (g_world == 0u) {
        viewer_scene_print("viewer: scene: World_New failed");
        return -1;
    }

    g_camera = viewer_scene_place_camera(config, vir_model);
    if (g_camera == 0u) {
        viewer_scene_print("viewer: scene: camera setup failed");
        return -1;
    }

    uint32_t viewport_arguments[12];
    viewport_arguments[0] = 0u;          /* parent task */
    viewport_arguments[1] = 0u;          /* x */
    viewport_arguments[2] = 0u;          /* y */
    viewport_arguments[3] = 0x3F800000u; /* width 1.0 of the display */
    viewport_arguments[4] = 0x3F800000u; /* height 1.0 of the display */
    viewport_arguments[5] = g_world;
    viewport_arguments[6] = g_camera;
    viewport_arguments[7] = 0u;
    viewport_arguments[8] = 0u;
    viewport_arguments[9] = 0u;
    viewport_arguments[10] = 0u;
    viewport_arguments[11] = 0x3F800000u; /* field-of-view scale 1.0 */
    g_viewport = viewer_scene_call(ADDR_VIEWPORT_NEW, 12u, viewport_arguments);
    if (g_viewport == 0u) {
        viewer_scene_print("viewer: scene: Viewport_New failed");
        return -1;
    }

    (void)viewer_scene_call2(ADDR_TERRA_DRAW_TASK_NEW, g_viewport, g_world);
    /* The model view box turns the world draw off: there is no level terrain,
     * only the model in the viewport. Fog is the level's (its start and end
     * distances are zero here, which the renderer would paint black). */
    (void)viewer_scene_call2(ADDR_VIEWPORT_SET_DRAW_WORLD, g_viewport, 0u);
    (void)viewer_scene_call2(ADDR_VIEWPORT_SET_FOG, g_viewport, 0u);
    WRF32(ADDR_AMBIENT_RED, VIEWER_AMBIENT);
    WRF32(ADDR_AMBIENT_GREEN, VIEWER_AMBIENT);
    WRF32(ADDR_AMBIENT_BLUE, VIEWER_AMBIENT);

    uint32_t clear_arguments[3];
    clear_arguments[0] = (uint32_t)config->clear_color[0] & 0xFFu;
    clear_arguments[1] = (uint32_t)config->clear_color[1] & 0xFFu;
    clear_arguments[2] = (uint32_t)config->clear_color[2] & 0xFFu;
    (void)viewer_scene_call(ADDR_DISPLAY_SET_CLEAR, 3u, clear_arguments);

    if (config->light) {
        double direction[3] = { config->light_dir[0], config->light_dir[1], config->light_dir[2] };
        double length = sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
        if (length < 1.0e-6) {
            direction[0] = 0.0;
            direction[1] = -0.55;
            direction[2] = 1.0;
            length = sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
        }
        uint32_t direction_address = heap_alloc(12u);
        uint32_t color_address = heap_alloc(12u);
        uint32_t attenuation_address = heap_alloc(12u);
        if (direction_address && color_address && attenuation_address) {
            WRF32(direction_address + 0u, direction[0] / length);
            WRF32(direction_address + 4u, direction[1] / length);
            WRF32(direction_address + 8u, direction[2] / length);
            WRF32(color_address + 0u, (double)config->light_color[0] / 255.0);
            WRF32(color_address + 4u, (double)config->light_color[1] / 255.0);
            WRF32(color_address + 8u, (double)config->light_color[2] / 255.0);
            /* constant attenuation 1, linear 0, quadratic 0: a directional light
             * does not attenuate, so the slot is inert. */
            WRF32(attenuation_address + 0u, 1.0);
            WRF32(attenuation_address + 4u, 0.0);
            WRF32(attenuation_address + 8u, 0.0);
            uint32_t light_arguments[5];
            light_arguments[0] = direction_address;
            light_arguments[1] = color_address;
            light_arguments[2] = attenuation_address;
            light_arguments[3] = (uint32_t)LIGHT_KIND_DIRECTIONAL;
            light_arguments[4] = 1u;
            (void)viewer_scene_call(ADDR_LIGHT_ADD, 5u, light_arguments);
        }
    }

    viewer_scene_print("viewer: scene world %08X camera %08X viewport %08X (clear %d %d %d, light %s)",
                       g_world, g_camera, g_viewport,
                       config->clear_color[0], config->clear_color[1], config->clear_color[2],
                       config->light ? "on" : "off");
    return 0;
}

uint32_t viewer_scene_world(void)
{
    return g_world;
}

uint32_t viewer_scene_camera(void)
{
    return g_camera;
}

uint32_t viewer_scene_viewport(void)
{
    return g_viewport;
}

void viewer_scene_camera_state(double eye[3], double forward[3], float *fov_degrees)
{
    if (eye)
        memcpy(eye, g_camera_eye, sizeof(g_camera_eye));
    if (forward)
        memcpy(forward, g_camera_forward, sizeof(g_camera_forward));
    if (fov_degrees)
        *fov_degrees = g_camera_fov;
}

void viewer_scene_camera_move(const double eye[3], const double forward[3], float fov_degrees)
{
    if (g_camera_position == 0u || g_camera_axes == 0u)
        return;
    memcpy(g_camera_eye, eye, sizeof(g_camera_eye));
    memcpy(g_camera_forward, forward, sizeof(g_camera_forward));
    g_camera_fov = fov_degrees;
    viewer_scene_submit_camera();
}

float viewer_scene_model_bound(void)
{
    return g_model_radius;
}

/* Viewer camera hook the free camera (viewer_camera.c) fills; a build without
 * it keeps the camera the scene placed. */
__attribute__((weak)) void viewer_camera_frame(void)
{
}

void viewer_scene_frame(void)
{
    if (g_viewport == 0u)
        return;
    viewer_camera_frame();
    (void)viewer_scene_call(ADDR_DISPLAY_NEXT_FRAME, 0u, NULL);
    (void)viewer_scene_call1(ADDR_VIEWPORT_DRAW, g_viewport);
    (void)viewer_scene_call(ADDR_DISPLAY_END_FRAME, 0u, NULL);
}
