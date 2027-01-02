/* Game Runtime viewer: the game's own human / player model (`kind = human`).
 *
 * A human section shows a character model the way the game draws one.  The
 * model is a skeleton (bone) mesh, and the object the game's `Human` task is
 * built on is a `BoneDynCubeObj`: the renderer skins the mesh with the
 * object's skeleton and the animation it carries.
 *
 *     [human]
 *     kind       = human
 *     asset      = 000_01_1           ; the model's name in the container
 *     model_dir  = LOCAL:MISSIONS/location0/LEVEL1/
 *     model_file = LEVEL1             ; its .mtp container
 *     view       = third              ; third | first
 *     anim       = 2                  ; the animation item (2 = standing)
 *
 * The game's own natives, in the order the game runs them:
 *
 *   Model_SetDir / Model_SetAnimDir / VirModel_Add / ModelFile_Load
 *                     the model loader: registers the name, reads the .mtp
 *                     container (meshes, textures, LODs) and the bone
 *                     animation .IFF files its BANM chunk names
 *   BoneDynCubeObj_Init / BoneDynCubeObj_SetModel
 *                     the object a human is built on: its BoneObj (skeleton +
 *                     animation tracks) at +0x68, the model at +0x74, its
 *                     world matrix at +0x78 and its bound radius at +0xa0
 *   Human_PlayAnim    plays the animation item the game starts a human with
 *                     (`HumanPlayer_CreateHandler` plays item 2)
 *   BoneObj_Update    poses the skeleton from the animation for the frame
 *   DynCube_ListAdd   puts the object in the world's dynamic list, so the
 *                     viewport's draw handler draws it: the BoneDynCubeObj
 *                     type's draw handler runs `Direct3DRender_DrawBoneMesh`
 *
 * The view is the game's own:
 *
 *   view = third      behind the body model: the object `HumanPlayer_CreateHandler`
 *                     builds (bone type 0) seen from the distance the game's
 *                     third-person camera keeps (`HumanCamera_ThirdPersonEnter`
 *                     sets `dist = 1024`, widened to fit the model's bound)
 *   view = first      the game's first-person view object
 *                     (`HumanView_AddToWorld`: model 005_01_1, bone type 5)
 *                     attached to the camera at the human's eyes — the eye
 *                     position `Human_GetEyePos` computes, the model's origin
 *                     plus its standing eye offset — looking along the facing
 *
 * The models are modelled +Z up and face +Y.
 *
 * Nothing here boots a level: the game's `Human` task would bring the HUD,
 * the weapon slots, the human camera and a `Game` object with it
 * (`Human_Open`, `HumanPlayer_CreateHandler`), so the viewer builds the same
 * object and drives the same animation and draw natives directly, as
 * `viewer_hud.c` does for the HUD.
 *
 * The addresses are the US retail v1.0 addresses (IGI.EXE SHA-256
 * dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01).
 */
#include "runtime.h"
#include "viewer.h"
#include "viewer_camera.h"
#include "viewer_scene.h"
#include "../../src/igi.h"
#include "../../src/us_guest_types.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The animation item the game starts a human with (HumanPlayer_CreateHandler
 * plays item 2 right after the object is created). */
#define HUMAN_DEFAULT_ANIM 2
/* The mission's animation container: the level start loads it before the
 * level's own container, and its BANM chunk names exactly the bone animation
 * files this install carries (the top-level COMMON container asks for every
 * animation, which the install does not have). */
#define HUMAN_DEFAULT_DIR "LOCAL:MISSIONS/location0/COMMON/"
#define HUMAN_DEFAULT_CONTAINER "location0"
#define HUMAN_ANIM_DIR "LOCAL:common/"
/* The third-person camera distance the game's own HumanCamera_ThirdPersonEnter
 * sets (dist = 1024). */
#define HUMAN_THIRD_PERSON_DISTANCE 1024.0
/* When the model is larger than that distance frames it, keep the whole body in
 * view: 1.15 bound radii from the model's origin. */
#define HUMAN_FRAME_DISTANCE_SCALE 1.15
#define HUMAN_FRAME_MAX_DISTANCE 5000.0
/* Mesh formats: 0 and 3 are the rigid meshes Direct3DRender_DrawRigidMesh
 * draws, 1 is the bone-skeleton mesh Direct3DRender_DrawBoneMesh draws. */
#define HUMAN_MESH_FORMAT_SKELETON 1

/* The BoneObj (skeleton) types the game builds human objects on: the body
 * `HumanPlayer_CreateHandler` builds uses type 0, and the first-person view
 * object `HumanView_AddToWorld` builds (model 005_01_1) uses type 5. */
#define HUMAN_BONE_TYPE_BODY 0
#define HUMAN_BONE_TYPE_VIEW 5

