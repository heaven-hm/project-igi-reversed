/* Game viewer: load a named model with the game's own loader and draw it.
 *
 * The model goes through the same path a level uses: VirModel_Add registers the
 * name, ModelFile_Load reads its .mtp resources (textures, meshes, LODs,
 * collision meshes) and VirModel_Find returns the VirModel whose LODs the
 * renderer draws.  The scene is the game's: a World (World_New), a Camera, a
 * Viewport (Viewport_New) carrying a TerraDraw task for the world, and a
 * RigidDynCubeObj holding the model in the world's dynamic list.  Each frame
 * runs the viewport's own draw handler (ViewportQTask_DrawHandler) and the
 * display's next/end frame pair.
 */
#include "recomp.h"
#include "viewer.h"
#include "runtime.h"
#include "native.h"
#include "../../src/igi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Recovered US retail addresses the model viewer drives (IGI.EXE v1.0,
 * SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01). */
#define VIEWER_VIRMODEL_ADD        0x004CEBA0u  /* VirModel_Add(const char *) */
#define VIEWER_VIRMODEL_FIND       0x004CEC10u  /* VirModel_Find(const char *) */
#define VIEWER_MODELFILE_LOAD      0x004CEFA0u  /* ModelFile_Load(const char *) */
#define VIEWER_MODEL_LOD_FIND     0x004CEE30u  /* ModelLod_Find(const char *) */
#define VIEWER_RENDER_INIT_MODELS  0x0049C7D0u  /* Direct3DRender_InitModels(void) */
#define VIEWER_MODEL_SET_DIR       0x004CFBD0u  /* Model_SetDir(const char *) */
#define VIEWER_MODEL_SET_ANIM_DIR  0x004CFC00u  /* Model_SetAnimDir(const char *) */
#define VIEWER_WORLD_NEW           0x004C5B20u  /* World_New(int) */
#define VIEWER_CAMERA_INIT         0x004D9950u  /* Camera_Init(Camera *) */
#define VIEWER_VIEWPORT_NEW        0x004E8110u  /* Viewport_New(...) */
#define VIEWER_TERRA_DRAW_TASK_NEW 0x004E8370u  /* TerraDrawTask_New(viewport, world) */
#define VIEWER_RIGID_OBJ_GET_TYPE  0x004C48C0u  /* RigidDynCubeObj_GetType(void) */
#define VIEWER_RIGID_OBJ_INIT      0x004C5710u  /* RigidDynCubeObj_Init(world, object, model) */
#define VIEWER_DYNCUBE_LISTADD     0x004C6890u  /* DynCube_ListAdd(world, object, list) */
#define VIEWER_TASK_NEW            0x004012A0u  /* Task_New(parent, type, arg) */
#define VIEWER_VIEWPORT_DRAW       0x004E7E30u  /* ViewportQTask_DrawHandler(viewport) */
#define VIEWER_VIEWPORT_SET_DRAW_WORLD 0x004E8250u /* Viewport_SetDrawWorld(viewport, int) */
#define VIEWER_VIEWPORT_SET_FOG    0x004E8270u  /* Viewport_SetFog(viewport, int) */
#define VIEWER_DISPLAY_END_FRAME   0x00491D20u  /* Display_EndFrame(void) */
#define VIEWER_DISPLAY_NEXT_FRAME  0x00491D00u  /* Display_NextFrame(void) */
#define VIEWER_SCREEN_GET_FRAME    0x004E75A0u  /* Screen_GetFrame(void) */

/* The camera record the viewport's draw handler reads (ViewportQTask_DrawHandler
 * copies ten words from +0 and six from +0x28 into the transform context). */
#define CAMERA_RECORD_WORDS 0x20u
#define CAMERA_AXES 0x00u        /* ten words: the view transform's 3x3 and a pad */
#define CAMERA_POSITION 0x28u    /* six words: the eye position and three pads */
#define CAMERA_FOV 0x40u         /* field-of-view tangent (tan 45deg = 1.0) */
#define CAMERA_ASPECT 0x44u
#define CAMERA_PRIORITY 0x48u
#define CAMERA_FRAME 0x4Cu
#define CAMERA_COUNT 0x50u

#define CAMERA_EYE_Z 3.0f        /* eye distance in front of the origin */

