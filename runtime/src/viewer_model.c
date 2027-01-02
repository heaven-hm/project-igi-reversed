/* Game viewer: load a named model with the game's own loader and draw it.
 *
 * The model goes through the same path a level uses: VirModel_Add registers the
 * name, ModelFile_Load reads its .mtp resources (textures, meshes, LODs,
 * collision meshes) and VirModel_Find returns the VirModel whose LODs the
 * renderer draws.  The scene it is drawn in (world, camera, viewport, terra
 * draw task, clear colour and light) belongs to viewer_scene.c; this module
 * carries the model itself: the loader calls and the RigidDynCubeObj that
 * holds the model in the world's dynamic list.
 */
#include "recomp.h"
#include "viewer.h"
#include "viewer_camera.h"
#include "viewer_scene.h"
#include "runtime.h"
#include "native.h"
#include "../../src/igi.h"
#include "../../src/us_guest_types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Recovered US retail addresses the model loader drives (IGI.EXE v1.0,
 * SHA-256 dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01). */
#define VIEWER_VIRMODEL_ADD       0x004CEBA0u  /* VirModel_Add(const char *) */
#define VIEWER_VIRMODEL_FIND      0x004CEC10u  /* VirModel_Find(const char *) */
#define VIEWER_MODELFILE_LOAD     0x004CEFA0u  /* ModelFile_Load(const char *) */
#define VIEWER_MODEL_LOD_FIND     0x004CEE30u  /* ModelLod_Find(const char *) */
#define VIEWER_RENDER_INIT_MODELS 0x0049C7D0u  /* Direct3DRender_InitModels(void) */
#define VIEWER_MODEL_SET_DIR      0x004CFBD0u  /* Model_SetDir(const char *) */
#define VIEWER_MODEL_SET_ANIM_DIR 0x004CFC00u  /* Model_SetAnimDir(const char *) */
#define VIEWER_RIGID_OBJ_GET_TYPE 0x004C48C0u  /* RigidDynCubeObj_GetType(void) */
#define VIEWER_RIGID_OBJ_INIT     0x004C5710u  /* RigidDynCubeObj_Init(world, object, model) */
#define VIEWER_DYNCUBE_LISTADD    0x004C6890u  /* DynCube_ListAdd(world, object, list) */
#define VIEWER_TASK_NEW           0x004012A0u  /* Task_New(parent, type, arg) */

static uint32_t viewer_object;

static uint32_t viewer_call1(uint32_t address, uint32_t a)
{
    uint32_t args[1];
    args[0] = a;
    return igi_call_guest(address, 1u, args);
}

static uint32_t viewer_call3(uint32_t address, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t args[3];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    return igi_call_guest(address, 3u, args);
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

    /* What the model holds that the renderer can draw: the first LOD's mesh
     * header format (0 and 3 are the rigid-mesh formats
     * Direct3DRender_DrawRigidMesh handles, 1 is a bone-skeleton mesh drawn by
     * Direct3DRender_DrawBoneMesh from a BoneDynCubeObj) and its face-group
     * count.  A model with neither has nothing to draw in this viewer. */
    const GuestVirModel *guest_model = (const GuestVirModel *)igi_ptr((uintptr_t)vir_model);
    const GuestModelLod *first_lod = guest_model->lods[0]
        ? (const GuestModelLod *)igi_ptr((uintptr_t)guest_model->lods[0]) : NULL;
    const GuestMesh *lod_mesh = first_lod && first_lod->mesh
        ? (const GuestMesh *)igi_ptr((uintptr_t)first_lod->mesh) : NULL;
    const GuestMeshHeader *mesh_header = lod_mesh && lod_mesh->header
        ? (const GuestMeshHeader *)igi_ptr((uintptr_t)lod_mesh->header) : NULL;
    const int mesh_format = mesh_header ? mesh_header->format : -1;
    const uint32_t face_groups = first_lod ? (uint32_t)first_lod->count : 0u;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model '%s' mesh format %d, %u face group(s)",
                   model_name, mesh_format, face_groups);
    if (face_groups == 0u) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: model '%s' has no face groups in this container; nothing to draw", model_name);
        return 0;
    }
    if (mesh_format != 0 && mesh_format != 3) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: model '%s' is a bone-skeleton mesh (format %d): the rigid path draws formats 0 and 3 only, not drawn",
                       model_name, mesh_format);
        return 0;
    }
    /* The renderer's model batches create each sub-mesh's vertex buffer here. */
    (void)igi_call_guest(VIEWER_RENDER_INIT_MODELS, 0u, NULL);

    ViewerSceneConfig scene_config;
    viewer_scene_defaults(&scene_config);
    viewer_scene_load_config(config->ini_path, config->section, &scene_config);
    if (viewer_scene_init(&scene_config, vir_model) != 0)
        return 0;
    const uint32_t world = viewer_scene_world();
    /* The section kind selects the camera: the model and script kinds look
     * through the free camera, the human kind through the player's 3PP/1PP
     * view (the player camera module is a separate wiring). */
    if (config->presentation->free_camera)
        (void)viewer_camera_init(&scene_config);

    /* The object that holds the model, in the world's dynamic list.  Its
     * position is zeroed the way the model view box does: the task allocator
     * does not clear it and the cull reads it as doubles. */
    const uint32_t object_type = igi_call_guest(VIEWER_RIGID_OBJ_GET_TYPE, 0u, NULL);
    const uint32_t object = viewer_call3(VIEWER_TASK_NEW, 0u, object_type, 0u);
    for (uint32_t word = 0; word < 6u; word++)
        WR32(object + 0x20u + word * 4u, 0u);
    (void)viewer_call3(VIEWER_RIGID_OBJ_INIT, world, object, vir_model);
    (void)viewer_call3(VIEWER_DYNCUBE_LISTADD, world, object, 1u);
    /* `RigidDynCubeObj_Init` marks the object as drawn through the viewport's
     * shared perspective (object+0xec = 1).  Its draw handler has a second
     * branch for object+0xec = 0 that selects the model-view projection for the
     * object instead; the shared view produces no pixels at all for several
     * mesh sets (108_04_1 swept from 0.3 to 8 model radii stays empty), and
     * the object's own projection draws them. */
    WR32(object + 0xecu, 0u);
    viewer_object = object;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: model object %08X (type %u) virmodel %08X",
                   viewer_object, object_type, vir_model);
    return 1;
}

void viewer_model_frame(void)
{
    if (viewer_object == 0u)
        return;
    viewer_scene_frame();
}