/* Object offsets of the BoneDynCubeObj layout (the object a Human task is). */
#define HUMAN_OBJECT_BONE_OBJ 0x68u
#define HUMAN_OBJECT_MATRIX 0x78u

/* The two MeshHeader fields the viewer reads: the mesh format at +0x20. */
typedef struct ViewerMeshHeader {
    uint8_t prefix0[0x20];
    uint32_t format;                /* 0x20 */
} ViewerMeshHeader;

/* VirModel's first LOD (ModelLod *lods[5] at +0x00) and LOD count. */
typedef struct ViewerVirModel {
    uint32_t lods[5];               /* 0x00 */
    char name[16];                  /* 0x14 */
    uint32_t unk24;                 /* 0x24 */
    uint8_t unk28[0x14];            /* 0x28 */
    uint16_t lod_count;             /* 0x3C */
    uint16_t lod_distance[5];       /* 0x3E */
} ViewerVirModel;

/* The BoneDynCubeObj fields the viewer writes and reads: the object's world
 * position at +0x20 (three doubles, read by the cull), its BoneObj at +0x68,
 * the model at +0x74, its world matrix at +0x78, the bound radius at +0xa0 and
 * the draw mode at +0xd4. */
typedef struct ViewerBoneObject {
    uint8_t task[0x20];             /* GuestTask, not read here */
    GuestVec3d position;            /* 0x20 */
    uint8_t gap38[0x30];            /* 0x38 */
    uint32_t bone_object;           /* 0x68: the BoneObj (skeleton + animation) */
    uint8_t gap6c[8];               /* 0x6C */
    uint32_t model;                 /* 0x74: the VirModel */
    Matrix matrix;                  /* 0x78 */
    float radius;                   /* 0xA0: the model's bound radius */
    uint8_t tailA4[0x30];           /* 0xA4 */
    int32_t draw_mode;              /* 0xD4: the lit mode the bone renderer reads */
} ViewerBoneObject;

static uint32_t g_human_object;
static uint32_t g_human_model;

static void viewer_human_log(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fputs("viewer-human: ", stdout);
    vfprintf(stdout, format, arguments);
    va_end(arguments);
    fputc('\n', stdout);
    fflush(stdout);
}

/* One recovered native through the guest call path, so an active C11 native
 * and a recompiled guest body both work. */
static uint32_t viewer_human_call(const char *symbol_name, int argument_count, const uint32_t *arguments)
{
    Ctx *context = rt_current_ctx();
    uint32_t address = src_symbol_address(symbol_name);
    if (!context || address == 0u) {
        viewer_human_log("no recovered symbol named %s", symbol_name ? symbol_name : "(null)");
        return 0u;
    }
    return guest_call(context, address, argument_count, arguments);
}

static uint32_t viewer_human_call1(const char *symbol_name, uint32_t argument)
{
    return viewer_human_call(symbol_name, 1, &argument);
}

static uint32_t viewer_human_call2(const char *symbol_name, uint32_t first, uint32_t second)
{
    uint32_t arguments[2];
    arguments[0] = first;
    arguments[1] = second;
    return viewer_human_call(symbol_name, 2, arguments);
}

/* ---- model load --------------------------------------------------------- */