static uint32_t viewer_world;
static uint32_t viewer_camera;
static uint32_t viewer_object;
static uint32_t viewer_viewport;

static uint32_t viewer_call1(uint32_t address, uint32_t a)
{
    uint32_t args[1];
    args[0] = a;
    return igi_call_guest(address, 1u, args);
}

static uint32_t viewer_call2(uint32_t address, uint32_t a, uint32_t b)
{
    uint32_t args[2];
    args[0] = a;
    args[1] = b;
    return igi_call_guest(address, 2u, args);
}

static uint32_t viewer_call3(uint32_t address, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t args[3];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    return igi_call_guest(address, 3u, args);
}

/* Writes the camera the model view box uses: identity axes and the eye on
 * the z axis looking at the model on the origin, a 45 degree field of view at
 * aspect 1.  `eye_z` is the eye distance in world units. */
static void viewer_camera_setup(uint32_t camera, float eye_z)
{
    for (uint32_t word = 0; word < 10u; word++)
        WR32(camera + CAMERA_AXES + word * 4u, word == 0u || word == 4u || word == 8u ? 0x3F800000u : 0u);
    for (uint32_t word = 0; word < 6u; word++)
        WR32(camera + CAMERA_POSITION + word * 4u, 0u);
    double eye[3] = { 0.0, 0.0, (double)eye_z };
    for (uint32_t word = 0; word < 3u; word++) {
        uint64_t bits;
        memcpy(&bits, &eye[word], sizeof(bits));
        WR64(camera + CAMERA_POSITION + word * 8u, bits);
    }
    WR32(camera + CAMERA_FOV, 0x3F800000u);
    WR32(camera + CAMERA_ASPECT, 0x3F800000u);
    WR32(camera + CAMERA_PRIORITY, 0x43960000u);   /* 300.0 */
    WR32(camera + CAMERA_COUNT, 0u);
}

/* The radius VirModel_GetRadius reads: the model's first LOD handle at +0,
 * *lod+0xc -> record, record+0xc -> bounds, bounds+0x78 -> the float radius. */
static float viewer_model_radius(uint32_t vir_model)
{
    uint32_t lod = RD32(vir_model);
    if (lod == 0u)
        return 0.0f;
    uint32_t record = RD32(lod + 0x0Cu);
    if (record == 0u)
        return 0.0f;
    uint32_t bounds = RD32(record + 0x0Cu);
    if (bounds == 0u)
        return 0.0f;
    uint32_t bits = RD32(bounds + 0x78u);
    float radius;
    memcpy(&radius, &bits, sizeof(radius));
    return radius;
}