static uint32_t viewer_human_load_model(const char *model_name)
{
    const ViewerConfig *config = viewer_config();
    const char *container = config->model_file && config->model_file[0]
                                ? config->model_file : HUMAN_DEFAULT_CONTAINER;
    const char *directory = config->model_dir && config->model_dir[0]
                                ? config->model_dir : HUMAN_DEFAULT_DIR;
    viewer_human_log("model '%s' from '%s%s'", model_name, directory, container);
    /* The bone animation files live in the mission's common container, which
     * the game's level start loads before the level's own: load it first so
     * the skeleton types its IFFs declare exist for the model. */
    (void)viewer_human_call1("Model_SetDir", scratch_strdup_permanent(HUMAN_DEFAULT_DIR));
    (void)viewer_human_call1("Model_SetAnimDir", scratch_strdup_permanent(HUMAN_ANIM_DIR));
    const uint32_t animations = viewer_human_call1("ModelFile_Load", scratch_strdup_permanent(HUMAN_DEFAULT_CONTAINER));
    viewer_human_log("animation container '%s%s' -> %08X", HUMAN_DEFAULT_DIR, HUMAN_DEFAULT_CONTAINER, animations);
    (void)viewer_human_call1("Model_SetDir", scratch_strdup_permanent(directory));

    /* Register the name, then load the container with the game's own loader:
     * ModelFile_Load binds the LODs of every registered VirModel to the
     * models the container holds and reads its bone animations. */
    (void)viewer_human_call1("VirModel_Add", scratch_strdup_permanent(model_name));
    const uint32_t model_file = viewer_human_call1("ModelFile_Load", scratch_strdup_permanent(container));
    viewer_human_log("ModelFile_Load('%s%s') -> %08X", directory, container, model_file);
    if (model_file == 0u)
        return 0u;

    const uint32_t model = viewer_human_call1("VirModel_Find", scratch_strdup_permanent(model_name));
    if (model == 0u) {
        viewer_human_log("VirModel_Find('%s') found no model", model_name);
        return 0u;
    }
    const ViewerVirModel *vir_model = (const ViewerVirModel *)igi_ptr(model);
    viewer_human_log("VirModel_Find('%s') -> %08X, lod count %u, first lod %08X", model_name, model,
                     (uint32_t)vir_model->lod_count, vir_model->lods[0]);
    const GuestModelLod *lod = (const GuestModelLod *)igi_ptr(vir_model->lods[0]);
    if (!lod) {
        viewer_human_log("model '%s' has no LOD in this container", model_name);
        return 0u;
    }
    const GuestMesh *mesh = (const GuestMesh *)igi_ptr(lod->mesh);
    const ViewerMeshHeader *header = mesh ? (const ViewerMeshHeader *)igi_ptr(mesh->header) : NULL;
    const int mesh_format = header ? (int)header->format : -1;
    viewer_human_log("model '%s' mesh format %d, %d face group(s)", model_name, mesh_format, lod->count);
    if (mesh_format != HUMAN_MESH_FORMAT_SKELETON) {
        viewer_human_log("model '%s' is not a skeleton (bone) mesh (format %d): a human model must be one", model_name,
                         mesh_format);
        return 0u;
    }
    if (lod->count <= 0) {
        viewer_human_log("model '%s' has no face groups in this container; nothing to draw", model_name);
        return 0u;
    }
    /* The renderer's model batches create each sub-mesh's vertex buffer here. */
    (void)viewer_human_call("Direct3DRender_InitModels", 0, NULL);
    return model;
}

/* ---- the human's eye height --------------------------------------------- */

/* The eye offset the game's own `Human_GetEyePos` adds to a human's position
 * (the standing or crouching eye height).  Called on a zeroed human record so
 * only the offset comes back (the game's numbers, not ours). */
static double viewer_human_eye_height(void)
{
    const uint32_t scratch = heap_alloc((uint32_t)sizeof(GuestHuman));
    const uint32_t eye = heap_alloc(24u);
    if (scratch == 0u || eye == 0u)
        return 0.0;
    memset(igi_ptr(scratch), 0, sizeof(GuestHuman));
    double *eye_position = (double *)igi_ptr(eye);
    eye_position[0] = 0.0;
    eye_position[1] = 0.0;
    eye_position[2] = 0.0;
    (void)viewer_human_call2("Human_GetEyePos", eye, scratch);
    return eye_position[2];
}

/* ---- the object --------------------------------------------------------- */

static uint32_t viewer_human_create_object(uint32_t world, uint32_t model, uint32_t bone_type)
{
    const uint32_t object_type = viewer_human_call("BoneDynCubeObj_GetType", 0, NULL);
    if (object_type == 0u) {
        viewer_human_log("BoneDynCubeObj_GetType returned no type");
        return 0u;
    }
    const uint32_t object = viewer_human_call("Task_New", 3, (uint32_t[]){ 0u, object_type, 0u });
    if (object == 0u) {
        viewer_human_log("Task_New returned no human object");
        return 0u;
    }
    ViewerBoneObject *bone_object = (ViewerBoneObject *)igi_ptr(object);
    bone_object->position.x = 0.0;
    bone_object->position.y = 0.0;
    bone_object->position.z = 0.0;

    /* BoneDynCubeObj_Init(world, object, bone type, model): the BoneObj of the
     * skeleton type the game's human object uses, the model, an identity world
     * matrix and the model's bound radius. */
    (void)viewer_human_call("BoneDynCubeObj_Init_004D9620", 4, (uint32_t[]){ world, object, bone_type, model });
    /* The model the object shows: BoneDynCubeObj_SetModel is what the game's
     * human param change calls once the model name is resolved. */
    (void)viewer_human_call2("BoneDynCubeObj_SetModel", object, model);
    /* The object's own model-view projection instead of the shared viewport
     * one: `HumanView_AddToWorld` sets the same field (object+0xd4 = 0) for the
     * first-person view object, and the shared view drew nothing here. */
    bone_object->draw_mode = 0;
    /* The world's dynamic list is what the viewport's draw handler walks. */
    (void)viewer_human_call("DynCube_ListAdd", 3, (uint32_t[]){ world, object, 1u });
    const ViewerBoneObject *bone = (const ViewerBoneObject *)igi_ptr(object);
    viewer_human_log("bone object %08X: skeleton type %u, model %08X, bound radius %.2f",
                     object, bone_type, bone->model, bone->radius);
    return object;
}