int viewer_model_init(const char *model_name)
{
    const ViewerConfig *config = viewer_config();
    const char *container = config->model_file && config->model_file[0]
                                ? config->model_file : "COMMON";
    const char *directory = config->model_dir && config->model_dir[0]
                                ? config->model_dir : "LOCAL:common/";
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model '%s' from '%s%s'", model_name, directory, container);
    (void)viewer_call1(VIEWER_MODEL_SET_DIR, scratch_strdup_permanent(directory));
    (void)viewer_call1(VIEWER_MODEL_SET_ANIM_DIR, scratch_strdup_permanent("LOCAL:common/"));

    /* Register the name, then load its .mtp container with the game's own
     * loader: ModelFile_Load binds the LODs of every registered VirModel
     * (VirModel_InitAllLods) to the models the container holds. */
    const uint32_t name = scratch_strdup_permanent(model_name);
    (void)viewer_call1(VIEWER_VIRMODEL_ADD, name);
    const uint32_t container_name = scratch_strdup_permanent(container);
    const uint32_t model_file = viewer_call1(VIEWER_MODELFILE_LOAD, container_name);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: ModelFile_Load('%s%s') -> %08X",
                   directory, container, model_file);
    if (model_file == 0u)
        return 0;
    const uint32_t vir_model = viewer_call1(VIEWER_VIRMODEL_FIND, name);
    const uint32_t model_lod = viewer_call1(VIEWER_MODEL_LOD_FIND, name);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: VirModel_Find('%s') -> %08X, ModelLod_Find -> %08X, lod count %u, first lod %08X",
                   model_name, vir_model, model_lod, (uint32_t)RD32(vir_model + 0x3Cu) & 0xFFFFu, RD32(vir_model));
    if (vir_model == 0u)
        return 0;
    /* The renderer's model batches create each sub-mesh's vertex buffer here. */
    (void)igi_call_guest(VIEWER_RENDER_INIT_MODELS, 0u, NULL);

    /* The ambient the model view box sets before drawing (0.5, 0.5, 0.5): the
     * light callback reads it as the ambient colour of every draw. */
    WR32(0x00B818ACu, 0x3F000000u);
    WR32(0x00B818B0u, 0x3F000000u);
    WR32(0x00B818B4u, 0x3F000000u);

    viewer_world = viewer_call1(VIEWER_WORLD_NEW, 0x1000u);
    viewer_camera = scratch_alloc_permanent(CAMERA_RECORD_WORDS * 4u, 16u);
    (void)viewer_call1(VIEWER_CAMERA_INIT, viewer_camera);
    /* The eye sits one model radius in front of the origin: closer is inside
     * the model, farther is past the model's detail distance and it is not
     * drawn at all. */
    const float radius = viewer_model_radius(vir_model);
    const float eye_z = radius > 0.0f ? -radius : -1000.0f;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model radius %g, camera at z %g", radius, eye_z);
    viewer_camera_setup(viewer_camera, eye_z);
    WR32(viewer_camera + CAMERA_FRAME, (uint32_t)igi_call_guest(VIEWER_SCREEN_GET_FRAME, 0u, NULL));

    /* Viewport: the whole display rectangle, the world and the camera. */
    uint32_t viewport_args[12];
    viewport_args[0] = 0u;                       /* parent task */
    viewport_args[1] = 0u;                       /* x */
    viewport_args[2] = 0u;                       /* y */
    viewport_args[3] = 0x3F800000u;              /* w = 1.0 */
    viewport_args[4] = 0x3F800000u;              /* h = 1.0 */
    viewport_args[5] = viewer_world;
    viewport_args[6] = viewer_camera;
    viewport_args[7] = 0u;
    viewport_args[8] = 0u;
    viewport_args[9] = 0u;
    viewport_args[10] = 0u;
    viewport_args[11] = 0x3F800000u;             /* field-of-view scale */
    viewer_viewport = igi_call_guest(VIEWER_VIEWPORT_NEW, 12u, viewport_args);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: world %08X camera %08X viewport %08X",
                   viewer_world, viewer_camera, viewer_viewport);
    if (viewer_viewport == 0u)
        return 0;

    (void)viewer_call2(VIEWER_TERRA_DRAW_TASK_NEW, viewer_viewport, viewer_world);
    /* The game's own model view box turns the world draw off: there is no level
     * terrain, only the model in the viewport. */
    (void)viewer_call2(VIEWER_VIEWPORT_SET_DRAW_WORLD, viewer_viewport, 0u);
    /* No level, no global light: the fog the level would supply has no range
     * (start and end zero, black), which would paint every draw black. */
    (void)viewer_call2(VIEWER_VIEWPORT_SET_FOG, viewer_viewport, 0u);

    /* The object that holds the model, in the world's dynamic list.  Its
     * position is zeroed the way the model view box does: the task allocator
     * does not clear it and the cull reads it as doubles. */
    const uint32_t object_type = igi_call_guest(VIEWER_RIGID_OBJ_GET_TYPE, 0u, NULL);
    const uint32_t object = viewer_call3(VIEWER_TASK_NEW, 0u, object_type, 0u);
    for (uint32_t word = 0; word < 6u; word++)
        WR32(object + 0x20u + word * 4u, 0u);
    (void)viewer_call3(VIEWER_RIGID_OBJ_INIT, viewer_world, object, vir_model);
    (void)viewer_call3(VIEWER_DYNCUBE_LISTADD, viewer_world, object, 1u);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model object %08X (type %u) virmodel %08X", object, object_type, vir_model);
    return 1;
}

void viewer_model_frame(void)
{
    if (viewer_viewport == 0u)
        return;
    (void)igi_call_guest(VIEWER_DISPLAY_NEXT_FRAME, 0u, NULL);
    (void)viewer_call1(VIEWER_VIEWPORT_DRAW, viewer_viewport);
    (void)igi_call_guest(VIEWER_DISPLAY_END_FRAME, 0u, NULL);
}