void viewer_human_pose(void)
{
    if (g_human_object == 0u)
        return;
    (void)viewer_human_call2("BoneObj_Update", g_human_object + HUMAN_OBJECT_MATRIX,
                             g_human_object + HUMAN_OBJECT_BONE_OBJ);
}

int viewer_human_start(const char *model_name)
{
    const ViewerConfig *config = viewer_config();
    if (!config || !config->human || !model_name || !model_name[0])
        return 0;

    const uint32_t model = viewer_human_load_model(model_name);
    if (model == 0u)
        return 0;

    const float radius = viewer_scene_model_radius(model);
    const double eye_height = viewer_human_eye_height();
    if (eye_height <= 0.0) {
        viewer_human_log("Human_GetEyePos returned no eye height");
        return 0;
    }

    ViewerSceneConfig scene_config;
    viewer_scene_defaults(&scene_config);
    viewer_scene_load_config(config->ini_path, config->section, &scene_config);
    scene_config.auto_frame = 0;
    /* The game's humans stand +Z up: Human_GetEyePos adds the eye height to the
     * third component and the model's head is on the +Z side.  The scene builds
     * the camera's right vector from its up reference (`cross(up, forward)`),
     * so -Z is the reference that puts the human's head up and its right hand
     * on the right of the frame. */
    scene_config.camera_up[0] = 0.0f;
    scene_config.camera_up[1] = 0.0f;
    scene_config.camera_up[2] = -1.0f;
    /* The human models face +Y in their own frame (the eye height and the face
     * are on the +Y side of the body). */
    const double facing[3] = { 0.0, 1.0, 0.0 };
    const uint32_t bone_type = config->human_view_third ? HUMAN_BONE_TYPE_BODY : HUMAN_BONE_TYPE_VIEW;
    if (config->human_view_third) {
        double distance = (double)radius * HUMAN_FRAME_DISTANCE_SCALE;
        if (distance < HUMAN_THIRD_PERSON_DISTANCE)
            distance = HUMAN_THIRD_PERSON_DISTANCE;
        if (distance > HUMAN_FRAME_MAX_DISTANCE)
            distance = HUMAN_FRAME_MAX_DISTANCE;
        /* Behind the model: the eye is opposite its facing, at shoulder height,
         * looking at the middle of the body. */
        scene_config.camera_pos[0] = (float)(-facing[0] * distance);
        scene_config.camera_pos[1] = (float)(-facing[1] * distance);
        scene_config.camera_pos[2] = (float)(eye_height * 0.85);
        scene_config.camera_target[0] = 0.0f;
        scene_config.camera_target[1] = 0.0f;
        scene_config.camera_target[2] = (float)(eye_height * 0.55);
        viewer_human_log("view third-person: eye behind the model at %.0f, bound radius %.2f, eye height %.2f",
                         distance, radius, eye_height);
    } else {
        /* First person: the camera at the human's own eye position (the offset
         * Human_GetEyePos computes), looking the way it faces. */
        scene_config.camera_pos[0] = 0.0f;
        scene_config.camera_pos[1] = 0.0f;
        scene_config.camera_pos[2] = (float)eye_height;
        scene_config.camera_target[0] = (float)facing[0];
        scene_config.camera_target[1] = (float)facing[1];
        scene_config.camera_target[2] = (float)eye_height;
        viewer_human_log("view first-person: eye at the human's eyes (height %.2f)", eye_height);
    }
    if (viewer_scene_init(&scene_config, model) != 0)
        return 0;
    const uint32_t world = viewer_scene_world();
    (void)viewer_camera_init(&scene_config);

    g_human_object = viewer_human_create_object(world, model, bone_type);
    if (g_human_object == 0u)
        return 0;
    if (!config->human_view_third) {
        /* The game's first-person view object sits on the camera (`HumanView`
         * is drawn in the camera's own frame). */
        ViewerBoneObject *view_object = (ViewerBoneObject *)igi_ptr(g_human_object);
        view_object->position.x = 0.0;
        view_object->position.y = 0.0;
        view_object->position.z = eye_height;
    }
    const int animation = config->human_anim > 0 ? config->human_anim : HUMAN_DEFAULT_ANIM;
    (void)viewer_human_call("Human_PlayAnim", 4,
                            (uint32_t[]){ g_human_object, (uint32_t)animation, 0u, 0u });
    viewer_human_pose();
    g_human_model = model;
    viewer_human_log("object %08X (type %u): model %08X, animation item %d", g_human_object,
                     viewer_human_call("BoneDynCubeObj_GetType", 0, NULL), g_human_model, animation);
    return 1;
}

void viewer_human_frame(void)
{
    if (g_human_object == 0u)
        return;
    viewer_human_pose();
    viewer_scene_frame();
}
