/*
 * 32-bit guest-layout views of recovered structures used by native C11
 * implementations running on a 64-bit host.
 *
 * The US retail IGI.EXE uses 32-bit guest pointers (4 bytes); the host C
 * pointer in recovered_types.h is 8 bytes, which shifts every later field on
 * a 64-bit build.  These views keep guest pointer fields as uint32_t guest
 * addresses and are static-asserted against the US retail layouts before any
 * native implementation uses them.
 */
#ifndef IGI_US_GUEST_TYPES_H
#define IGI_US_GUEST_TYPES_H

#include <stddef.h>
#include <stdint.h>

extern uint8_t *g_mem;

/* Read a 32-bit guest global slot that stores a guest pointer value. */
static inline uint32_t us_guest_read_u32_global(uint32_t addr) {
    return *(const uint32_t *)(g_mem + addr);
}

/* boneobj/boneobjtypes.h:7 (US 0xA542F0, stride 12) */
typedef struct GuestSkeleton {
    int32_t count;
    uint32_t parents;   /* guest pointer (int *) */
    uint32_t offsets;   /* guest pointer (Vec3f *) */
} GuestSkeleton;
_Static_assert(sizeof(GuestSkeleton) == 12, "GuestSkeleton");
_Static_assert(offsetof(GuestSkeleton, count) == 0x0, "GuestSkeleton.count");
_Static_assert(offsetof(GuestSkeleton, parents) == 0x4, "GuestSkeleton.parents");
_Static_assert(offsetof(GuestSkeleton, offsets) == 0x8, "GuestSkeleton.offsets");

/* types.h Pool (24 bytes on the 32-bit guest) */
typedef struct GuestPool {
    uint32_t data;      /* guest pointer (char *) */
    uint32_t free;      /* guest pointer (int *) */
    int32_t used;
    int32_t count;
    int32_t stride;
    int32_t size;
} GuestPool;
_Static_assert(sizeof(GuestPool) == 24, "GuestPool");

/* boneobj/boneobjtypes.h:52 (US 0xA538F0, stride 40) */
typedef struct GuestAnimSet {
    uint32_t descs;     /* guest pointer (AnimDesc *) */
    uint32_t byId;      /* guest pointer (AnimDesc **) */
    GuestPool caches;
    int32_t hasCaches;
    int32_t count;
} GuestAnimSet;
_Static_assert(sizeof(GuestAnimSet) == 0x28, "GuestAnimSet");
_Static_assert(offsetof(GuestAnimSet, byId) == 0x4, "GuestAnimSet.byId");
_Static_assert(offsetof(GuestAnimSet, hasCaches) == 0x20, "GuestAnimSet.hasCaches");
_Static_assert(offsetof(GuestAnimSet, count) == 0x24, "GuestAnimSet.count");

/* boneobj/boneobjtypes.h:76 (12 bytes on the 32-bit guest) */
typedef struct GuestBoneObj {
    int32_t skel;
    int32_t unk4;
    uint32_t bones;     /* guest pointer (Bone *) */
} GuestBoneObj;
_Static_assert(sizeof(GuestBoneObj) == 12, "GuestBoneObj");
_Static_assert(offsetof(GuestBoneObj, bones) == 0x8, "GuestBoneObj.bones");

/* d3d/d3d.h:20 (US 0xBCAD20, stride 8) */
typedef struct GuestD3DCallback {
    uint32_t next;      /* guest pointer (D3DCallback *) */
    uint32_t fn;        /* guest code pointer */
} GuestD3DCallback;
_Static_assert(sizeof(GuestD3DCallback) == 8, "GuestD3DCallback");
_Static_assert(offsetof(GuestD3DCallback, next) == 0x0, "GuestD3DCallback.next");
_Static_assert(offsetof(GuestD3DCallback, fn) == 0x4, "GuestD3DCallback.fn");

/* editcam/heightmap.c:52 (US 0x506DE0 offsets, size 0x100) */
typedef struct GuestVec3d {
    double x, y, z;
} GuestVec3d;
_Static_assert(sizeof(GuestVec3d) == 0x18, "GuestVec3d");

typedef struct GuestHeightMap {
    uint8_t obj[0x68];      /* DynCubeObj prefix, not touched by Create */
    uint32_t world;         /* guest pointer (Terrain *) */
    int32_t unk6C;
    GuestVec3d place;
    GuestVec3d min;
    GuestVec3d max;
    int32_t shift;          /* cell size is 2^31 >> shift */
    int32_t hmpIndex;       /* .hmp table entry, -1 none */
    int32_t lastHmp;
    int32_t unkC4;
    int32_t texShift;
    int32_t sizeShift;
    int32_t unkD0, unkD4, unkD8;
    uint8_t exclusive;
    uint8_t unkDD;
    uint8_t shared;
    uint8_t moved;
    uint8_t isChild;
    uint8_t dropToGround;
    uint8_t unkE2;
    uint8_t unkE3;
    int32_t size;           /* map width in cells */
    int32_t shown;
    int32_t unkEC, unkF0, unkF4;
    int32_t slot;           /* in gHeightMaps and gCollBumps */
    uint32_t children;      /* guest pointer (Task *) */
} GuestHeightMap;
_Static_assert(sizeof(GuestHeightMap) == 0x100, "GuestHeightMap");
_Static_assert(offsetof(GuestHeightMap, world) == 0x68, "GuestHeightMap.world");
_Static_assert(offsetof(GuestHeightMap, place) == 0x70, "GuestHeightMap.place");
_Static_assert(offsetof(GuestHeightMap, shift) == 0xB8, "GuestHeightMap.shift");
_Static_assert(offsetof(GuestHeightMap, hmpIndex) == 0xBC, "GuestHeightMap.hmpIndex");
_Static_assert(offsetof(GuestHeightMap, lastHmp) == 0xC0, "GuestHeightMap.lastHmp");
_Static_assert(offsetof(GuestHeightMap, exclusive) == 0xDC, "GuestHeightMap.exclusive");
_Static_assert(offsetof(GuestHeightMap, size) == 0xE4, "GuestHeightMap.size");
_Static_assert(offsetof(GuestHeightMap, slot) == 0xF8, "GuestHeightMap.slot");
_Static_assert(offsetof(GuestHeightMap, children) == 0xFC, "GuestHeightMap.children");

/* camera/cameratypes.h (US HumanCamera guest layout, size 0x128).
 * The host recovered_types.h HumanCamera uses 64-bit pointers and therefore
 * has different field offsets; this 32-bit guest view keeps the verified US
 * offsets. Fields before the camera tail are left as an opaque prefix until a
 * native implementation needs them. */
typedef struct GuestHumanCamera {
    uint8_t task_prefix[0x68];
    uint32_t ref;           /* guest pointer (Task **) at 0x68 */
    int32_t unk6C;          /* 0x6C */
    uint8_t middle_prefix[0x98];
    float pitch;
    float yaw;
    float dist;
    float target;
    int32_t index;
    int32_t savedIndex;
    uint32_t savedRef;      /* guest pointer (Task **) */
    uint32_t flags;
} GuestHumanCamera;
_Static_assert(sizeof(GuestHumanCamera) == 0x128, "GuestHumanCamera");
_Static_assert(offsetof(GuestHumanCamera, ref) == 0x68, "GuestHumanCamera.ref");
_Static_assert(offsetof(GuestHumanCamera, unk6C) == 0x6C, "GuestHumanCamera.unk6C");
_Static_assert(offsetof(GuestHumanCamera, pitch) == 0x108, "GuestHumanCamera.pitch");
_Static_assert(offsetof(GuestHumanCamera, yaw) == 0x10C, "GuestHumanCamera.yaw");
_Static_assert(offsetof(GuestHumanCamera, dist) == 0x110, "GuestHumanCamera.dist");
_Static_assert(offsetof(GuestHumanCamera, target) == 0x114, "GuestHumanCamera.target");
_Static_assert(offsetof(GuestHumanCamera, index) == 0x118, "GuestHumanCamera.index");
_Static_assert(offsetof(GuestHumanCamera, savedIndex) == 0x11C, "GuestHumanCamera.savedIndex");
_Static_assert(offsetof(GuestHumanCamera, savedRef) == 0x120, "GuestHumanCamera.savedRef");
_Static_assert(offsetof(GuestHumanCamera, flags) == 0x124, "GuestHumanCamera.flags");

/* viewcam/viewcamtypes.h HumanView guest layout (size 0x328).
 * Host recovered_types.h HumanView contains 64-bit pointers; this view keeps
 * the verified 32-bit US guest offsets for active natives. */
typedef struct GuestHumanView {
    uint8_t prefix68[0x68];
    uint8_t anim[8];
    uint32_t motion;        /* guest pointer (HumanMotion *) */
    int32_t unk74;
    Matrix rot;
    float radius;
    uint8_t unkA4[0x30];
    int32_t unkD4;
    uint8_t unkD8;
    uint8_t inWorld;
    uint8_t rotDirty;
    uint8_t unkDB[5];
    double eye[3];
    Matrix cam;
    float pitch;
    float pitchInput;
    float recoilPitch;
    float yaw;
    float unk130;
    float recoilYaw;
    uint8_t unk138;
    uint8_t unk139;
    uint8_t camOverride;
    uint8_t unk13B[5];
    double camPos[3];
    Matrix camRot;
    union {
        double target[3];
        int32_t targetWords[6];
    };
    uint8_t hasTarget;
    uint8_t unk199[3];
    float lean[3];
    float leanSpeed[3];
    float shake;
    float shakeAmount;
    float shakeAngle;
    float shakeStep;
    float dip;
    float dipPhase;
    float weaponPitch;
    float weaponPitchTarget;
    float weaponPitchSpeed;
    float weaponYaw;
    float weaponYawTarget;
    float weaponYawSpeed;
    float fovX;
    float fovY;
    int32_t zoomed;
    float weaponPos[3];
    float unk1FC[3];
    uint8_t animEventHead[4];       /* 0x208 */
    int32_t weaponAnimState;        /* 0x20C */
    uint8_t animEventTail[0x14];    /* 0x210 */
    uint8_t unk224[0xFC];
    float duck;
    float duckNow;
} GuestHumanView;
_Static_assert(sizeof(GuestHumanView) == 0x328, "GuestHumanView");
_Static_assert(offsetof(GuestHumanView, anim) == 0x68, "GuestHumanView.anim");
_Static_assert(offsetof(GuestHumanView, rot) == 0x78, "GuestHumanView.rot");
_Static_assert(offsetof(GuestHumanView, unkD8) == 0xD8, "GuestHumanView.unkD8");
_Static_assert(offsetof(GuestHumanView, inWorld) == 0xD9, "GuestHumanView.inWorld");
_Static_assert(offsetof(GuestHumanView, rotDirty) == 0xDA, "GuestHumanView.rotDirty");
_Static_assert(offsetof(GuestHumanView, eye) == 0xE0, "GuestHumanView.eye");
_Static_assert(offsetof(GuestHumanView, cam) == 0xF8, "GuestHumanView.cam");
_Static_assert(offsetof(GuestHumanView, pitch) == 0x120, "GuestHumanView.pitch");
_Static_assert(offsetof(GuestHumanView, camOverride) == 0x13A, "GuestHumanView.camOverride");
_Static_assert(offsetof(GuestHumanView, target) == 0x180, "GuestHumanView.target");
_Static_assert(offsetof(GuestHumanView, shake) == 0x1B4, "GuestHumanView.shake");
_Static_assert(offsetof(GuestHumanView, weaponPitch) == 0x1CC, "GuestHumanView.weaponPitch");
_Static_assert(offsetof(GuestHumanView, weaponPitchTarget) == 0x1D0, "GuestHumanView.weaponPitchTarget");
_Static_assert(offsetof(GuestHumanView, weaponYaw) == 0x1D8, "GuestHumanView.weaponYaw");
_Static_assert(offsetof(GuestHumanView, weaponYawTarget) == 0x1DC, "GuestHumanView.weaponYawTarget");
_Static_assert(offsetof(GuestHumanView, fovX) == 0x1E4, "GuestHumanView.fovX");
_Static_assert(offsetof(GuestHumanView, zoomed) == 0x1EC, "GuestHumanView.zoomed");
_Static_assert(offsetof(GuestHumanView, weaponPos) == 0x1F0, "GuestHumanView.weaponPos");

/* qvm/qvmtypes.h Qvm guest layout (size 0x46C); pointers are guest addresses. */
typedef struct GuestQvmStrings {
    int32_t unk00;
    int32_t unk04;
    int32_t count;
    int32_t size;
    uint32_t offsets;       /* guest pointer (int *) */
    uint32_t data;          /* guest pointer (char *) */
} GuestQvmStrings;
_Static_assert(sizeof(GuestQvmStrings) == 0x18, "GuestQvmStrings");

typedef struct GuestQvm {
    uint32_t code;          /* guest pointer (unsigned char *) */
    int32_t codeSize;
    int32_t stackSize;
    int32_t typeStackSize;
    int32_t errorPc;
    int32_t pc;
    int32_t sp;
    int32_t tsp;
    int32_t error;
    uint32_t stack;         /* guest pointer (int *) */
    uint32_t types;         /* guest pointer (int *) */
    int32_t stop;
    GuestQvmStrings strings;
    GuestQvmStrings names;
    uint32_t symVars;       /* guest pointer (ScriptSymbol **) */
    uint32_t symRefs;       /* guest pointer (ScriptRef **) */
    uint8_t name[0x200];
    uint8_t message[0x200];
    uint32_t file;          /* guest pointer (char *) */
} GuestQvm;
_Static_assert(sizeof(GuestQvm) == 0x46C, "GuestQvm");
_Static_assert(offsetof(GuestQvm, pc) == 0x14, "GuestQvm.pc");
_Static_assert(offsetof(GuestQvm, sp) == 0x18, "GuestQvm.sp");
_Static_assert(offsetof(GuestQvm, tsp) == 0x1C, "GuestQvm.tsp");
_Static_assert(offsetof(GuestQvm, error) == 0x20, "GuestQvm.error");
_Static_assert(offsetof(GuestQvm, stack) == 0x24, "GuestQvm.stack");
_Static_assert(offsetof(GuestQvm, types) == 0x28, "GuestQvm.types");
_Static_assert(offsetof(GuestQvm, names) == 0x48, "GuestQvm.names");
_Static_assert(offsetof(GuestQvm, symRefs) == 0x64, "GuestQvm.symRefs");
_Static_assert(offsetof(GuestQvm, file) == 0x468, "GuestQvm.file");

/* qvm/qvm.h stack slot types and qsc/qvmop.c address/symbol aliases. */
enum {
    QVM_INT = 1,
    QVM_REAL = 2,
    QVM_STRING = 3,
    QVM_NAME = 4,
    QVM_ADDRESS = 5,
    QVM_SYMBOL = 6,
    QVM_DATA = 7,
    QVM_ERR_ILLEGAL = 5
};

/* res/restypes.h SpriteFrame/Sprite guest layout (0x24 / 0x18). */
#define FRAME_FIXED 0x10000u
typedef struct GuestSpriteFrame {
    uint32_t texture;       /* guest pointer (Texture *) */
    uint32_t flags;
    int16_t x, y;
    int16_t w, h;
    int16_t advance;
    int16_t pad;
    float uv[4];
} GuestSpriteFrame;
_Static_assert(sizeof(GuestSpriteFrame) == 0x24, "GuestSpriteFrame");
_Static_assert(offsetof(GuestSpriteFrame, flags) == 0x4, "GuestSpriteFrame.flags");
_Static_assert(offsetof(GuestSpriteFrame, w) == 0xC, "GuestSpriteFrame.w");
_Static_assert(offsetof(GuestSpriteFrame, h) == 0xE, "GuestSpriteFrame.h");
_Static_assert(offsetof(GuestSpriteFrame, advance) == 0x10, "GuestSpriteFrame.advance");

typedef struct GuestSprite {
    uint32_t palette;       /* guest pointer (Palette *) */
    uint32_t textures;      /* guest pointer (Texture *) */
    uint32_t frames;        /* guest pointer (SpriteFrame *) */
    uint32_t map;           /* guest pointer (Grid *) */
    int32_t ntextures;
    uint16_t nframes;
    uint8_t format;
    uint8_t pad;
} GuestSprite;
_Static_assert(sizeof(GuestSprite) == 0x18, "GuestSprite");
_Static_assert(offsetof(GuestSprite, frames) == 0x8, "GuestSprite.frames");
_Static_assert(offsetof(GuestSprite, ntextures) == 0x10, "GuestSprite.ntextures");
_Static_assert(offsetof(GuestSprite, nframes) == 0x14, "GuestSprite.nframes");

/* res/restypes.h Grid guest layout (16-byte header + inline cells). */
typedef struct GuestGrid {
    int32_t proportional;           /* 0x00 */
    int16_t cols;                   /* 0x04 */
    int16_t rows;                   /* 0x06 */
    uint32_t sprite;                /* 0x08: Sprite * */
    uint32_t widths;                /* 0x0C: int16_t * */
    uint8_t cells[];                /* 0x10 */
} GuestGrid;
_Static_assert(offsetof(GuestGrid, cols) == 0x04, "GuestGrid.cols");
_Static_assert(offsetof(GuestGrid, rows) == 0x06, "GuestGrid.rows");
_Static_assert(offsetof(GuestGrid, sprite) == 0x08, "GuestGrid.sprite");
_Static_assert(offsetof(GuestGrid, widths) == 0x0C, "GuestGrid.widths");
_Static_assert(offsetof(GuestGrid, cells) == 0x10, "GuestGrid.cells");

/* viewport/viewport.h Viewport guest layout (200 bytes, 0xC8). */
typedef struct GuestViewport {
    uint8_t task_prefix[0x20];
    float x, y, w, h;
    float fovScale;
    float rect[4];
    int32_t unk44, unk48;
    uint32_t world;         /* guest pointer */
    uint32_t camera;        /* guest pointer (Camera *) */
    uint8_t scene[0x4C];
    int32_t unkA0, unkA4, unkA8, slot;
    uint8_t lists[9];
    uint8_t padB9[3];
    int32_t fog;
    int32_t world3d;
    uint32_t sortList;      /* guest pointer (QTaskList *) */
} GuestViewport;
_Static_assert(sizeof(GuestViewport) == 0xC8, "GuestViewport");
_Static_assert(offsetof(GuestViewport, camera) == 0x50, "GuestViewport.camera");
_Static_assert(offsetof(GuestViewport, scene) == 0x54, "GuestViewport.scene");
_Static_assert(offsetof(GuestViewport, slot) == 0xAC, "GuestViewport.slot");
_Static_assert(offsetof(GuestViewport, lists) == 0xB0, "GuestViewport.lists");
_Static_assert(offsetof(GuestViewport, fog) == 0xBC, "GuestViewport.fog");
_Static_assert(offsetof(GuestViewport, world3d) == 0xC0, "GuestViewport.world3d");
_Static_assert(offsetof(GuestViewport, sortList) == 0xC4, "GuestViewport.sortList");

/* haze/haze.h HazeLayer guest layout (0x90). */
typedef struct GuestHazeLayer {
    uint8_t task_prefix[0x20];
    uint8_t unk20[0x48];
    uint32_t world;         /* guest pointer */
    float density;
    double bottom;
    double top;
    float color[3];
    int32_t visible;
} GuestHazeLayer;
_Static_assert(sizeof(GuestHazeLayer) == 0x90, "GuestHazeLayer");
_Static_assert(offsetof(GuestHazeLayer, world) == 0x68, "GuestHazeLayer.world");
_Static_assert(offsetof(GuestHazeLayer, visible) == 0x8C, "GuestHazeLayer.visible");

/* task/tasktypes.h common Task header (0x20). */
typedef struct GuestTask {
    uint32_t next;                  /* 0x00 */
    uint32_t prev;                  /* 0x04 */
    uint32_t head;                  /* 0x08 */
    uint32_t tail;                  /* 0x0C */
    uint32_t tailpred;              /* 0x10 */
    uint32_t parent;                /* 0x14 */
    int32_t refs;                   /* 0x18 */
    uint16_t type;                  /* 0x1C */
    uint8_t pooled;                 /* 0x1E */
    uint8_t unk1F;                  /* 0x1F */
} GuestTask;
_Static_assert(sizeof(GuestTask) == 0x20, "GuestTask");
_Static_assert(offsetof(GuestTask, next) == 0x00, "GuestTask.next");
_Static_assert(offsetof(GuestTask, prev) == 0x04, "GuestTask.prev");
_Static_assert(offsetof(GuestTask, parent) == 0x14, "GuestTask.parent");
_Static_assert(offsetof(GuestTask, type) == 0x1C, "GuestTask.type");

/* ammotype/ammotypetypes.h AmmoEntry / AmmoList guest layout (0x18C). */
typedef struct GuestAmmoEntry {
    int32_t id;                     /* 0x00 */
    int32_t count;                  /* 0x04 */
    int32_t limit;                  /* 0x08 */
} GuestAmmoEntry;
_Static_assert(sizeof(GuestAmmoEntry) == 0x0C, "GuestAmmoEntry");
_Static_assert(offsetof(GuestAmmoEntry, id) == 0x00, "GuestAmmoEntry.id");
_Static_assert(offsetof(GuestAmmoEntry, count) == 0x04, "GuestAmmoEntry.count");
_Static_assert(offsetof(GuestAmmoEntry, limit) == 0x08, "GuestAmmoEntry.limit");

typedef struct GuestAmmoList {
    int32_t count;                  /* 0x00 */
    GuestAmmoEntry entries[32];     /* 0x04 */
} GuestAmmoList;
_Static_assert(sizeof(GuestAmmoList) == 0x184, "GuestAmmoList");
_Static_assert(offsetof(GuestAmmoList, count) == 0x00, "GuestAmmoList.count");
_Static_assert(offsetof(GuestAmmoList, entries) == 0x04, "GuestAmmoList.entries");


/* humanplayer/humanplayertypes.h HumanPlayerSM (0x4C). */
typedef struct GuestHumanPlayerSM {
    uint32_t update;                /* 0x00: update function pointer */
    uint32_t states;                /* 0x04: states table pointer */
    uint32_t input;                 /* 0x08: input bits */
    int32_t prev;                   /* 0x0C: previous state */
    int32_t state;                  /* 0x10: current state */
    uint32_t run;                   /* 0x14: current state handler */
    int32_t comboCount;             /* 0x18 */
    int32_t combo;                  /* 0x1C */
    uint32_t combos;                /* 0x20 */
    uint8_t comboProgress[0x28];    /* 0x24 */
} GuestHumanPlayerSM;
_Static_assert(sizeof(GuestHumanPlayerSM) == 0x4C, "GuestHumanPlayerSM");
_Static_assert(offsetof(GuestHumanPlayerSM, states) == 0x04, "GuestHumanPlayerSM.states");
_Static_assert(offsetof(GuestHumanPlayerSM, input) == 0x08, "GuestHumanPlayerSM.input");
_Static_assert(offsetof(GuestHumanPlayerSM, prev) == 0x0C, "GuestHumanPlayerSM.prev");
_Static_assert(offsetof(GuestHumanPlayerSM, state) == 0x10, "GuestHumanPlayerSM.state");
_Static_assert(offsetof(GuestHumanPlayerSM, run) == 0x14, "GuestHumanPlayerSM.run");
_Static_assert(offsetof(GuestHumanPlayerSM, comboCount) == 0x18, "GuestHumanPlayerSM.comboCount");
_Static_assert(offsetof(GuestHumanPlayerSM, combo) == 0x1C, "GuestHumanPlayerSM.combo");
_Static_assert(offsetof(GuestHumanPlayerSM, combos) == 0x20, "GuestHumanPlayerSM.combos");
_Static_assert(offsetof(GuestHumanPlayerSM, comboProgress) == 0x24, "GuestHumanPlayerSM.comboProgress");
/* The soldiers' state machine has the same layout (soldier/soldiertypes.h). */
typedef GuestHumanPlayerSM GuestHumanSM;

/* loadscreen/loadscreentypes.h HumanDamage guest layout (0x98): the damage
 * taken, the hit-zone multipliers and the zone the last hit landed on. */
typedef struct GuestHumanDamageZone {
    float damage;                   /* 0x00 */
    float mult;                     /* 0x04 */
} GuestHumanDamageZone;
_Static_assert(sizeof(GuestHumanDamageZone) == 0x8, "GuestHumanDamageZone");
typedef struct GuestHumanDamage {
    float total;                    /* 0x00 */
    float max;                      /* 0x04 */
    uint32_t zones;                 /* 0x08: guest pointer (HitAnims *) */
    GuestHumanDamageZone part[17];  /* 0x0C */
    int32_t hitZone;                /* 0x94 */
} GuestHumanDamage;
_Static_assert(sizeof(GuestHumanDamage) == 0x98, "GuestHumanDamage");
_Static_assert(offsetof(GuestHumanDamage, total) == 0x00, "GuestHumanDamage.total");
_Static_assert(offsetof(GuestHumanDamage, max) == 0x04, "GuestHumanDamage.max");
_Static_assert(offsetof(GuestHumanDamage, zones) == 0x08, "GuestHumanDamage.zones");
_Static_assert(offsetof(GuestHumanDamage, part) == 0x0C, "GuestHumanDamage.part");
_Static_assert(offsetof(GuestHumanDamage, hitZone) == 0x94, "GuestHumanDamage.hitZone");

/* humanbase/humanbasetypes.h HumanAnimEvent guest layout (0x1C): an animation
 * event registered for a frame of an animation. */
typedef struct GuestHumanAnimEvent {
    int32_t unk00;                  /* 0x00 */
    int32_t sound;                  /* 0x04 */
    int32_t anim;                   /* 0x08 */
    float param;                    /* 0x0C */
    float offset[3];                /* 0x10 */
} GuestHumanAnimEvent;
_Static_assert(sizeof(GuestHumanAnimEvent) == 0x1C, "GuestHumanAnimEvent");
_Static_assert(offsetof(GuestHumanAnimEvent, sound) == 0x04, "GuestHumanAnimEvent.sound");
_Static_assert(offsetof(GuestHumanAnimEvent, anim) == 0x08, "GuestHumanAnimEvent.anim");
_Static_assert(offsetof(GuestHumanAnimEvent, offset) == 0x10, "GuestHumanAnimEvent.offset");

/* coll/colltypes.h CollHit guest layout (0x70): one collision result. */
typedef struct GuestCollHit {
    uint32_t task;                  /* 0x00: guest pointer (hit task) */
    int32_t unk04;                  /* 0x04 */
    GuestVec3d pos;                 /* 0x08 */
    float local[3];                 /* 0x20: object space */
    float localNormal[3];           /* 0x2C */
    float normal[3];                /* 0x38 */
    int32_t unk44;                  /* 0x44 */
    int32_t tri;                    /* 0x48 */
    uint32_t material;              /* 0x4C: guest pointer (GameMaterial *, front side) */
    uint32_t backMaterial;          /* 0x50: guest pointer (GameMaterial *, back side) */
    int32_t close;                  /* 0x54: within 0.1 of an earlier hit */
    int32_t found;                  /* 0x58 */
    int32_t unk5C;                  /* 0x5C */
    double dist;                    /* 0x60 */
    float u;                        /* 0x68 */
    float v;                        /* 0x6C */
} GuestCollHit;
_Static_assert(sizeof(GuestCollHit) == 0x70, "GuestCollHit");
_Static_assert(offsetof(GuestCollHit, pos) == 0x08, "GuestCollHit.pos");
_Static_assert(offsetof(GuestCollHit, local) == 0x20, "GuestCollHit.local");
_Static_assert(offsetof(GuestCollHit, normal) == 0x38, "GuestCollHit.normal");
_Static_assert(offsetof(GuestCollHit, material) == 0x4C, "GuestCollHit.material");
_Static_assert(offsetof(GuestCollHit, close) == 0x54, "GuestCollHit.close");
_Static_assert(offsetof(GuestCollHit, dist) == 0x60, "GuestCollHit.dist");

/* humanbase/humanbasetypes.h Human guest layout (0xCF8), the task base of the
 * soldiers and the player.  Fields follow the retail layout in order; pointer
 * fields hold 32-bit guest addresses. */
typedef struct GuestHuman {
    GuestTask task;                 /* 0x00 */
    union {
        GuestVec3d pos;             /* 0x20 */
        uint32_t posWords[6];       /* 0x20: same three doubles as dwords */
    };
    uint8_t unk38[0x30];            /* 0x38 */
    uint8_t anim[8];                /* 0x68 */
    uint32_t motion;                /* 0x70: guest pointer (HumanMotion *) */
    int32_t unk74;                  /* 0x74 */
    Matrix matrix;                  /* 0x78 */
    float radius;                   /* 0xA0 */
    uint8_t unkA4[0x28];            /* 0xA4 */
    int32_t unkCC;                  /* 0xCC */
    uint8_t unkD0[8];               /* 0xD0 */
    uint8_t frozen;                 /* 0xD8 */
    uint8_t unkD9[7];               /* 0xD9 */
    GuestVec3d placePos;            /* 0xE0 */
    float yaw;                      /* 0xF8 */
    int32_t team;                   /* 0xFC */
    uint8_t modelName[0x10];        /* 0x100 */
    float prevInput[40];            /* 0x110 */
    float input[40];                /* 0x1B0 */
    uint8_t inputLocked;            /* 0x250 */
    uint8_t unk251[3];              /* 0x251 */
    GuestHumanDamage damage;        /* 0x254 */
    GuestHumanSM sm;                /* 0x2EC: body state machine */
    uint32_t animSlots;             /* 0x338: guest pointer (AnimSlot *) */
    uint8_t deadState;              /* 0x33C */
    uint8_t crouch;                 /* 0x33D */
    uint8_t unk33E[2];
    union {
        int32_t ammo[0x61];         /* 0x340 */
        GuestAmmoList ammoList;
    };
    uint32_t weapons[3];            /* 0x4C4 */
    uint8_t weaponReady;            /* 0x4D0 */
    uint8_t fire;                   /* 0x4D1 */
    uint8_t altFire;                /* 0x4D2 */
    uint8_t fired;                  /* 0x4D3 */
    float aimError;                 /* 0x4D4 */
    uint8_t grenadeTicking;         /* 0x4D8 */
    uint8_t unk4D9[3];
    int32_t grenadeFuse;            /* 0x4DC */
    int32_t cookTime;               /* 0x4E0 */
    int32_t grenadeSound;           /* 0x4E4 */
    int32_t meleeCount;             /* 0x4E8 */
    uint32_t view;                  /* 0x4EC: guest pointer (HumanView *) */
    int32_t camMode;                /* 0x4F0 */
    uint8_t camToggle;              /* 0x4F4 */
    uint8_t unk4F5[3];
    float rotX;                     /* 0x4F8 */
    float baseX;                    /* 0x4FC */
    float rotY;                     /* 0x500 */
    float baseY;                    /* 0x504 */
    float rotZ;                     /* 0x508 */
    float baseZ;                    /* 0x50C */
    uint8_t frozenView;             /* 0x510 */
    uint8_t unk511[3];
    float boneOffset[3];            /* 0x514 */
    float delta[3];                 /* 0x520 */
    uint8_t exactMotion;            /* 0x52C: reference label deltaScaled */
    uint8_t unk52D[3];
    float unk530;                   /* 0x530 */
    GuestHumanAnimEvent animEvent;  /* 0x534 */
    uint8_t unk550[0xFC];           /* 0x550 */
    uint8_t look;                   /* 0x64C */
    uint8_t unk64D[3];
    int32_t unk650[5];              /* 0x650 */
    float vel[3];                   /* 0x664 */
    float push[3];                  /* 0x670 */
    float slide[3];                 /* 0x67C */
    float outVel[3];                /* 0x688 */
    uint8_t collisionDisabled;      /* 0x694: 0 enabled, 1 disabled */
    uint8_t unk695;                 /* 0x695 */
    uint8_t unk696;                 /* 0x696 */
    uint8_t unk697;                 /* 0x697 */
    uint8_t unk698;                 /* 0x698 */
    uint8_t unk699[7];
    GuestCollHit ground;            /* 0x6A0 */
    double groundDistance;          /* 0x710 */
    float slopeAngle;               /* 0x718 */
    float slope;                    /* 0x71C */
    double roofDistance;            /* 0x720 */
    float movePos[3];               /* 0x728 */
    Matrix moveMatrix;              /* 0x734 */
    float moveAngle[3];             /* 0x75C */
    uint32_t groundRef;             /* 0x768: guest pointer (Task **) */
    uint32_t attach;                /* 0x76C: guest pointer (Task *) */
    GuestVec3d attachPos;           /* 0x770 */
    Matrix attachMatrix;            /* 0x788 */
    uint32_t attachedRef;           /* 0x7B0: guest pointer (Task **) */
    uint32_t climbRef;              /* 0x7B4: guest pointer (Task **), ladder/wire/gun in use */
    uint8_t useActive;              /* 0x7B8 */
    uint8_t useEnded;               /* 0x7B9 */
    uint8_t unk7BA[2];
    int32_t unk7BC;                 /* 0x7BC */
    int32_t index;                  /* 0x7C0 */
    int32_t unk7C4;                 /* 0x7C4 */
    uint8_t deleteMe;               /* 0x7C8 */
    uint8_t unk7C9[3];
    uint32_t shadow;                /* 0x7CC: guest pointer */
    GuestVec3d groundPos;           /* 0x7D0 */
    int32_t unk7E8;                 /* 0x7E8 */
    int32_t groundValid;            /* 0x7EC */
    float groundDist;               /* 0x7F0 */
    float groundUp[3];              /* 0x7F4 */
    uint32_t ai;                    /* 0x800: guest pointer (HumanAI *) */
    uint8_t unk804[4];
    GuestVec3d pathPrev;            /* 0x808 */
    GuestVec3d pathCur;             /* 0x820 */
    uint32_t bloodRef;              /* 0x838: guest pointer (Task **) */
    uint32_t dropRef;               /* 0x83C: guest pointer (Task **) */
    uint32_t voiceRef;              /* 0x840: guest pointer (Task **) */
    int32_t voiceTime;              /* 0x844 */
    int32_t missSoundTime;          /* 0x848 */
    uint32_t footstep;              /* 0x84C */
    int32_t textCount;              /* 0x850 */
    uint32_t texts[32];             /* 0x854: guest pointers (HumanText *) */
    uint8_t lines[32][0x21];        /* 0x8D4 */
    uint8_t scriptVars;             /* 0xCF4 */
    uint8_t dead;                   /* 0xCF5 */
    uint8_t active;                 /* 0xCF6: reference label vulnerable */
    uint8_t unkCF7;                 /* 0xCF7 */
} GuestHuman;
_Static_assert(sizeof(GuestHuman) == 0xCF8, "GuestHuman");
_Static_assert(offsetof(GuestHuman, pos) == 0x20, "GuestHuman.pos");
_Static_assert(offsetof(GuestHuman, anim) == 0x68, "GuestHuman.anim");
_Static_assert(offsetof(GuestHuman, motion) == 0x70, "GuestHuman.motion");
_Static_assert(offsetof(GuestHuman, matrix) == 0x78, "GuestHuman.matrix");
_Static_assert(offsetof(GuestHuman, radius) == 0xA0, "GuestHuman.radius");
_Static_assert(offsetof(GuestHuman, placePos) == 0xE0, "GuestHuman.placePos");
_Static_assert(offsetof(GuestHuman, yaw) == 0xF8, "GuestHuman.yaw");
_Static_assert(offsetof(GuestHuman, team) == 0xFC, "GuestHuman.team");
_Static_assert(offsetof(GuestHuman, modelName) == 0x100, "GuestHuman.modelName");
_Static_assert(offsetof(GuestHuman, prevInput) == 0x110, "GuestHuman.prevInput");
_Static_assert(offsetof(GuestHuman, input) == 0x1B0, "GuestHuman.input");
_Static_assert(offsetof(GuestHuman, inputLocked) == 0x250, "GuestHuman.inputLocked");
_Static_assert(offsetof(GuestHuman, damage) == 0x254, "GuestHuman.damage");
_Static_assert(offsetof(GuestHuman, sm) == 0x2EC, "GuestHuman.sm");
_Static_assert(offsetof(GuestHuman, animSlots) == 0x338, "GuestHuman.animSlots");
_Static_assert(offsetof(GuestHuman, deadState) == 0x33C, "GuestHuman.deadState");
_Static_assert(offsetof(GuestHuman, crouch) == 0x33D, "GuestHuman.crouch");
_Static_assert(offsetof(GuestHuman, ammo) == 0x340, "GuestHuman.ammo");
_Static_assert(offsetof(GuestHuman, ammoList) == 0x340, "GuestHuman.ammoList");
_Static_assert(offsetof(GuestHuman, weapons) == 0x4C4, "GuestHuman.weapons");
_Static_assert(offsetof(GuestHuman, weaponReady) == 0x4D0, "GuestHuman.weaponReady");
_Static_assert(offsetof(GuestHuman, fire) == 0x4D1, "GuestHuman.fire");
_Static_assert(offsetof(GuestHuman, altFire) == 0x4D2, "GuestHuman.altFire");
_Static_assert(offsetof(GuestHuman, fired) == 0x4D3, "GuestHuman.fired");
_Static_assert(offsetof(GuestHuman, aimError) == 0x4D4, "GuestHuman.aimError");
_Static_assert(offsetof(GuestHuman, grenadeTicking) == 0x4D8, "GuestHuman.grenadeTicking");
_Static_assert(offsetof(GuestHuman, view) == 0x4EC, "GuestHuman.view");
_Static_assert(offsetof(GuestHuman, camMode) == 0x4F0, "GuestHuman.camMode");
_Static_assert(offsetof(GuestHuman, rotX) == 0x4F8, "GuestHuman.rotX");
_Static_assert(offsetof(GuestHuman, baseX) == 0x4FC, "GuestHuman.baseX");
_Static_assert(offsetof(GuestHuman, rotY) == 0x500, "GuestHuman.rotY");
_Static_assert(offsetof(GuestHuman, baseY) == 0x504, "GuestHuman.baseY");
_Static_assert(offsetof(GuestHuman, rotZ) == 0x508, "GuestHuman.rotZ");
_Static_assert(offsetof(GuestHuman, baseZ) == 0x50C, "GuestHuman.baseZ");
_Static_assert(offsetof(GuestHuman, frozenView) == 0x510, "GuestHuman.frozenView");
_Static_assert(offsetof(GuestHuman, boneOffset) == 0x514, "GuestHuman.boneOffset");
_Static_assert(offsetof(GuestHuman, delta) == 0x520, "GuestHuman.delta");
_Static_assert(offsetof(GuestHuman, exactMotion) == 0x52C, "GuestHuman.exactMotion");
_Static_assert(offsetof(GuestHuman, unk530) == 0x530, "GuestHuman.unk530");
_Static_assert(offsetof(GuestHuman, animEvent) == 0x534, "GuestHuman.animEvent");
_Static_assert(offsetof(GuestHuman, look) == 0x64C, "GuestHuman.look");
_Static_assert(offsetof(GuestHuman, unk650) == 0x650, "GuestHuman.unk650");
_Static_assert(offsetof(GuestHuman, vel) == 0x664, "GuestHuman.vel");
_Static_assert(offsetof(GuestHuman, push) == 0x670, "GuestHuman.push");
_Static_assert(offsetof(GuestHuman, slide) == 0x67C, "GuestHuman.slide");
_Static_assert(offsetof(GuestHuman, outVel) == 0x688, "GuestHuman.outVel");
_Static_assert(offsetof(GuestHuman, collisionDisabled) == 0x694, "GuestHuman.collisionDisabled");
_Static_assert(offsetof(GuestHuman, ground) == 0x6A0, "GuestHuman.ground");
_Static_assert(offsetof(GuestHuman, groundDistance) == 0x710, "GuestHuman.groundDistance");
_Static_assert(offsetof(GuestHuman, slopeAngle) == 0x718, "GuestHuman.slopeAngle");
_Static_assert(offsetof(GuestHuman, roofDistance) == 0x720, "GuestHuman.roofDistance");
_Static_assert(offsetof(GuestHuman, movePos) == 0x728, "GuestHuman.movePos");
_Static_assert(offsetof(GuestHuman, moveMatrix) == 0x734, "GuestHuman.moveMatrix");
_Static_assert(offsetof(GuestHuman, moveAngle) == 0x75C, "GuestHuman.moveAngle");
_Static_assert(offsetof(GuestHuman, groundRef) == 0x768, "GuestHuman.groundRef");
_Static_assert(offsetof(GuestHuman, attach) == 0x76C, "GuestHuman.attach");
_Static_assert(offsetof(GuestHuman, attachPos) == 0x770, "GuestHuman.attachPos");
_Static_assert(offsetof(GuestHuman, attachMatrix) == 0x788, "GuestHuman.attachMatrix");
_Static_assert(offsetof(GuestHuman, attachedRef) == 0x7B0, "GuestHuman.attachedRef");
_Static_assert(offsetof(GuestHuman, climbRef) == 0x7B4, "GuestHuman.climbRef");
_Static_assert(offsetof(GuestHuman, useActive) == 0x7B8, "GuestHuman.useActive");
_Static_assert(offsetof(GuestHuman, useEnded) == 0x7B9, "GuestHuman.useEnded");
_Static_assert(offsetof(GuestHuman, index) == 0x7C0, "GuestHuman.index");
_Static_assert(offsetof(GuestHuman, deleteMe) == 0x7C8, "GuestHuman.deleteMe");
_Static_assert(offsetof(GuestHuman, shadow) == 0x7CC, "GuestHuman.shadow");
_Static_assert(offsetof(GuestHuman, groundPos) == 0x7D0, "GuestHuman.groundPos");
_Static_assert(offsetof(GuestHuman, groundValid) == 0x7EC, "GuestHuman.groundValid");
_Static_assert(offsetof(GuestHuman, groundUp) == 0x7F4, "GuestHuman.groundUp");
_Static_assert(offsetof(GuestHuman, ai) == 0x800, "GuestHuman.ai");
_Static_assert(offsetof(GuestHuman, pathPrev) == 0x808, "GuestHuman.pathPrev");
_Static_assert(offsetof(GuestHuman, pathCur) == 0x820, "GuestHuman.pathCur");
_Static_assert(offsetof(GuestHuman, voiceTime) == 0x844, "GuestHuman.voiceTime");
_Static_assert(offsetof(GuestHuman, footstep) == 0x84C, "GuestHuman.footstep");
_Static_assert(offsetof(GuestHuman, textCount) == 0x850, "GuestHuman.textCount");
_Static_assert(offsetof(GuestHuman, texts) == 0x854, "GuestHuman.texts");
_Static_assert(offsetof(GuestHuman, lines) == 0x8D4, "GuestHuman.lines");
_Static_assert(offsetof(GuestHuman, scriptVars) == 0xCF4, "GuestHuman.scriptVars");
_Static_assert(offsetof(GuestHuman, dead) == 0xCF5, "GuestHuman.dead");
_Static_assert(offsetof(GuestHuman, active) == 0xCF6, "GuestHuman.active");

/* humanplayer/humanplayertypes.h HumanPlayer guest layout (0xDF0): a Human
 * with the player's body and weapon state machines and the ladder/zipline
 * movement state. */
typedef struct GuestHumanPlayer {
    GuestHuman human;               /* 0x000 */
    GuestHumanSM weapon;            /* 0xCF8: weapon state machine */
    uint8_t weaponLock;             /* 0xD44 */
    uint8_t weaponToggle;           /* 0xD45 */
    uint8_t unkD46[2];              /* 0xD46 */
    int32_t cycleIndex;             /* 0xD48 */
    int32_t nextWeapon;             /* 0xD4C */
    int32_t weaponCategory;         /* 0xD50 */
    int32_t weaponCycle;            /* 0xD54 */
    int32_t weaponAnim;             /* 0xD58 */
    int32_t weaponAnimReq;          /* 0xD5C */
    int32_t actionFrames;           /* 0xD60: shown as a bar */
    int32_t actionFrame;            /* 0xD64 */
    uint8_t showBar;                /* 0xD68 */
    uint8_t unkD69[3];
    int32_t medipackDelay;          /* 0xD6C */
    uint32_t actionSound;           /* 0xD70: guest pointer */
    int32_t useStage;               /* 0xD74 */
    uint8_t ladderEnter;            /* 0xD78 */
    uint8_t onLadder;               /* 0xD79 */
    uint8_t ladderLeave;            /* 0xD7A */
    uint8_t ladderFromTop;          /* 0xD7B */
    int32_t ladderTop;              /* 0xD7C */
    int32_t ladderPos;              /* 0xD80 */
    int32_t ladderDir;              /* 0xD84 */
    float ladderStep;               /* 0xD88 */
    int32_t ladderSound;            /* 0xD8C */
    uint8_t unkD90;                 /* 0xD90 */
    uint8_t unkD91;                 /* 0xD91 */
    uint8_t unkD92;                 /* 0xD92 */
    uint8_t wireEnter;              /* 0xD93 */
    uint8_t onWire;                 /* 0xD94 */
    uint8_t unkD95[3];
    float wireStep;                 /* 0xD98 */
    int32_t wireSound;              /* 0xD9C */
    uint8_t ziplineEnter;           /* 0xDA0 */
    uint8_t onZipline;              /* 0xDA1 */
    uint8_t unkDA2[2];
    float ziplineDir[3];            /* 0xDA4 */
    float ziplineSpeed;             /* 0xDB0 */
    uint32_t ziplineSound;          /* 0xDB4: guest pointer */
    uint8_t unkDB8[4];
    uint32_t unkDBC;                /* 0xDBC: guest pointer (Task **) */
    float earFade;                  /* 0xDC0: reference label unkDC0 */
    int32_t earSound;               /* 0xDC4 */
    float earLevel;                 /* 0xDC8 */
    float hitFlash[4];              /* 0xDCC */
    float flash;                    /* 0xDDC */
    int32_t fenceTimer;             /* 0xDE0 */
    uint32_t savedWeapon;           /* 0xDE4: guest pointer (Task *) */
    uint32_t attacker;              /* 0xDE8: guest pointer (Task **) */
    uint8_t unkDEC[4];              /* 0xDEC */
} GuestHumanPlayer;
_Static_assert(sizeof(GuestHumanPlayer) == 0xDF0, "GuestHumanPlayer");
_Static_assert(offsetof(GuestHumanPlayer, human) == 0x000, "GuestHumanPlayer.human");
_Static_assert(offsetof(GuestHumanPlayer, weapon) == 0xCF8, "GuestHumanPlayer.weapon");
_Static_assert(offsetof(GuestHumanPlayer, weaponToggle) == 0xD45, "GuestHumanPlayer.weaponToggle");
_Static_assert(offsetof(GuestHumanPlayer, cycleIndex) == 0xD48, "GuestHumanPlayer.cycleIndex");
_Static_assert(offsetof(GuestHumanPlayer, actionSound) == 0xD70, "GuestHumanPlayer.actionSound");
_Static_assert(offsetof(GuestHumanPlayer, ladderEnter) == 0xD78, "GuestHumanPlayer.ladderEnter");
_Static_assert(offsetof(GuestHumanPlayer, onWire) == 0xD94, "GuestHumanPlayer.onWire");
_Static_assert(offsetof(GuestHumanPlayer, ziplineDir) == 0xDA4, "GuestHumanPlayer.ziplineDir");
_Static_assert(offsetof(GuestHumanPlayer, earFade) == 0xDC0, "GuestHumanPlayer.earFade");
_Static_assert(offsetof(GuestHumanPlayer, hitFlash) == 0xDCC, "GuestHumanPlayer.hitFlash");
_Static_assert(offsetof(GuestHumanPlayer, fenceTimer) == 0xDE0, "GuestHumanPlayer.fenceTimer");
_Static_assert(offsetof(GuestHumanPlayer, savedWeapon) == 0xDE4, "GuestHumanPlayer.savedWeapon");

/* sound/soundtypes.h SoundFindArg guest layout (8 bytes). */
typedef struct GuestSoundFindArg {
    uint32_t name;                  /* guest pointer (const char *) */
    uint32_t found;                 /* guest pointer (Task *) */
} GuestSoundFindArg;
_Static_assert(sizeof(GuestSoundFindArg) == 8, "GuestSoundFindArg");
_Static_assert(offsetof(GuestSoundFindArg, name) == 0, "GuestSoundFindArg.name");
_Static_assert(offsetof(GuestSoundFindArg, found) == 4, "GuestSoundFindArg.found");

/* define/definetypes.h SoundDefGraph guest layout (0x188). */
typedef struct GuestSoundDefGraph {
    uint8_t prefix0[0x34];
    uint32_t pitch;                 /* 0x34: float bits (sound parameter pitch) */
    uint8_t unk38[0xD4 - 0x38];
    uint8_t isDef;                  /* 0xD4 */
    uint8_t stop;                   /* 0xD5 */
    uint8_t padD6[2];
    uint8_t definitionData[0x140 - 0xD8];
    char name[0x20];                /* 0x140 */
    char sample[0x20];              /* 0x160 */
    int32_t bucket;                 /* 0x180 */
    int32_t hash;                   /* 0x184 */
} GuestSoundDefGraph;
_Static_assert(sizeof(GuestSoundDefGraph) == 0x188, "GuestSoundDefGraph");
_Static_assert(offsetof(GuestSoundDefGraph, pitch) == 0x34, "GuestSoundDefGraph.pitch");
_Static_assert(offsetof(GuestSoundDefGraph, isDef) == 0xD4, "GuestSoundDefGraph.isDef");
_Static_assert(offsetof(GuestSoundDefGraph, stop) == 0xD5, "GuestSoundDefGraph.stop");
_Static_assert(offsetof(GuestSoundDefGraph, name) == 0x140, "GuestSoundDefGraph.name");

/* define/define.h SoundDefSound guest layout (0x130). */
typedef struct GuestSoundDefSound {
    uint8_t prefix0[0xCC];
    uint32_t pitch;                 /* 0xCC: float bits */
    uint8_t unkD0[0xDD - 0xD0];
    uint8_t isDef;                  /* 0xDD */
    uint8_t stop;                   /* 0xDE */
    char name[0x20];                /* 0xDF */
    uint8_t tail[0x130 - (0xDF + 0x20)];
} GuestSoundDefSound;
_Static_assert(sizeof(GuestSoundDefSound) == 0x130, "GuestSoundDefSound");
_Static_assert(offsetof(GuestSoundDefSound, pitch) == 0xCC, "GuestSoundDefSound.pitch");
_Static_assert(offsetof(GuestSoundDefSound, isDef) == 0xDD, "GuestSoundDefSound.isDef");
_Static_assert(offsetof(GuestSoundDefSound, stop) == 0xDE, "GuestSoundDefSound.stop");
_Static_assert(offsetof(GuestSoundDefSound, name) == 0xDF, "GuestSoundDefSound.name");

/* define/define.h SoundDefTriggerOnce guest layout (0x138). */
typedef struct GuestSoundDefTriggerOnce {
    uint8_t prefix0[0xC0];
    uint32_t pitch;                 /* 0xC0: float bits */
    uint8_t unkC4[0xE2 - 0xC4];
    uint8_t isDef;                  /* 0xE2 */
    char name[0x20];                /* 0xE3 */
    char sample[0x20];              /* 0x103 */
    uint8_t active;                 /* 0x123 */
    uint8_t stop;                   /* 0x124 */
    uint8_t tail[0x138 - 0x125];
} GuestSoundDefTriggerOnce;
_Static_assert(sizeof(GuestSoundDefTriggerOnce) == 0x138, "GuestSoundDefTriggerOnce");
_Static_assert(offsetof(GuestSoundDefTriggerOnce, pitch) == 0xC0, "GuestSoundDefTriggerOnce.pitch");
_Static_assert(offsetof(GuestSoundDefTriggerOnce, isDef) == 0xE2, "GuestSoundDefTriggerOnce.isDef");
_Static_assert(offsetof(GuestSoundDefTriggerOnce, name) == 0xE3, "GuestSoundDefTriggerOnce.name");
_Static_assert(offsetof(GuestSoundDefTriggerOnce, stop) == 0x124, "GuestSoundDefTriggerOnce.stop");

/* tagitem/tagitem.h TagItem guest layout (0x224; value starts at 0x124). */
typedef struct GuestTagItem {
    uint8_t taskPrefix[0x20];
    char name[0x100];               /* 0x20 */
    uint32_t paramType;             /* 0x120: guest pointer */
    union {
        int32_t i;
        float f;
        char s[0x100];
    } value;                        /* 0x124 */
} GuestTagItem;
_Static_assert(sizeof(GuestTagItem) == 0x224, "GuestTagItem");
_Static_assert(offsetof(GuestTagItem, name) == 0x20, "GuestTagItem.name");
_Static_assert(offsetof(GuestTagItem, paramType) == 0x120, "GuestTagItem.paramType");
_Static_assert(offsetof(GuestTagItem, value) == 0x124, "GuestTagItem.value");

/* graphnode/graphnodetypes.h Graph guest layout (0x80). */
typedef struct GuestGraph {
    uint8_t taskPrefix[0x1C];
    uint16_t taskType;              /* 0x1C */
    uint8_t taskTail[2];
    uint32_t field20[6];            /* 0x20 */
    uint8_t pad38[0x50 - 0x38];
    int32_t id;                     /* 0x50 */
    int32_t field54;                /* 0x54 */
    int32_t capacity;               /* 0x58 */
    int32_t nodeCount;              /* 0x5C */
    int32_t linkCount;              /* 0x60 */
    uint8_t field64;                /* 0x64 */
    uint8_t field65;                /* 0x65 */
    uint8_t field66;                /* 0x66 */
    uint8_t field67;                /* 0x67 */
    uint8_t field68;                /* 0x68 */
    uint8_t field69;                /* 0x69 */
    uint8_t pad6A[2];
    uint32_t nodes;                 /* 0x6C: guest pointer */
    uint32_t listPrev;              /* 0x70 */
    uint32_t listNext;              /* 0x74 */
    uint32_t listHead;              /* 0x78 */
    uint32_t field7c;               /* 0x7C */
} GuestGraph;
_Static_assert(sizeof(GuestGraph) == 0x80, "GuestGraph");
_Static_assert(offsetof(GuestGraph, taskType) == 0x1C, "GuestGraph.taskType");
_Static_assert(offsetof(GuestGraph, capacity) == 0x58, "GuestGraph.capacity");
_Static_assert(offsetof(GuestGraph, linkCount) == 0x60, "GuestGraph.linkCount");
_Static_assert(offsetof(GuestGraph, nodes) == 0x6C, "GuestGraph.nodes");
_Static_assert(offsetof(GuestGraph, listPrev) == 0x70, "GuestGraph.listPrev");

/* widget/widgettypes.h Cursor guest layout (0x40). */
typedef struct GuestCursor {
    uint8_t taskPrefix[0x20];
    uint32_t owner;                 /* 0x20 */
    int32_t x;                      /* 0x24 */
    int32_t y;                      /* 0x28 */
    int32_t hotX;                   /* 0x2C */
    int32_t hotY;                   /* 0x30 */
    uint32_t sprite;                /* 0x34 */
    int32_t prevButtons;            /* 0x38 */
    int32_t buttons;                /* 0x3C */
} GuestCursor;
_Static_assert(sizeof(GuestCursor) == 0x40, "GuestCursor");
_Static_assert(offsetof(GuestCursor, owner) == 0x20, "GuestCursor.owner");
_Static_assert(offsetof(GuestCursor, x) == 0x24, "GuestCursor.x");
_Static_assert(offsetof(GuestCursor, y) == 0x28, "GuestCursor.y");
_Static_assert(offsetof(GuestCursor, hotX) == 0x2C, "GuestCursor.hotX");
_Static_assert(offsetof(GuestCursor, hotY) == 0x30, "GuestCursor.hotY");
_Static_assert(offsetof(GuestCursor, sprite) == 0x34, "GuestCursor.sprite");
_Static_assert(offsetof(GuestCursor, prevButtons) == 0x38, "GuestCursor.prevButtons");
_Static_assert(offsetof(GuestCursor, buttons) == 0x3C, "GuestCursor.buttons");

/* haze/hazetypes.h RigidDynCubeObj guest layout (0xF0). */
typedef struct GuestRigidDynCubeObj {
    GuestTask task;                 /* 0x00 */
    union {
        GuestVec3d pos;             /* 0x20 */
        uint32_t posWords[6];       /* 0x20: same three doubles as dwords */
    };
    uint8_t unk38[0x10];            /* 0x38 */
    int32_t unk48;                  /* 0x48 */
    uint8_t unk4C[0x14];            /* 0x4C */
    int32_t inSector;               /* 0x60 */
    int32_t unk64;                  /* 0x64 */
    uint32_t world;                 /* 0x68: guest pointer */
    uint32_t model;                 /* 0x6C: guest pointer */
    Matrix matrix;                  /* 0x70 */
    float scale[3];                 /* 0x98 */
    int32_t lod;                    /* 0xA4 */
    float rgb[2][3];                /* 0xA8 */
    int32_t unkC0[5];               /* 0xC0 */
    int32_t unkD4;                  /* 0xD4 */
    int32_t unkD8;                  /* 0xD8 */
    uint32_t lightmapRefs;          /* 0xDC: guest pointer */
    int32_t unkE0;                  /* 0xE0 */
    int32_t unkE4;                  /* 0xE4 */
    uint32_t attached;              /* 0xE8: Task * */
    int32_t hidden;                 /* 0xEC */
} GuestRigidDynCubeObj;
_Static_assert(sizeof(GuestRigidDynCubeObj) == 0xF0, "GuestRigidDynCubeObj");
_Static_assert(offsetof(GuestRigidDynCubeObj, task) == 0x00, "GuestRigidDynCubeObj.task");
_Static_assert(offsetof(GuestRigidDynCubeObj, pos) == 0x20, "GuestRigidDynCubeObj.pos");
_Static_assert(offsetof(GuestRigidDynCubeObj, matrix) == 0x70, "GuestRigidDynCubeObj.matrix");
_Static_assert(offsetof(GuestRigidDynCubeObj, attached) == 0xE8, "GuestRigidDynCubeObj.attached");
_Static_assert(offsetof(GuestRigidDynCubeObj, hidden) == 0xEC, "GuestRigidDynCubeObj.hidden");

/* vehicle/vehicletypes.h Car partial guest layout. */
typedef struct GuestCar {
    GuestRigidDynCubeObj object;    /* 0x000 */
    uint8_t pad0F0[0x928 - 0x0F0];
    uint8_t doorVarString[0x50];    /* 0x928 */
} GuestCar;
_Static_assert(offsetof(GuestCar, object) == 0x000, "GuestCar.object");
_Static_assert(offsetof(GuestCar, doorVarString) == 0x928, "GuestCar.doorVarString");


/* sector/sectortypes.h Sector guest layout (0x148). */
typedef struct GuestSector {
    GuestRigidDynCubeObj obj;       /* 0x000 */
    GuestVec3d offset;              /* 0x0F0 */
    Matrix local;                   /* 0x108 */
    GuestPool objects;              /* 0x130 */
} GuestSector;
_Static_assert(sizeof(GuestSector) == 0x148, "GuestSector");
_Static_assert(offsetof(GuestSector, offset) == 0xF0, "GuestSector.offset");
_Static_assert(offsetof(GuestSector, local) == 0x108, "GuestSector.local");
_Static_assert(offsetof(GuestSector, objects) == 0x130, "GuestSector.objects");

/* door/door.h Door guest layout (0x328). */
typedef struct GuestDoor {
    GuestRigidDynCubeObj obj;       /* 0x000 */
    GuestVec3d place;               /* 0x0F0 */
    float slide[2];                 /* 0x108 */
    Matrix base;                    /* 0x110 */
    float slidePos;                 /* 0x138 */
    uint8_t pickable;               /* 0x13C */
    uint8_t unk13D[3];
    float openAngle;                /* 0x140 */
    float openTime;                 /* 0x144 */
    uint8_t model[0x10];            /* 0x148 */
    uint8_t sounds[3][0x10];        /* 0x158 */
    float angleTarget;              /* 0x188 */
    float angle;                    /* 0x18C */
    float slideTarget;              /* 0x190 */
    float slideLen;                 /* 0x194 */
    uint8_t isLocked;               /* 0x198 */
    uint8_t isOpen;                 /* 0x199 */
    uint8_t isClosed;               /* 0x19A */
    uint8_t isLastOpen;             /* 0x19B */
    uint8_t isLastClosed;           /* 0x19C */
    uint8_t isPicked;               /* 0x19D */
    uint8_t registered;             /* 0x19E */
    uint8_t unk19F;
    uint8_t openExpr[0x50];         /* 0x1A0: VarString */
    uint8_t closeExpr[0x50];        /* 0x1F0: VarString */
    uint8_t lockExpr[0x50];         /* 0x240: VarString */
    uint8_t opening;                /* 0x290 */
    uint8_t unk291[3];
    float pickTime;                 /* 0x294 */
    int32_t openTicks;              /* 0x298 */
    Matrix lastMatrix;              /* 0x29C */
    uint8_t unk2C4[4];
    GuestVec3d lastPos;             /* 0x2C8 */
    uint32_t moveSound;             /* 0x2E0: Task * */
    int32_t unk2E4;
    GuestVec3d offset;              /* 0x2E8 */
    Matrix local;                   /* 0x300 */
} GuestDoor;
_Static_assert(sizeof(GuestDoor) == 0x328, "GuestDoor");
_Static_assert(offsetof(GuestDoor, obj) == 0x00, "GuestDoor.obj");
_Static_assert(offsetof(GuestDoor, pickable) == 0x13C, "GuestDoor.pickable");
_Static_assert(offsetof(GuestDoor, openAngle) == 0x140, "GuestDoor.openAngle");
_Static_assert(offsetof(GuestDoor, sounds) == 0x158, "GuestDoor.sounds");
_Static_assert(offsetof(GuestDoor, isLocked) == 0x198, "GuestDoor.isLocked");
_Static_assert(offsetof(GuestDoor, isOpen) == 0x199, "GuestDoor.isOpen");
_Static_assert(offsetof(GuestDoor, isClosed) == 0x19A, "GuestDoor.isClosed");
_Static_assert(offsetof(GuestDoor, openExpr) == 0x1A0, "GuestDoor.openExpr");
_Static_assert(offsetof(GuestDoor, closeExpr) == 0x1F0, "GuestDoor.closeExpr");
_Static_assert(offsetof(GuestDoor, lockExpr) == 0x240, "GuestDoor.lockExpr");
_Static_assert(offsetof(GuestDoor, opening) == 0x290, "GuestDoor.opening");
_Static_assert(offsetof(GuestDoor, pickTime) == 0x294, "GuestDoor.pickTime");
_Static_assert(offsetof(GuestDoor, openTicks) == 0x298, "GuestDoor.openTicks");
_Static_assert(offsetof(GuestDoor, lastMatrix) == 0x29C, "GuestDoor.lastMatrix");
_Static_assert(offsetof(GuestDoor, lastPos) == 0x2C8, "GuestDoor.lastPos");
_Static_assert(offsetof(GuestDoor, moveSound) == 0x2E0, "GuestDoor.moveSound");

/* door/doortypes.h Cabinet guest layout (0x138). */
typedef struct GuestCabinet {
    GuestRigidDynCubeObj obj;       /* 0x000 */
    GuestVec3d place;               /* 0x0F0 */
    float yaw;                      /* 0x108 */
    uint8_t model[0x10];            /* 0x10C */
    uint8_t opening;                /* 0x11C */
    uint8_t closing;                /* 0x11D */
    uint8_t reset;                  /* 0x11E */
    uint8_t inUse;                  /* 0x11F */
    uint8_t lastInUse;              /* 0x120 */
    uint8_t unk121[3];
    int32_t useTick;                /* 0x124 */
    uint8_t searched;               /* 0x128 */
    uint8_t registered;             /* 0x129 */
    uint8_t unk12A[2];
    float searchTime;               /* 0x12C */
    uint8_t moving;                 /* 0x130 */
    uint8_t tail[7];                /* 0x131 */
} GuestCabinet;
_Static_assert(sizeof(GuestCabinet) == 0x138, "GuestCabinet");
_Static_assert(offsetof(GuestCabinet, obj) == 0x00, "GuestCabinet.obj");
_Static_assert(offsetof(GuestCabinet, place) == 0xF0, "GuestCabinet.place");
_Static_assert(offsetof(GuestCabinet, opening) == 0x11C, "GuestCabinet.opening");
_Static_assert(offsetof(GuestCabinet, closing) == 0x11D, "GuestCabinet.closing");
_Static_assert(offsetof(GuestCabinet, reset) == 0x11E, "GuestCabinet.reset");
_Static_assert(offsetof(GuestCabinet, inUse) == 0x11F, "GuestCabinet.inUse");
_Static_assert(offsetof(GuestCabinet, useTick) == 0x124, "GuestCabinet.useTick");
_Static_assert(offsetof(GuestCabinet, searched) == 0x128, "GuestCabinet.searched");
_Static_assert(offsetof(GuestCabinet, moving) == 0x130, "GuestCabinet.moving");

typedef struct GuestCabinetUseArg {
    uint8_t unk0[0x24];
    int32_t close;                  /* 0x24 */
} GuestCabinetUseArg;
_Static_assert(offsetof(GuestCabinetUseArg, close) == 0x24, "GuestCabinetUseArg.close");

/* vehicle/condsound.c ConditionalSound guest layout (0x128). */
typedef struct GuestConditionalSound {
    GuestTask task;                 /* 0x00 */
    uint8_t cond[0x88];             /* 0x20: VarString and reserved state */
    uint8_t isPlaying;              /* 0xA8 */
    uint8_t enabled;                /* 0xA9 */
    uint8_t padAA[6];               /* 0xAA */
    uint8_t isRun;                  /* 0xB0 */
    uint8_t isLastRun;              /* 0xB1 */
    uint8_t playing;                /* 0xB2 */
    uint8_t tail[0x120 - 0xB3];
    uint32_t trigger;               /* 0x120 */
    uint8_t field124;               /* 0x124 */
    uint8_t pad125[3];
} GuestConditionalSound;
_Static_assert(sizeof(GuestConditionalSound) == 0x128, "GuestConditionalSound");
_Static_assert(offsetof(GuestConditionalSound, cond) == 0x20, "GuestConditionalSound.cond");
_Static_assert(offsetof(GuestConditionalSound, isRun) == 0xB0, "GuestConditionalSound.isRun");
_Static_assert(offsetof(GuestConditionalSound, isLastRun) == 0xB1, "GuestConditionalSound.isLastRun");
_Static_assert(offsetof(GuestConditionalSound, trigger) == 0x120, "GuestConditionalSound.trigger");

/* model/modeltypes.h ModelLod -> Mesh -> MeshHeader guest layouts. */
typedef struct GuestModelLod {
    uint8_t nodePrefix[0x8];
    uint32_t name;                  /* 0x08 */
    uint32_t mesh;                  /* 0x0C */
    uint32_t textures;              /* 0x10 */
    uint32_t texinfo;               /* 0x14 */
    int32_t count;                  /* 0x18 */
} GuestModelLod;
_Static_assert(sizeof(GuestModelLod) == 0x1C, "GuestModelLod");
_Static_assert(offsetof(GuestModelLod, mesh) == 0x0C, "GuestModelLod.mesh");

typedef struct GuestMesh {
    uint8_t nodePrefix[0x8];
    uint32_t res;                   /* 0x08 */
    uint32_t header;                /* 0x0C */
    int32_t animCount;              /* 0x10 */
    uint32_t anims;                 /* 0x14 */
} GuestMesh;
_Static_assert(offsetof(GuestMesh, header) == 0x0C, "GuestMesh.header");
_Static_assert(offsetof(GuestMesh, animCount) == 0x10, "GuestMesh.animCount");
_Static_assert(offsetof(GuestMesh, anims) == 0x14, "GuestMesh.anims");

typedef struct GuestMeshHeader {
    uint8_t prefix0[0x30];
    float center[3];                /* 0x30 */
    uint32_t sphereBits;            /* 0x3C: float bits, read through uint32 in the body */
    uint8_t unk40[0x7C - 0x40];
    int16_t vertexCount;            /* 0x7C */
    int16_t attachCount;            /* 0x7E */
    uint8_t unk80[8];
    uint32_t verts;                 /* 0x88 */
    uint32_t attach;                /* 0x8C */
} GuestMeshHeader;
_Static_assert(sizeof(GuestMeshHeader) == 0x90, "GuestMeshHeader");
_Static_assert(offsetof(GuestMeshHeader, center) == 0x30, "GuestMeshHeader.center");
_Static_assert(offsetof(GuestMeshHeader, sphereBits) == 0x3C, "GuestMeshHeader.sphereBits");
_Static_assert(offsetof(GuestMeshHeader, vertexCount) == 0x7C, "GuestMeshHeader.vertexCount");
_Static_assert(offsetof(GuestMeshHeader, attachCount) == 0x7E, "GuestMeshHeader.attachCount");
_Static_assert(offsetof(GuestMeshHeader, attach) == 0x8C, "GuestMeshHeader.attach");

/* humanai/humanaitypes.h AITarget guest layout (0x130). */
typedef struct GuestAITarget {
    uint8_t prefix0[0x10];
    uint32_t humans[32];            /* 0x10: Task * */
    int32_t states[32];             /* 0x90 */
    uint8_t pos[24];                /* 0x110: Vec3d */
    int32_t count;                  /* 0x128 */
    int32_t removed;                /* 0x12C */
} GuestAITarget;
_Static_assert(sizeof(GuestAITarget) == 0x130, "GuestAITarget");
_Static_assert(offsetof(GuestAITarget, humans) == 0x10, "GuestAITarget.humans");
_Static_assert(offsetof(GuestAITarget, states) == 0x90, "GuestAITarget.states");
_Static_assert(offsetof(GuestAITarget, count) == 0x128, "GuestAITarget.count");

/* humanai/humanaitypes.h HumanAI guest layout (0x3ED0), Task at 0x00 and AIView at 0x20. */
typedef struct GuestHumanAI {
    uint8_t pad14[0x14];
    uint32_t humanTask;             /* 0x14: Task *parent */
    uint8_t pad18[0x8];
    double viewPosX;                /* 0x20: AIView.pos.x */
    double viewPosY;                /* 0x28 */
    double viewPosZ;                /* 0x30 */
    uint8_t pad38[0x44];
    float viewView1;                /* 0x7C: AIView.view[1] */
    uint8_t pad80[0x8];
    float viewView4;                /* 0x88: AIView.view[4] */
    uint8_t pad8C[0x8];
    float viewView7;                /* 0x94: AIView.view[7] */
    uint8_t pad98[0x18];
    double viewLength;              /* 0xB0: AIView.length */
    uint8_t padB8[0x7D8];
    int32_t eventCounts5;           /* 0x890: eventCounts[5] */
    uint8_t pad894[0x10];
    int32_t eventCounts10;          /* 0x8A4 */
    int32_t eventCounts11;          /* 0x8A8 */
    int32_t eventCounts12;          /* 0x8AC */
    int32_t eventCounts13;          /* 0x8B0 */
    int32_t eventCounts14;          /* 0x8B4 */
    int32_t eventCounts15;          /* 0x8B8 */
    int32_t eventCounts16;          /* 0x8BC */
    uint8_t pad8C0[0x4];
    int32_t eventCounts18;          /* 0x8C4 */
    uint8_t pad8C8[0x4];
    int32_t eventCounts20;          /* 0x8CC */
    uint8_t pad8D0[0xC44];
    int32_t routeCount;             /* 0x1514 */
    uint8_t pad1518[0x2590];
    uint32_t target;                /* 0x3AA8: AITarget * */
    uint8_t pad3AAC[4];             /* 0x3AAC: targetSeen */
    uint32_t claim;                 /* 0x3AB0: Claim * */
    uint32_t alarmClaim;            /* 0x3AB4: Claim * */
    uint8_t pad3AB8[0x10];
    int32_t statGunId;              /* 0x3AC8 */
    uint8_t pad3ACC[0x9C];
    uint32_t graphId;               /* 0x3B68 */
    uint32_t graph;                 /* 0x3B6C: Graph * */
    uint8_t pad3B70[0x10C];
    uint32_t ctrl2;                 /* 0x3C7C: ctrl[2] */
    uint32_t ctrl3;                 /* 0x3C80: ctrl[3] */
    uint8_t pad3C84[0x8];
    uint32_t ctrl6;                 /* 0x3C8C: ctrl[6] */
    uint8_t pad3C90[0x4];
    uint32_t ctrl8;                 /* 0x3C94: ctrl[8] */
    uint8_t pad3C98[0x44];
    uint32_t ctrl26;                /* 0x3CDC: ctrl[26] */
    uint8_t pad3CE0[0x68];
    uint32_t unk3D48;               /* 0x3D48 */
    int32_t maxBurst;               /* 0x3D4C */
    int32_t maxTurns;               /* 0x3D50 */
    float evadeChance;              /* 0x3D54 */
    float lieChance;                /* 0x3D58 */
    uint8_t pad3D5C[0x4];
    float rollChance;               /* 0x3D60 */
    uint8_t pad3D64[0x4];
    float errorNear;                /* 0x3D68 */
    float errorFar;                 /* 0x3D6C */
    float burstMin;                 /* 0x3D70 */
    float burstRandom;              /* 0x3D74 */
    float guardMin;                 /* 0x3D78 */
    float guardRandom;              /* 0x3D7C */
    float shotDelayMin;             /* 0x3D80 */
    float shotDelayRandom;          /* 0x3D84 */
    uint8_t pad3D88[0x28];
    uint32_t closeRangeLow;         /* 0x3DB0: low dword of closeRange */
    uint32_t closeRangeHigh;        /* 0x3DB4: high dword of closeRange */
    double fallFlatRange;           /* 0x3DB8 */
    uint8_t pad3DC0[0x8];
    double aimSpeed;                /* 0x3DC8 */
    int32_t unk3DD0;                /* 0x3DD0 */
    uint32_t unk3DD4;               /* 0x3DD4 */
    uint8_t pad3DD8[0x4];
    int32_t unk3DDC;                /* 0x3DDC */
    uint8_t pad3DE0[0x4];
    uint32_t seen;                  /* 0x3DE4: AISeen * */
    int32_t followNode;             /* 0x3DE8 */
    int32_t targetNode;             /* 0x3DEC */
    uint8_t targetMoved;            /* 0x3DF0 */
    uint8_t reloadToggle;           /* 0x3DF1 */
    uint8_t pad3DF2[0x2];
    int32_t rollDir;                /* 0x3DF4 */
    int32_t nextEvade;              /* 0x3DF8 */
    uint8_t pad3DFC[0x84];
    double aimZ;                    /* 0x3E80: aim.z */
    uint8_t pad3E88[0x18];
    int32_t grid;                   /* 0x3EA0: NodeGrid * */
    int32_t gridX;                  /* 0x3EA4 */
    int32_t gridY;                  /* 0x3EA8 */
    uint8_t pad3EAC[0xC];
    double coverY;                  /* 0x3EB8: cover.y */
    double coverZ;                  /* 0x3EC0: cover.z */
    uint8_t tail3EC8[0x8];
} GuestHumanAI;
_Static_assert(offsetof(GuestHumanAI, humanTask) == 0x14, "GuestHumanAI.humanTask");
_Static_assert(offsetof(GuestHumanAI, target) == 0x3AA8, "GuestHumanAI.target");
_Static_assert(offsetof(GuestHumanAI, claim) == 0x3AB0, "GuestHumanAI.claim");
_Static_assert(offsetof(GuestHumanAI, alarmClaim) == 0x3AB4, "GuestHumanAI.alarmClaim");
_Static_assert(offsetof(GuestHumanAI, seen) == 0x3DE4, "GuestHumanAI.seen");
_Static_assert(offsetof(GuestHumanAI, grid) == 0x3EA0, "GuestHumanAI.grid");
_Static_assert(offsetof(GuestHumanAI, coverZ) == 0x3EC0, "GuestHumanAI.coverZ");

/* binocular/binoculartypes.h AIStationaryGun/DetectQuery partial views. */
typedef struct GuestAIStationaryGun {
    uint8_t taskPrefix[0x14];
    uint32_t parent;                /* 0x14: Task *parent */
    uint8_t pad18[0x8];
    double posX;                    /* 0x20: Task.pos.x */
    double posY;                    /* 0x28 */
    double posZ;                    /* 0x30 */
    uint8_t pad38[0x30];
    uint32_t unk68;                 /* 0x68 */
    uint32_t unk6C;                 /* 0x6C */
    uint8_t pad70[0x28];
    float unk98;                    /* 0x98 */
    float unk9C;                    /* 0x9C */
    float unkA0;                    /* 0xA0 */
    uint8_t padA4[0x4C];
    double baseX;                   /* 0xF0: base position x */
    double baseY;                   /* 0xF8 */
    double baseZ;                   /* 0x100 */
    float baseM0;                   /* 0x108: base matrix element 0 */
    float baseM1;                   /* 0x10C */
    float baseM2;                   /* 0x110 */
    float baseM3;                   /* 0x114 */
    float baseM4;                   /* 0x118 */
    float baseM5;                   /* 0x11C */
    float baseM6;                   /* 0x120 */
    float baseM7;                   /* 0x124 */
    float baseM8;                   /* 0x128 */
    int32_t unk12C;                 /* 0x12C */
    uint32_t owner;                 /* 0x130: carrier Task * */
    uint8_t pad134[0x84];
    int32_t unk1B8;                 /* 0x1B8 */
    float unk1BC;                   /* 0x1BC */
    float unk1C0;                   /* 0x1C0 */
    uint8_t pad1C4[0xC];
    int32_t unk1D0;                 /* 0x1D0 */
    int32_t unk1D4;                 /* 0x1D4 */
    uint8_t unk1D8;                 /* 0x1D8 */
    uint8_t pad1D9[0x3];
    float unk1DC;                   /* 0x1DC */
    uint8_t tail1E0[0x8];
} GuestAIStationaryGun;
_Static_assert(offsetof(GuestAIStationaryGun, parent) == 0x14, "GuestAIStationaryGun.parent");
_Static_assert(offsetof(GuestAIStationaryGun, baseX) == 0xF0, "GuestAIStationaryGun.baseX");
_Static_assert(offsetof(GuestAIStationaryGun, owner) == 0x130, "GuestAIStationaryGun.owner");
_Static_assert(offsetof(GuestAIStationaryGun, unk1DC) == 0x1DC, "GuestAIStationaryGun.unk1DC");

typedef struct GuestDetectQuery {
    uint8_t result;                 /* 0x00 */
    uint8_t pad01[7];
    uint32_t a;                     /* 0x08 */
    uint32_t b;                     /* 0x0C */
} GuestDetectQuery;
_Static_assert(offsetof(GuestDetectQuery, result) == 0x00, "GuestDetectQuery.result");
_Static_assert(offsetof(GuestDetectQuery, a) == 0x08, "GuestDetectQuery.a");
_Static_assert(offsetof(GuestDetectQuery, b) == 0x0C, "GuestDetectQuery.b");

/* statgun/statguntypes.h StatGun partial guest layout. */
typedef struct GuestStatGun {
    GuestRigidDynCubeObj obj;       /* 0x00 */
    GuestVec3d basePos;             /* 0xF0 */
    Matrix baseMatrix;              /* 0x108 */
    GuestVec3d relPos;              /* 0x130 */
    Matrix relMatrix;               /* 0x148 */
    GuestVec3d muzzlePos;           /* 0x170 */
    Matrix muzzleMatrix;            /* 0x188 */
    uint8_t model[0x10];            /* 0x1B0 */
    uint8_t weapon[0x20];           /* 0x1C0 */
    float maxPitch;                 /* 0x1E0 */
    float minPitch;                 /* 0x1E4 */
    float yawRange;                 /* 0x1E8 */
    int32_t ammo;                   /* 0x1EC */
    float recoilPitch;              /* 0x1F0 */
    float recoilYaw;                /* 0x1F4 */
    float pitch;                    /* 0x1F8 */
    float yaw;                      /* 0x1FC */
    float outPitch;                 /* 0x200 */
    float outYaw;                   /* 0x204 */
    uint32_t user;                  /* 0x208: carrier Human/Task pointer */
    uint32_t slots[3];              /* 0x20C: Task * */
    int32_t lastTick;               /* 0x218 */
    uint8_t used;                   /* 0x21C */
    uint8_t tail[0x220 - 0x21D];
} GuestStatGun;
_Static_assert(sizeof(GuestStatGun) == 0x220, "GuestStatGun");
_Static_assert(offsetof(GuestStatGun, basePos) == 0xF0, "GuestStatGun.basePos");
_Static_assert(offsetof(GuestStatGun, muzzlePos) == 0x170, "GuestStatGun.muzzlePos");
_Static_assert(offsetof(GuestStatGun, muzzleMatrix) == 0x188, "GuestStatGun.muzzleMatrix");
_Static_assert(offsetof(GuestStatGun, user) == 0x208, "GuestStatGun.user");
_Static_assert(offsetof(GuestStatGun, used) == 0x21C, "GuestStatGun.used");

typedef struct GuestAttachMsg {
    uint32_t h;                     /* 0x00 */
    uint8_t pad04[0x44 - 0x04];
    uint32_t unk44;                 /* 0x44 */
} GuestAttachMsg;
_Static_assert(offsetof(GuestAttachMsg, h) == 0x00, "GuestAttachMsg.h");
_Static_assert(offsetof(GuestAttachMsg, unk44) == 0x44, "GuestAttachMsg.unk44");

typedef struct GuestDetectMsg {
    uint8_t visible;                /* 0x00 */
    uint8_t pad01[7];
    uint32_t a;                     /* 0x08 */
    uint32_t b;                     /* 0x0C */
} GuestDetectMsg;
_Static_assert(offsetof(GuestDetectMsg, visible) == 0x00, "GuestDetectMsg.visible");
_Static_assert(offsetof(GuestDetectMsg, a) == 0x08, "GuestDetectMsg.a");
_Static_assert(offsetof(GuestDetectMsg, b) == 0x0C, "GuestDetectMsg.b");

/* sysmisc/sysmisctypes.h AIGraph route table guest layout. */
typedef struct GuestGraphStep {
    int32_t next;                   /* 0x00 */
    float dist;                     /* 0x04 */
} GuestGraphStep;
_Static_assert(sizeof(GuestGraphStep) == 0x08, "GuestGraphStep");
_Static_assert(offsetof(GuestGraphStep, next) == 0x00, "GuestGraphStep.next");
_Static_assert(offsetof(GuestGraphStep, dist) == 0x04, "GuestGraphStep.dist");

typedef struct GuestAIGraph {
    GuestGraph graph;               /* 0x00, size 0x80 */
    double eyeHeight;               /* 0x80 */
    double unk88;                   /* 0x88 */
    uint8_t aiTail[0xB8 - 0x90];
    uint32_t routes;                /* 0xB8: GraphStep[capacity][capacity] */
} GuestAIGraph;
_Static_assert(offsetof(GuestAIGraph, graph.capacity) == 0x58, "GuestAIGraph.capacity");
_Static_assert(offsetof(GuestAIGraph, routes) == 0xB8, "GuestAIGraph.routes");

/* Task movement message output: pos and matrix guest pointers. */
typedef struct GuestMoveArg {
    uint32_t pos;                   /* 0x00 */
    uint32_t matrix;                /* 0x04 */
} GuestMoveArg;
_Static_assert(sizeof(GuestMoveArg) == 0x08, "GuestMoveArg");
_Static_assert(offsetof(GuestMoveArg, pos) == 0x00, "GuestMoveArg.pos");
_Static_assert(offsetof(GuestMoveArg, matrix) == 0x04, "GuestMoveArg.matrix");

/* use/usequery.h UseQuery guest layout (0x88). */
typedef struct GuestUseQuery {
    uint32_t human;                 /* 0x00: Task * */
    int32_t unk4;                   /* 0x04 */
    GuestVec3d pos;                 /* 0x08 */
    Matrix matrix;                  /* 0x20 */
    uint8_t unk48[0x28];            /* 0x48 */
    float bestPitch;                /* 0x70 */
    float bestYaw;                  /* 0x74 */
    double range;                   /* 0x78 */
    uint32_t best;                  /* 0x80: Task * */
} GuestUseQuery;
_Static_assert(sizeof(GuestUseQuery) == 0x88, "GuestUseQuery");
_Static_assert(offsetof(GuestUseQuery, pos) == 0x08, "GuestUseQuery.pos");
_Static_assert(offsetof(GuestUseQuery, matrix) == 0x20, "GuestUseQuery.matrix");
_Static_assert(offsetof(GuestUseQuery, bestPitch) == 0x70, "GuestUseQuery.bestPitch");
_Static_assert(offsetof(GuestUseQuery, best) == 0x80, "GuestUseQuery.best");

/* use/nearquery.h NearQuery guest layout (0x28). */
typedef struct GuestNearQuery {
    GuestVec3d pos;                 /* 0x00 */
    double best;                    /* 0x18 */
    uint32_t found;                 /* 0x20: Task * */
} GuestNearQuery;
_Static_assert(sizeof(GuestNearQuery) == 0x28, "GuestNearQuery");
_Static_assert(offsetof(GuestNearQuery, best) == 0x18, "GuestNearQuery.best");
_Static_assert(offsetof(GuestNearQuery, found) == 0x20, "GuestNearQuery.found");

/* terrain/terraintypes.h Terrain partial guest layout (0xF00). */
typedef struct GuestTerrain {
    uint8_t prefix0[0x10];
    uint32_t roots[6];              /* 0x10: DynCubeNode * */
    uint8_t unk28[0xD18 - 0x28];
    uint32_t lists[9];              /* 0xD18: DynCubeObj *; list index is handler list + 1 */
    uint32_t materials[32];         /* 0xD3C: GameMaterial * */
    uint32_t textures;              /* 0xDBC */
    uint32_t unkDC0;
    uint32_t unkDC4;
    int32_t ready;                  /* 0xDC8 */
    uint8_t tail[0xF00 - 0xDCC];
} GuestTerrain;
_Static_assert(sizeof(GuestTerrain) == 0xF00, "GuestTerrain");
_Static_assert(offsetof(GuestTerrain, roots) == 0x10, "GuestTerrain.roots");
_Static_assert(offsetof(GuestTerrain, lists) == 0xD18, "GuestTerrain.lists");
_Static_assert(offsetof(GuestTerrain, materials) == 0xD3C, "GuestTerrain.materials");
_Static_assert(offsetof(GuestTerrain, textures) == 0xDBC, "GuestTerrain.textures");
_Static_assert(offsetof(GuestTerrain, ready) == 0xDC8, "GuestTerrain.ready");

/* terrain/terraintypes.h DynCubeObj intrusive list node fields and tree node. */
typedef struct GuestDynCubeObj {
    uint8_t prefix0[0x50];
    uint32_t node;                  /* 0x50: DynCubeNode * */
    uint32_t prev;                  /* 0x54 */
    uint32_t next;                  /* 0x58 */
} GuestDynCubeObj;
_Static_assert(offsetof(GuestDynCubeObj, node) == 0x50, "GuestDynCubeObj.node");
_Static_assert(offsetof(GuestDynCubeObj, prev) == 0x54, "GuestDynCubeObj.prev");
_Static_assert(offsetof(GuestDynCubeObj, next) == 0x58, "GuestDynCubeObj.next");

typedef struct GuestDynCubeNode {
    uint32_t size;                  /* 0x00 */
    int32_t child;                  /* 0x04 */
    uint32_t parent;                /* 0x08 */
    uint32_t children[8];           /* 0x0C */
    uint32_t objs;                  /* 0x2C: DynCubeObj * */
    uint8_t childMask;              /* 0x30 */
    uint8_t unk31[3];               /* 0x31 */
    int32_t tree;                   /* 0x34 */
    uint16_t mask;                  /* 0x38 */
    uint16_t subMask;               /* 0x3A */
    uint32_t unk3C;                 /* 0x3C */
} GuestDynCubeNode;
_Static_assert(sizeof(GuestDynCubeNode) == 0x40, "GuestDynCubeNode");
_Static_assert(offsetof(GuestDynCubeNode, objs) == 0x2C, "GuestDynCubeNode.objs");
_Static_assert(offsetof(GuestDynCubeNode, childMask) == 0x30, "GuestDynCubeNode.childMask");
_Static_assert(offsetof(GuestDynCubeNode, mask) == 0x38, "GuestDynCubeNode.mask");

/* glass/tba.c GenericTBA guest layout (US size 0x2A8). */
typedef struct GuestGenericTBA {
    uint8_t prefix0[0x239];
    uint8_t inUse;                  /* 0x239 */
    uint8_t lastInUse;              /* 0x23A */
    uint8_t unk23B;                 /* 0x23B */
    int32_t useTick;                /* 0x23C */
    uint8_t fields240[0x24A - 0x240];
    int16_t anim;                   /* 0x24A */
    uint8_t tail[0x2A8 - 0x24C];
} GuestGenericTBA;
_Static_assert(sizeof(GuestGenericTBA) == 0x2A8, "GuestGenericTBA");
_Static_assert(offsetof(GuestGenericTBA, inUse) == 0x239, "GuestGenericTBA.inUse");
_Static_assert(offsetof(GuestGenericTBA, useTick) == 0x23C, "GuestGenericTBA.useTick");
_Static_assert(offsetof(GuestGenericTBA, anim) == 0x24A, "GuestGenericTBA.anim");

/* elevator/minefield.c MineField guest layout (US size 0xD0). */
typedef struct GuestMineField {
    uint8_t taskPrefix[0x20];       /* 0x00: Task */
    GuestVec3d pos;                 /* 0x20 */
    uint8_t cond[0x50];             /* 0x38: VarString */
    uint32_t unk88;                 /* 0x88: float bits */
    uint32_t unk8C;                 /* 0x8C: float bits */
    uint32_t unk90;                 /* 0x90: float bits */
    uint32_t unk94;                 /* 0x94: float bits */
    int32_t unk98;                  /* 0x98 */
    int32_t unk9C;                  /* 0x9C */
    uint8_t sound[16];              /* 0xA0 */
    uint8_t unkB0[16];              /* 0xB0 */
    int32_t targetId;               /* 0xC0 */
    uint32_t delay;                 /* 0xC4: float bits */
    uint8_t drop;                   /* 0xC8 */
    uint8_t padC9[3];               /* 0xC9 */
    int32_t timer;                  /* 0xCC */
} GuestMineField;
_Static_assert(sizeof(GuestMineField) == 0xD0, "GuestMineField");
_Static_assert(offsetof(GuestMineField, cond) == 0x38, "GuestMineField.cond");
_Static_assert(offsetof(GuestMineField, unk88) == 0x88, "GuestMineField.unk88");
_Static_assert(offsetof(GuestMineField, targetId) == 0xC0, "GuestMineField.targetId");
_Static_assert(offsetof(GuestMineField, drop) == 0xC8, "GuestMineField.drop");
_Static_assert(offsetof(GuestMineField, timer) == 0xCC, "GuestMineField.timer");

/* Collision/search filter output contexts. */
typedef struct GuestSkipFilter {
    uint8_t visible;                /* 0x00 */
    uint8_t pad01[3];
    uint32_t excluded;              /* 0x04 */
} GuestSkipFilter;
_Static_assert(offsetof(GuestSkipFilter, visible) == 0x00, "GuestSkipFilter.visible");
_Static_assert(offsetof(GuestSkipFilter, excluded) == 0x04, "GuestSkipFilter.excluded");

typedef struct GuestSkip3Filter {
    uint8_t visible;                /* 0x00 */
    uint8_t pad01[3];
    uint32_t excluded[3];           /* 0x04, 0x08, 0x0C */
} GuestSkip3Filter;
_Static_assert(offsetof(GuestSkip3Filter, excluded) == 0x04, "GuestSkip3Filter.excluded");

typedef struct GuestMissileFilter {
    uint8_t visible;                /* 0x00 */
    uint8_t pad01[3];
    uint32_t skip[3];               /* 0x04 missile, 0x08 owner, 0x0C target */
} GuestMissileFilter;
_Static_assert(offsetof(GuestMissileFilter, skip) == 0x04, "GuestMissileFilter.skip");

typedef struct GuestTaskType {
    uint8_t prefix[0x1C];
    uint16_t type;                  /* 0x1C */
} GuestTaskType;
_Static_assert(offsetof(GuestTaskType, type) == 0x1C, "GuestTaskType.type");

typedef struct GuestVehiclePart {
    uint8_t prefix[0x130];
    uint32_t owner;                 /* 0x130 */
} GuestVehiclePart;
_Static_assert(offsetof(GuestVehiclePart, owner) == 0x130, "GuestVehiclePart.owner");

/* flow/flow.h Flow guest layout; g_flow is a Flow pointer. */
typedef struct GuestFlow {
    GuestTask task;                 /* 0x00 */
    uint32_t screen;                /* 0x20 */
    uint32_t unk24;                 /* 0x24 */
    int32_t event;                  /* 0x28 */
    int32_t request;                /* 0x2C */
    int32_t startTime;              /* 0x30 */
    int32_t frames;                 /* 0x34 */
    int32_t renders;                /* 0x38 */
    int32_t fps;                    /* 0x3C */
    int32_t ticksSinceRender;       /* 0x40 */
    uint8_t needRender;             /* 0x44 */
    uint8_t unreserved45[3];        /* 0x45 */
    uint32_t root;                  /* 0x48: guest pointer (Task *) */
    int32_t timeAdjust;             /* 0x4C */
    int32_t pauseAccum;             /* 0x50: accumulated pause milliseconds */
} GuestFlow;
_Static_assert(offsetof(GuestFlow, task) == 0x00, "GuestFlow.task");
_Static_assert(offsetof(GuestFlow, screen) == 0x20, "GuestFlow.screen");
_Static_assert(offsetof(GuestFlow, event) == 0x28, "GuestFlow.event");
_Static_assert(offsetof(GuestFlow, request) == 0x2C, "GuestFlow.request");
_Static_assert(offsetof(GuestFlow, startTime) == 0x30, "GuestFlow.startTime");
_Static_assert(offsetof(GuestFlow, frames) == 0x34, "GuestFlow.frames");
_Static_assert(offsetof(GuestFlow, renders) == 0x38, "GuestFlow.renders");
_Static_assert(offsetof(GuestFlow, fps) == 0x3C, "GuestFlow.fps");
_Static_assert(offsetof(GuestFlow, ticksSinceRender) == 0x40, "GuestFlow.ticksSinceRender");
_Static_assert(offsetof(GuestFlow, needRender) == 0x44, "GuestFlow.needRender");
_Static_assert(offsetof(GuestFlow, root) == 0x48, "GuestFlow.root");
_Static_assert(offsetof(GuestFlow, timeAdjust) == 0x4C, "GuestFlow.timeAdjust");
_Static_assert(offsetof(GuestFlow, pauseAccum) == 0x50, "GuestFlow.pauseAccum");

/* Verified US global slots that hold guest context pointers. */
#define US_FLOW_PTR_ADDR           0x00567C8Cu
#define US_FLOW_PAUSE_START_ADDR   0x00567C78u
#define US_FLOW_PAUSE_COUNT_ADDR   0x00567C80u
#define US_GAME_PTR_ADDR           0x0057BABCu
#define US_LEVEL_PTR_ADDR          0x00A758A4u
#define US_LEVEL_FLOW_PTR_ADDR     0x00BC2360u

/* menu/menutypes.h MenuInput guest layout (0x14). */
typedef struct GuestMenuInput {
    uint8_t button;                 /* 0x00 */
    uint8_t pressed;                /* 0x01 */
    uint8_t released;               /* 0x02 */
    uint8_t entered;                /* 0x03 */
    uint8_t back;                   /* 0x04 */
    uint8_t select;                 /* 0x05 */
    uint8_t pad06[2];               /* 0x06 */
    int32_t wheel;                  /* 0x08 */
    int32_t x;                      /* 0x0C */
    int32_t y;                      /* 0x10 */
} GuestMenuInput;
_Static_assert(sizeof(GuestMenuInput) == 0x14, "GuestMenuInput");
_Static_assert(offsetof(GuestMenuInput, wheel) == 0x08, "GuestMenuInput.wheel");
_Static_assert(offsetof(GuestMenuInput, x) == 0x0C, "GuestMenuInput.x");
_Static_assert(offsetof(GuestMenuInput, y) == 0x10, "GuestMenuInput.y");

/* menu/menutypes.h MenuWindow/MenuButton guest layout (0x54 / 0x98). */
typedef struct GuestMenuWindow {
    GuestTask task;                 /* 0x00 */
    int32_t x;                      /* 0x20 */
    int32_t y;                      /* 0x24 */
    int32_t w;                      /* 0x28 */
    int32_t h;                      /* 0x2C */
    int32_t spacingX;               /* 0x30 */
    int32_t spacingY;               /* 0x34 */
    int32_t lineup;                 /* 0x38 */
    int32_t centreX;                /* 0x3C */
    int32_t centreY;                /* 0x40 */
    uint32_t menu;                  /* 0x44: MenuManager * */
    uint8_t wasHover;               /* 0x48 */
    uint8_t hover;                  /* 0x49 */
    uint8_t held;                   /* 0x4A */
    uint8_t clicked;                /* 0x4B */
    uint8_t selectable;             /* 0x4C */
    uint8_t focused;                /* 0x4D */
    uint8_t pad4E[2];               /* 0x4E */
    int32_t key;                    /* 0x50 */
} GuestMenuWindow;
_Static_assert(sizeof(GuestMenuWindow) == 0x54, "GuestMenuWindow");
_Static_assert(offsetof(GuestMenuWindow, x) == 0x20, "GuestMenuWindow.x");
_Static_assert(offsetof(GuestMenuWindow, w) == 0x28, "GuestMenuWindow.w");
_Static_assert(offsetof(GuestMenuWindow, menu) == 0x44, "GuestMenuWindow.menu");
_Static_assert(offsetof(GuestMenuWindow, held) == 0x4A, "GuestMenuWindow.held");
_Static_assert(offsetof(GuestMenuWindow, clicked) == 0x4B, "GuestMenuWindow.clicked");
_Static_assert(offsetof(GuestMenuWindow, key) == 0x50, "GuestMenuWindow.key");

typedef struct GuestMenuButton {
    GuestMenuWindow window;         /* 0x00 */
    char sprite[0x40];              /* 0x54 */
    uint32_t image;                 /* 0x94: Sprite * */
} GuestMenuButton;
_Static_assert(sizeof(GuestMenuButton) == 0x98, "GuestMenuButton");
_Static_assert(offsetof(GuestMenuButton, sprite) == 0x54, "GuestMenuButton.sprite");
_Static_assert(offsetof(GuestMenuButton, image) == 0x94, "GuestMenuButton.image");

/* menu/menutypes.h MenuFrame guest layout (0xB4). */
typedef struct GuestMenuFrame {
    GuestMenuWindow window;         /* 0x00 */
    char label[0x40];               /* 0x54 */
    uint32_t sprites[8];            /* 0x94: Sprite * */
} GuestMenuFrame;
_Static_assert(sizeof(GuestMenuFrame) == 0xB4, "GuestMenuFrame");
_Static_assert(offsetof(GuestMenuFrame, label) == 0x54, "GuestMenuFrame.label");
_Static_assert(offsetof(GuestMenuFrame, sprites) == 0x94, "GuestMenuFrame.sprites");

/* menu/menutypes.h Text guest layout (0x28). */
typedef struct GuestText {
    uint32_t grid;                  /* 0x00: Grid * */
    uint32_t x;                     /* 0x04: float bits */
    uint32_t y;                     /* 0x08: float bits */
    uint32_t z;                     /* 0x0C: float bits */
    uint32_t alpha;                 /* 0x10: float bits */
    uint32_t color[3];              /* 0x14: float bits */
    int32_t unk20;                  /* 0x20 */
    uint32_t flags;                 /* 0x24 */
} GuestText;
_Static_assert(sizeof(GuestText) == 0x28, "GuestText");
_Static_assert(offsetof(GuestText, x) == 0x04, "GuestText.x");
_Static_assert(offsetof(GuestText, alpha) == 0x10, "GuestText.alpha");
_Static_assert(offsetof(GuestText, color) == 0x14, "GuestText.color");
_Static_assert(offsetof(GuestText, unk20) == 0x20, "GuestText.unk20");
_Static_assert(offsetof(GuestText, flags) == 0x24, "GuestText.flags");

/* menu/menuscreen.h ChildSize guest layout (12 bytes). */
typedef struct GuestChildSize {
    uint8_t kind;                   /* 0x00 */
    uint8_t pad01[3];               /* 0x01 */
    uint32_t width;                 /* 0x04 */
    uint32_t height;                /* 0x08 */
} GuestChildSize;
_Static_assert(sizeof(GuestChildSize) == 0x0C, "GuestChildSize");
_Static_assert(offsetof(GuestChildSize, width) == 0x04, "GuestChildSize.width");
_Static_assert(offsetof(GuestChildSize, height) == 0x08, "GuestChildSize.height");

/* Partial compmap/compmap.h ComputerMap view (fov at 0x70). */
typedef struct GuestComputerMap {
    GuestTask task;                 /* 0x00 */
    uint8_t unk20[0x70 - 0x20];     /* 0x20: matrices and fields we do not touch */
    uint32_t fov;                   /* 0x70: float bits */
} GuestComputerMap;
_Static_assert(offsetof(GuestComputerMap, fov) == 0x70, "GuestComputerMap.fov");

/* Partial menu/menutypes.h SlideBar view (value/activation flags). */
typedef struct GuestSlideBar {
    uint8_t prefix0[0xB5];
    uint8_t activated;              /* 0xB5 */
} GuestSlideBar;
_Static_assert(offsetof(GuestSlideBar, activated) == 0xB5, "GuestSlideBar.activated");

/* Partial menu/menutypes.h MenuManager view for simple state/input handlers. */
typedef struct GuestMenuManager {
    uint8_t prefix0[0x28];
    int32_t state;                  /* 0x28 */
    uint8_t unk2C[0xD0 - 0x2C];
    int32_t drawFade;               /* 0xD0 */
    uint8_t unkD4[0x26C2 - 0xD4];
    uint8_t inputEnabled;           /* 0x26C2 */
    uint8_t idleTimeout;            /* 0x26C3 */
    uint8_t busy;                   /* 0x26C4 */
    uint8_t unk26C5[0x27CC - 0x26C5];
    uint8_t input;                  /* 0x27CC: embedded MenuInput */
} GuestMenuManager;
_Static_assert(offsetof(GuestMenuManager, state) == 0x28, "GuestMenuManager.state");
_Static_assert(offsetof(GuestMenuManager, drawFade) == 0xD0, "GuestMenuManager.drawFade");
_Static_assert(offsetof(GuestMenuManager, inputEnabled) == 0x26C2, "GuestMenuManager.inputEnabled");
_Static_assert(offsetof(GuestMenuManager, busy) == 0x26C4, "GuestMenuManager.busy");
_Static_assert(offsetof(GuestMenuManager, input) == 0x27CC, "GuestMenuManager.input");

/* animtrig/sounddef.c SoundDefGroup guest layout (0x60). */
typedef struct GuestSoundDefGroup {
    GuestTask task;                 /* 0x00 */
    uint8_t keep;                   /* 0x20 */
    uint8_t stopped;                /* 0x21 */
    char name[0x26];                /* 0x22 */
    double pos[3];                  /* 0x48 */
} GuestSoundDefGroup;
_Static_assert(sizeof(GuestSoundDefGroup) == 0x60, "GuestSoundDefGroup");
_Static_assert(offsetof(GuestSoundDefGroup, keep) == 0x20, "GuestSoundDefGroup.keep");
_Static_assert(offsetof(GuestSoundDefGroup, stopped) == 0x21, "GuestSoundDefGroup.stopped");
_Static_assert(offsetof(GuestSoundDefGroup, name) == 0x22, "GuestSoundDefGroup.name");
_Static_assert(offsetof(GuestSoundDefGroup, pos) == 0x48, "GuestSoundDefGroup.pos");

typedef struct GuestSoundCreateArg {
    uint32_t def;                   /* 0x00: source SoundDefGroup pointer */
    uint8_t isDef;                  /* 0x04 */
    uint8_t pad05[3];
} GuestSoundCreateArg;
_Static_assert(sizeof(GuestSoundCreateArg) == 0x08, "GuestSoundCreateArg");
_Static_assert(offsetof(GuestSoundCreateArg, def) == 0x00, "GuestSoundCreateArg.def");
_Static_assert(offsetof(GuestSoundCreateArg, isDef) == 0x04, "GuestSoundCreateArg.isDef");

/* core/game.h Game guest layout (0x158). */
typedef struct GuestGame {
    GuestTask task;                 /* 0x00 */
    uint32_t world;                 /* 0x20: Terrain * */
    uint32_t models;                /* 0x24: ModelFile * */
    int32_t unk28;                  /* 0x28 */
    uint8_t random1[0x0C];          /* 0x2C: embedded Random */
    uint8_t random2[0x0C];          /* 0x38: embedded Random */
    uint32_t root;                  /* 0x44: Task * */
    uint32_t unk48;                 /* 0x48 */
    uint32_t unk4C;                 /* 0x4C */
    int32_t unk50;                  /* 0x50 */
    uint32_t ref54;                 /* 0x54: Task ** */
    int32_t unk58;                  /* 0x58 */
    uint32_t camera;                /* 0x5C: HumanCamera * */
    uint8_t unk60[0x60];            /* 0x60: embedded HumanCamera storage */
    uint32_t players[4];            /* 0xC0: guest pointer slots */
    int32_t unkD0[4];               /* 0xD0 */
    uint8_t paused;                 /* 0xE0 */
    uint8_t healthMode;             /* 0xE1: Health Mode - engine invulnerability byte PlayerXPHit reads */
    uint8_t unkE2[2];               /* 0xE2 */
    int32_t unkE4;                  /* 0xE4 */
    uint32_t sprites;               /* 0xE8: Resource * */
    uint32_t textures;              /* 0xEC: Resource * */
    int32_t music[4];               /* 0xF0: embedded SoundHandle */
    uint8_t unk100[0x58];           /* 0x100 */
} GuestGame;
_Static_assert(offsetof(GuestGame, task) == 0x00, "GuestGame.task");
_Static_assert(offsetof(GuestGame, world) == 0x20, "GuestGame.world");
_Static_assert(offsetof(GuestGame, models) == 0x24, "GuestGame.models");
_Static_assert(offsetof(GuestGame, random1) == 0x2C, "GuestGame.random1");
_Static_assert(offsetof(GuestGame, random2) == 0x38, "GuestGame.random2");
_Static_assert(offsetof(GuestGame, root) == 0x44, "GuestGame.root");
_Static_assert(offsetof(GuestGame, ref54) == 0x54, "GuestGame.ref54");
_Static_assert(offsetof(GuestGame, camera) == 0x5C, "GuestGame.camera");
_Static_assert(offsetof(GuestGame, unk60) == 0x60, "GuestGame.unk60");
_Static_assert(offsetof(GuestGame, players) == 0xC0, "GuestGame.players");
_Static_assert(offsetof(GuestGame, paused) == 0xE0, "GuestGame.paused");
_Static_assert(offsetof(GuestGame, healthMode) == 0xE1, "GuestGame.healthMode");
_Static_assert(offsetof(GuestGame, sprites) == 0xE8, "GuestGame.sprites");
_Static_assert(offsetof(GuestGame, textures) == 0xEC, "GuestGame.textures");
_Static_assert(offsetof(GuestGame, music) == 0xF0, "GuestGame.music");
_Static_assert(offsetof(GuestGame, unk100) == 0x100, "GuestGame.unk100");
_Static_assert(sizeof(GuestGame) == 0x158, "GuestGame");

/* core/level.h LevelFlow guest layout (0x128). */
typedef struct GuestLevelFlow {
    GuestTask task;                 /* 0x00 */
    GuestVec3d pos;                 /* 0x20 */
    Matrix matrix;                  /* 0x38 */
    uint8_t isComplete;             /* 0x60 */
    uint8_t isFailed;               /* 0x61 */
    uint8_t pad62[2];
    int32_t eDifficulty;            /* 0x64 */
    int32_t nTick;                  /* 0x68 */
    float startHour;                /* 0x6C */
    uint8_t unk70;                  /* 0x70 */
    uint8_t pad71[3];
    float timeLimit;                /* 0x74 */
    uint8_t registered;             /* 0x78 */
    uint8_t pad79[3];
    uint8_t completeVarString[0x50];/* 0x7C: VarString */
    uint8_t failedVarString[0x50];  /* 0xCC: VarString */
    uint8_t wasFailed;              /* 0x11C */
    uint8_t pad11D[3];
    uint32_t menu;                  /* 0x120: MenuManager * */
    int32_t unk124;                 /* 0x124 */
} GuestLevelFlow;
_Static_assert(offsetof(GuestLevelFlow, task) == 0x00, "GuestLevelFlow.task");
_Static_assert(offsetof(GuestLevelFlow, pos) == 0x20, "GuestLevelFlow.pos");
_Static_assert(offsetof(GuestLevelFlow, matrix) == 0x38, "GuestLevelFlow.matrix");
_Static_assert(offsetof(GuestLevelFlow, isComplete) == 0x60, "GuestLevelFlow.isComplete");
_Static_assert(offsetof(GuestLevelFlow, isFailed) == 0x61, "GuestLevelFlow.isFailed");
_Static_assert(offsetof(GuestLevelFlow, eDifficulty) == 0x64, "GuestLevelFlow.eDifficulty");
_Static_assert(offsetof(GuestLevelFlow, nTick) == 0x68, "GuestLevelFlow.nTick");
_Static_assert(offsetof(GuestLevelFlow, startHour) == 0x6C, "GuestLevelFlow.startHour");
_Static_assert(offsetof(GuestLevelFlow, unk70) == 0x70, "GuestLevelFlow.unk70");
_Static_assert(offsetof(GuestLevelFlow, timeLimit) == 0x74, "GuestLevelFlow.timeLimit");
_Static_assert(offsetof(GuestLevelFlow, registered) == 0x78, "GuestLevelFlow.registered");
_Static_assert(offsetof(GuestLevelFlow, completeVarString) == 0x7C, "GuestLevelFlow.completeVarString");
_Static_assert(offsetof(GuestLevelFlow, failedVarString) == 0xCC, "GuestLevelFlow.failedVarString");
_Static_assert(offsetof(GuestLevelFlow, wasFailed) == 0x11C, "GuestLevelFlow.wasFailed");
_Static_assert(offsetof(GuestLevelFlow, menu) == 0x120, "GuestLevelFlow.menu");
_Static_assert(sizeof(GuestLevelFlow) == 0x128, "GuestLevelFlow");

/* core/level.h Level guest layout (0x38). */
typedef struct GuestLevel {
    GuestTask task;                 /* 0x00 */
    int32_t unk20;                  /* 0x20 */
    int32_t time;                   /* 0x24 */
    int32_t tick;                   /* 0x28 */
    int32_t fps;                    /* 0x2C */
    int32_t msPerTick;              /* 0x30 */
    int32_t unk34;                  /* 0x34 */
} GuestLevel;
_Static_assert(offsetof(GuestLevel, task) == 0x00, "GuestLevel.task");
_Static_assert(offsetof(GuestLevel, time) == 0x24, "GuestLevel.time");
_Static_assert(offsetof(GuestLevel, tick) == 0x28, "GuestLevel.tick");
_Static_assert(offsetof(GuestLevel, fps) == 0x2C, "GuestLevel.fps");
_Static_assert(offsetof(GuestLevel, msPerTick) == 0x30, "GuestLevel.msPerTick");
_Static_assert(sizeof(GuestLevel) == 0x38, "GuestLevel");

/* core/level.h LevelTimer guest layout (0x10C). */
typedef struct GuestLevelTimer {
    GuestTask task;                 /* 0x00 */
    uint8_t pad20[0x60 - 0x20];
    uint8_t running;                /* 0x60 */
    uint8_t pad61[3];
    int32_t ticks;                  /* 0x64 */
    uint8_t pad68[4];               /* 0x68 */
    uint8_t timeVarString[0x50];    /* 0x6C */
    uint8_t limitVarString[0x50];   /* 0xBC */
} GuestLevelTimer;
_Static_assert(offsetof(GuestLevelTimer, running) == 0x60, "GuestLevelTimer.running");
_Static_assert(offsetof(GuestLevelTimer, ticks) == 0x64, "GuestLevelTimer.ticks");
_Static_assert(offsetof(GuestLevelTimer, timeVarString) == 0x6C, "GuestLevelTimer.timeVarString");
_Static_assert(offsetof(GuestLevelTimer, limitVarString) == 0xBC, "GuestLevelTimer.limitVarString");

/* core/level.h LevelScript guest layout. */
typedef struct GuestLevelScript {
    GuestTask task;                 /* 0x00 */
    uint32_t stackValue;            /* 0x20 */
    uint32_t current;               /* 0x24: Task * currently running */
} GuestLevelScript;
_Static_assert(offsetof(GuestLevelScript, stackValue) == 0x20, "GuestLevelScript.stackValue");
_Static_assert(offsetof(GuestLevelScript, current) == 0x24, "GuestLevelScript.current");

/* core/level.h BlastMsg guest layout (0x40). */
typedef struct GuestBlastMsg {
    uint32_t fireball;              /* 0x00: Task * */
    uint32_t pos;                   /* 0x04: Vec3d * */
    float blast;                    /* 0x08 */
    float size;                     /* 0x0C */
    float outerSize;                /* 0x10 */
} GuestBlastMsg;
_Static_assert(offsetof(GuestBlastMsg, pos) == 0x04, "GuestBlastMsg.pos");
_Static_assert(offsetof(GuestBlastMsg, blast) == 0x08, "GuestBlastMsg.blast");
_Static_assert(offsetof(GuestBlastMsg, size) == 0x0C, "GuestBlastMsg.size");
_Static_assert(offsetof(GuestBlastMsg, outerSize) == 0x10, "GuestBlastMsg.outerSize");

/* dir/dir.h DirEntry guest layout (12 bytes). */
typedef struct GuestDirEntry {
    uint32_t name;                  /* 0x00: char * */
    uint32_t size;                  /* 0x04 */
    uint8_t isDir;                  /* 0x08 */
} GuestDirEntry;
_Static_assert(offsetof(GuestDirEntry, size) == 0x04, "GuestDirEntry.size");
_Static_assert(offsetof(GuestDirEntry, isDir) == 0x08, "GuestDirEntry.isDir");

/* misc/pointlightobj.h PointLightObj partial guest layout. */
typedef struct GuestPointLightObj {
    uint8_t prefix0[0x74];
    float range;                    /* 0x74 */
} GuestPointLightObj;
_Static_assert(offsetof(GuestPointLightObj, range) == 0x74, "GuestPointLightObj.range");


/* core/mission.h Mission guest layout (partial). */
typedef struct GuestMission {
    uint8_t prefix0[0x4A4];
    int32_t next;                   /* 0x4A4 */
} GuestMission;
_Static_assert(offsetof(GuestMission, next) == 0x4A4, "GuestMission.next");

/* weapon/weapontypes.h WeaponConfigMsg guest layout (8 bytes). */
typedef struct GuestWeaponConfigMsg {
    uint32_t task;                  /* 0x00: Gun * */
    uint32_t weaponType;            /* 0x04: WeaponType * */
} GuestWeaponConfigMsg;
_Static_assert(sizeof(GuestWeaponConfigMsg) == 0x08, "GuestWeaponConfigMsg");
_Static_assert(offsetof(GuestWeaponConfigMsg, weaponType) == 0x04, "GuestWeaponConfigMsg.weaponType");

/* weapon/weapontypes.h WeaponUseMsg guest layout (partial). */
typedef struct GuestWeaponUseMsg {
    uint8_t prefix18[0x18];
    int32_t fired;                  /* 0x18 */
} GuestWeaponUseMsg;
_Static_assert(offsetof(GuestWeaponUseMsg, fired) == 0x18, "GuestWeaponUseMsg.fired");


typedef struct GuestGameScreen {
    uint8_t prefix0[0x24];
    uint32_t view;                  /* 0x24 */
} GuestGameScreen;
_Static_assert(offsetof(GuestGameScreen, view) == 0x24, "GuestGameScreen.view");

/* props/wire.c Wire guest layout (0x138). */
typedef struct GuestWire {
    uint8_t prefix0[0x130];
    uint8_t isInUse;                /* 0x130 */
    uint8_t isLastInUse;            /* 0x131 */
    uint8_t registered;             /* 0x132 */
    uint8_t unk133[5];
} GuestWire;
_Static_assert(sizeof(GuestWire) == 0x138, "GuestWire");
_Static_assert(offsetof(GuestWire, isInUse) == 0x130, "GuestWire.isInUse");
_Static_assert(offsetof(GuestWire, isLastInUse) == 0x131, "GuestWire.isLastInUse");
_Static_assert(offsetof(GuestWire, registered) == 0x132, "GuestWire.registered");

/* props/alarmcontrol.c AlarmControl guest layout (0x350). */
typedef struct GuestAlarmControl {
    uint8_t prefix0[0x190];
    uint8_t exploded;               /* 0x190: inherited Terminal exploded flag */
    uint8_t prefix191[0x240 - 0x191];
    uint8_t on;                     /* 0x240: inherited Terminal on flag */
    uint8_t unk241[0x2A0 - 0x241];
    uint8_t isTrigger;              /* 0x2A0 */
    uint8_t isAlarm;                /* 0x2A1 */
    uint8_t lastAlarm;              /* 0x2A2 */
    uint8_t pad2A3;
    int32_t nTriggerLastTick;       /* 0x2A4 */
    uint8_t registered;             /* 0x2A8 */
    uint8_t pad2A9[3];
    uint8_t triggerExpr[0x50];      /* 0x2AC: embedded VarString */
    uint8_t alarmExpr[0x50];        /* 0x2FC: embedded VarString */
    uint8_t tail[0x350 - 0x34C];
} GuestAlarmControl;
_Static_assert(sizeof(GuestAlarmControl) == 0x350, "GuestAlarmControl");
_Static_assert(offsetof(GuestAlarmControl, exploded) == 0x190, "GuestAlarmControl.exploded");
_Static_assert(offsetof(GuestAlarmControl, on) == 0x240, "GuestAlarmControl.on");
_Static_assert(offsetof(GuestAlarmControl, isTrigger) == 0x2A0, "GuestAlarmControl.isTrigger");
_Static_assert(offsetof(GuestAlarmControl, isAlarm) == 0x2A1, "GuestAlarmControl.isAlarm");
_Static_assert(offsetof(GuestAlarmControl, lastAlarm) == 0x2A2, "GuestAlarmControl.lastAlarm");
_Static_assert(offsetof(GuestAlarmControl, nTriggerLastTick) == 0x2A4, "GuestAlarmControl.nTriggerLastTick");
_Static_assert(offsetof(GuestAlarmControl, registered) == 0x2A8, "GuestAlarmControl.registered");
_Static_assert(offsetof(GuestAlarmControl, triggerExpr) == 0x2AC, "GuestAlarmControl.triggerExpr");
_Static_assert(offsetof(GuestAlarmControl, alarmExpr) == 0x2FC, "GuestAlarmControl.alarmExpr");

/* props/switch.c Switch guest layout (0x228). */
typedef struct GuestSwitch {
    GuestRigidDynCubeObj obj;       /* 0x000 */
    GuestVec3d place;               /* 0x0F0 */
    Matrix matrix;                  /* 0x108 */
    GuestVec3d offset;              /* 0x130 */
    Matrix local;                   /* 0x148 */
    uint8_t models[5][0x10];        /* 0x170 */
    uint8_t pad1C0_unused[0x1C0 - 0x1C0];
    uint8_t isOn;                   /* 0x1C0 */
    uint8_t isLastOn;               /* 0x1C1 */
    uint8_t isDestroyed;            /* 0x1C2 */
    uint8_t isLastDestroyed;        /* 0x1C3 */
    uint8_t isPressed;              /* 0x1C4 */
    uint8_t isLastPressed;          /* 0x1C5 */
    uint8_t pad1C6[2];
    int32_t pressTick;              /* 0x1C8 */
    uint8_t registered;             /* 0x1CC */
    uint8_t pad1CD[3];
    uint8_t onExpr[0x50];           /* 0x1D0: VarString */
    uint8_t destroyable;            /* 0x220 */
    uint8_t tail[0x228 - 0x221];
} GuestSwitch;
_Static_assert(sizeof(GuestSwitch) == 0x228, "GuestSwitch");
_Static_assert(offsetof(GuestSwitch, obj) == 0x00, "GuestSwitch.obj");
_Static_assert(offsetof(GuestSwitch, isOn) == 0x1C0, "GuestSwitch.isOn");
_Static_assert(offsetof(GuestSwitch, onExpr) == 0x1D0, "GuestSwitch.onExpr");
_Static_assert(offsetof(GuestSwitch, isLastOn) == 0x1C1, "GuestSwitch.isLastOn");
_Static_assert(offsetof(GuestSwitch, isDestroyed) == 0x1C2, "GuestSwitch.isDestroyed");
_Static_assert(offsetof(GuestSwitch, isLastDestroyed) == 0x1C3, "GuestSwitch.isLastDestroyed");
_Static_assert(offsetof(GuestSwitch, isPressed) == 0x1C4, "GuestSwitch.isPressed");
_Static_assert(offsetof(GuestSwitch, isLastPressed) == 0x1C5, "GuestSwitch.isLastPressed");
_Static_assert(offsetof(GuestSwitch, pressTick) == 0x1C8, "GuestSwitch.pressTick");
_Static_assert(offsetof(GuestSwitch, registered) == 0x1CC, "GuestSwitch.registered");
_Static_assert(offsetof(GuestSwitch, destroyable) == 0x220, "GuestSwitch.destroyable");

/* glass/siren.c Siren guest view (US size 0x2D8); ExplodeObj base fields used by sound sourcing. */
typedef struct GuestSiren {
    uint8_t prefix0[0x20];
    GuestVec3d pos;                 /* 0x20 */
    uint8_t fields38[0x70 - 0x38];
    uint8_t matrix[0x28];           /* 0x70: Matrix */
    uint8_t fields98[0x190 - 0x98];
    uint8_t isActive;               /* 0x190: second on/off state paired with isOn */
    uint8_t fields191[0x238 - 0x191];
    uint8_t onSoundName[0x20];      /* 0x238 */
    uint8_t offSoundName[0x20];     /* 0x258 */
    uint8_t condition[0x50];        /* 0x278: VarString holding the on/off expression */
    uint32_t onSound;               /* 0x2C8: playing on sound handle */
    uint32_t offSound;              /* 0x2CC: playing off sound handle */
    uint8_t isOn;                   /* 0x2D0 */
    uint8_t isLastOn;               /* 0x2D1 */
    uint8_t registered;             /* 0x2D2 */
    uint8_t tail[0x2D8 - 0x2D3];
} GuestSiren;
_Static_assert(sizeof(GuestSiren) == 0x2D8, "GuestSiren");
_Static_assert(offsetof(GuestSiren, pos) == 0x20, "GuestSiren.pos");
_Static_assert(offsetof(GuestSiren, matrix) == 0x70, "GuestSiren.matrix");
_Static_assert(offsetof(GuestSiren, isActive) == 0x190, "GuestSiren.isActive");
_Static_assert(offsetof(GuestSiren, onSoundName) == 0x238, "GuestSiren.onSoundName");
_Static_assert(offsetof(GuestSiren, offSoundName) == 0x258, "GuestSiren.offSoundName");
_Static_assert(offsetof(GuestSiren, condition) == 0x278, "GuestSiren.condition");
_Static_assert(offsetof(GuestSiren, onSound) == 0x2C8, "GuestSiren.onSound");
_Static_assert(offsetof(GuestSiren, offSound) == 0x2CC, "GuestSiren.offSound");
_Static_assert(offsetof(GuestSiren, isOn) == 0x2D0, "GuestSiren.isOn");
_Static_assert(offsetof(GuestSiren, isLastOn) == 0x2D1, "GuestSiren.isLastOn");
_Static_assert(offsetof(GuestSiren, registered) == 0x2D2, "GuestSiren.registered");

/* graphnode/lightmap.c TerrainLightMap guest layout (US size 0x110). */
typedef struct GuestTerrainLightMap {
    uint8_t prefix0[0x20];
    double originX;                 /* 0x20 */
    double originY;                 /* 0x28 */
    uint8_t fields30[0x68 - 0x30];
    uint32_t world;                 /* 0x68 */
    uint8_t fields6C[0x70 - 0x6C];
    GuestVec3d place;               /* 0x70 */
    GuestVec3d min;                 /* 0x88 */
    GuestVec3d max;                 /* 0xA0 */
    int32_t shift;                  /* 0xB8 */
    int32_t texShift;               /* 0xBC */
    uint8_t unkC0;                  /* 0xC0 */
    uint8_t unkC1;                  /* 0xC1 */
    uint8_t unkC2;                  /* 0xC2 */
    uint8_t unkC3;                  /* 0xC3 */
    uint8_t unkC4;                  /* 0xC4 */
    uint8_t unkC5;                  /* 0xC5 */
    uint8_t unkC6;                  /* 0xC6 */
    uint8_t placed;                 /* 0xC7 */
    uint8_t unkC8;                  /* 0xC8 */
    uint8_t unkC9;                  /* 0xC9 */
    uint8_t isChild;                /* 0xCA */
    uint8_t unkCB;                  /* 0xCB */
    uint8_t unkCC;                  /* 0xCC */
    uint8_t active;                 /* 0xCD */
    uint8_t unkCE[2];               /* 0xCE */
    int32_t unkD0;                  /* 0xD0 */
    int32_t size;                   /* 0xD4 */
    int32_t slot;                   /* 0xD8 */
    int32_t lightmap;               /* 0xDC */
    int32_t visible;                /* 0xE0 */
    int32_t unkE4[9];               /* 0xE4 */
    uint32_t texture;               /* 0x108 */
    uint32_t children;              /* 0x10C */
} GuestTerrainLightMap;
_Static_assert(sizeof(GuestTerrainLightMap) == 0x110, "GuestTerrainLightMap");
_Static_assert(offsetof(GuestTerrainLightMap, originX) == 0x20, "GuestTerrainLightMap.originX");
_Static_assert(offsetof(GuestTerrainLightMap, originY) == 0x28, "GuestTerrainLightMap.originY");
_Static_assert(offsetof(GuestTerrainLightMap, world) == 0x68, "GuestTerrainLightMap.world");
_Static_assert(offsetof(GuestTerrainLightMap, place) == 0x70, "GuestTerrainLightMap.place");
_Static_assert(offsetof(GuestTerrainLightMap, min) == 0x88, "GuestTerrainLightMap.min");
_Static_assert(offsetof(GuestTerrainLightMap, max) == 0xA0, "GuestTerrainLightMap.max");
_Static_assert(offsetof(GuestTerrainLightMap, shift) == 0xB8, "GuestTerrainLightMap.shift");
_Static_assert(offsetof(GuestTerrainLightMap, placed) == 0xC7, "GuestTerrainLightMap.placed");
_Static_assert(offsetof(GuestTerrainLightMap, isChild) == 0xCA, "GuestTerrainLightMap.isChild");
_Static_assert(offsetof(GuestTerrainLightMap, active) == 0xCD, "GuestTerrainLightMap.active");
_Static_assert(offsetof(GuestTerrainLightMap, size) == 0xD4, "GuestTerrainLightMap.size");
_Static_assert(offsetof(GuestTerrainLightMap, slot) == 0xD8, "GuestTerrainLightMap.slot");
_Static_assert(offsetof(GuestTerrainLightMap, lightmap) == 0xDC, "GuestTerrainLightMap.lightmap");

/* terrain lightmap draw-info table (US 0x00BA80A4, stride 0x30). */
#define US_LIGHTMAP_DRAW_INFO_BASE 0x00BA80A4u
typedef struct GuestLightmapDrawInfo {
    int32_t shift;                  /* 0x00: 23 - lightmap shift */
    uint8_t unk04[8];               /* 0x04 */
    float scale;                    /* 0x0C */
    float texelScale;               /* 0x10 */
    uint32_t originWords[4];        /* 0x14: unaligned originX/originY doubles */
    uint32_t texture;               /* 0x24 */
    uint8_t tail[8];                /* 0x28 */
} GuestLightmapDrawInfo;
_Static_assert(sizeof(GuestLightmapDrawInfo) == 0x30, "GuestLightmapDrawInfo");
_Static_assert(offsetof(GuestLightmapDrawInfo, scale) == 0x0C, "GuestLightmapDrawInfo.scale");
_Static_assert(offsetof(GuestLightmapDrawInfo, texelScale) == 0x10, "GuestLightmapDrawInfo.texelScale");
_Static_assert(offsetof(GuestLightmapDrawInfo, originWords) == 0x14, "GuestLightmapDrawInfo.originWords");
_Static_assert(offsetof(GuestLightmapDrawInfo, texture) == 0x24, "GuestLightmapDrawInfo.texture");
_Static_assert(offsetof(GuestTerrainLightMap, visible) == 0xE0, "GuestTerrainLightMap.visible");
_Static_assert(offsetof(GuestTerrainLightMap, unkE4) == 0xE4, "GuestTerrainLightMap.unkE4");
_Static_assert(offsetof(GuestTerrainLightMap, texture) == 0x108, "GuestTerrainLightMap.texture");
_Static_assert(offsetof(GuestTerrainLightMap, children) == 0x10C, "GuestTerrainLightMap.children");

/* editobj/areaactivate.c AreaActivate guest layout (US size 0xB8). */
typedef struct GuestAreaActivate {
    GuestTask task;                 /* 0x00 */
    GuestVec3d min;                 /* 0x20 */
    GuestVec3d max;                 /* 0x38 */
    GuestVec3d pos;                 /* 0x50 */
    uint8_t matrix[0x28];           /* 0x68 */
    uint8_t half[0x0C];             /* 0x90 */
    uint8_t size[0x0C];             /* 0x9C */
    int32_t nActive;                /* 0xA8 */
    uint32_t mask;                  /* 0xAC */
    uint32_t criteria;              /* 0xB0 */
    uint8_t unkB4;                  /* 0xB4 */
    uint8_t registered;             /* 0xB5 */
    uint8_t unkB6[2];               /* 0xB6 */
} GuestAreaActivate;
_Static_assert(sizeof(GuestAreaActivate) == 0xB8, "GuestAreaActivate");
_Static_assert(offsetof(GuestAreaActivate, min) == 0x20, "GuestAreaActivate.min");
_Static_assert(offsetof(GuestAreaActivate, max) == 0x38, "GuestAreaActivate.max");
_Static_assert(offsetof(GuestAreaActivate, pos) == 0x50, "GuestAreaActivate.pos");
_Static_assert(offsetof(GuestAreaActivate, matrix) == 0x68, "GuestAreaActivate.matrix");
_Static_assert(offsetof(GuestAreaActivate, half) == 0x90, "GuestAreaActivate.half");
_Static_assert(offsetof(GuestAreaActivate, size) == 0x9C, "GuestAreaActivate.size");
_Static_assert(offsetof(GuestAreaActivate, nActive) == 0xA8, "GuestAreaActivate.nActive");
_Static_assert(offsetof(GuestAreaActivate, mask) == 0xAC, "GuestAreaActivate.mask");
_Static_assert(offsetof(GuestAreaActivate, criteria) == 0xB0, "GuestAreaActivate.criteria");
_Static_assert(offsetof(GuestAreaActivate, registered) == 0xB5, "GuestAreaActivate.registered");

/* binocular/binoculartypes.h BinocularHolder (0x78) and BinocularOverlay views (US sizes). */
typedef struct GuestBinocularHolder {
    GuestTask task;                 /* 0x00 */
    uint32_t overlay;               /* 0x20: Task **ref */
    uint8_t active[0x50];           /* 0x24: VarString */
    uint8_t isActive;               /* 0x74 */
    uint8_t pad75[3];               /* 0x75 */
} GuestBinocularHolder;
_Static_assert(sizeof(GuestBinocularHolder) == 0x78, "GuestBinocularHolder");
_Static_assert(offsetof(GuestBinocularHolder, overlay) == 0x20, "GuestBinocularHolder.overlay");
_Static_assert(offsetof(GuestBinocularHolder, active) == 0x24, "GuestBinocularHolder.active");
_Static_assert(offsetof(GuestBinocularHolder, isActive) == 0x74, "GuestBinocularHolder.isActive");

typedef struct GuestBinocular {
    GuestTask task;                 /* 0x00 */
    uint8_t pad20[0x74 - 0x20];
    float viewAxisX;                /* 0x74 */
    uint8_t pad78[0x80 - 0x78];
    float viewAxisY;                /* 0x80 */
    uint8_t pad84[0x8C - 0x84];
    float viewAxisZ;                /* 0x8C */
    uint8_t pad90[0x104 - 0x90];
    uint8_t weaponData[0x4C];       /* 0x104 */
    GuestVec3d position;            /* 0x150 */
    float direction[3];             /* 0x168 */
    uint8_t pad174[0x1B0 - 0x174];
    int32_t zoomActive;             /* 0x1B0 */
    int32_t zoomRequest;            /* 0x1B4 */
    int32_t unzoomPending;          /* 0x1B8 */
    int32_t unk1BC;                 /* 0x1BC */
    uint32_t overlayRef;            /* 0x1C0 */
    uint32_t soundRef;              /* 0x1C4 */
} GuestBinocular;
_Static_assert(sizeof(GuestBinocular) == 0x1C8, "GuestBinocular");
_Static_assert(offsetof(GuestBinocular, weaponData) == 0x104, "GuestBinocular.weaponData");
_Static_assert(offsetof(GuestBinocular, zoomActive) == 0x1B0, "GuestBinocular.zoomActive");
_Static_assert(offsetof(GuestBinocular, overlayRef) == 0x1C0, "GuestBinocular.overlayRef");

/* BinocularOverlay's inline grid: three 0x40x0xE word arrays and a mode word. */
typedef struct GuestBinocularGrid {
    uint32_t cells[3][0x40][0x0E];  /* 0x000: lower, middle, upper rows */
    int32_t mode;                   /* 0x2A00 */
    uint8_t pad[4];                 /* 0x2A04 */
} GuestBinocularGrid;
_Static_assert(sizeof(GuestBinocularGrid) == 0x2A08, "GuestBinocularGrid");
_Static_assert(offsetof(GuestBinocularGrid, mode) == 0x2A00, "GuestBinocularGrid.mode");

typedef struct GuestBinocularOverlay {
    GuestTask task;                 /* 0x00 */
    uint32_t text;                  /* 0x20 */
    uint32_t letters[4];            /* 0x24 */
    uint32_t unk34;                 /* 0x34 */
    uint8_t matrix[0x28];           /* 0x38 */
    GuestVec3d pos;                 /* 0x60: 6-word position (0x60..0x77) */
    uint32_t fovBits;               /* 0x78 */
    uint32_t dir[3];                /* 0x7C: Vec3f bits */
    uint8_t pad88[0x130 - 0x88];
    int32_t handleCount;            /* 0x130 */
    int32_t field134;               /* 0x134 */
    uint32_t randomSeed;            /* 0x138 */
    uint8_t pad13C[0x144 - 0x13C];
    uint32_t field144;              /* 0x144 */
    uint32_t field148;              /* 0x148 */
    GuestBinocularGrid grid;        /* 0x14C */
    uint8_t vuMeters[12][0x14];     /* 0x2B54 */
    uint32_t targetSlots[0x6E];     /* 0x2C44 */
    uint8_t tail[0x2E00 - 0x2DFC];
} GuestBinocularOverlay;
_Static_assert(sizeof(GuestBinocularOverlay) == 0x2E00, "GuestBinocularOverlay");
_Static_assert(offsetof(GuestBinocularOverlay, text) == 0x20, "GuestBinocularOverlay.text");
_Static_assert(offsetof(GuestBinocularOverlay, letters) == 0x24, "GuestBinocularOverlay.letters");
_Static_assert(offsetof(GuestBinocularOverlay, unk34) == 0x34, "GuestBinocularOverlay.unk34");
_Static_assert(offsetof(GuestBinocularOverlay, matrix) == 0x38, "GuestBinocularOverlay.matrix");
_Static_assert(offsetof(GuestBinocularOverlay, pos) == 0x60, "GuestBinocularOverlay.pos");
_Static_assert(offsetof(GuestBinocularOverlay, dir) == 0x7C, "GuestBinocularOverlay.dir");

/* facades/cameracontroltask.c CameraControl view (0x2C). */
typedef struct GuestCameraControl {
    GuestTask task;                 /* 0x00 */
    uint32_t camera;                /* 0x20 */
    uint32_t listener;              /* 0x24 */
    uint32_t microphone;            /* 0x28 */
} GuestCameraControl;
_Static_assert(sizeof(GuestCameraControl) == 0x2C, "GuestCameraControl");
_Static_assert(offsetof(GuestCameraControl, camera) == 0x20, "GuestCameraControl.camera");

/* litmap/lensflare.c Lensflare (0x98), LensflareItem (0x40), and Dirlight view. */
typedef struct GuestLensflare {
    GuestTask task;                 /* 0x00 */
    uint8_t unk20[0x48];            /* 0x20 */
    uint32_t world;                 /* 0x68 */
    uint32_t dir[3];                /* 0x6C: Vec3f bits */
    uint32_t color[3];              /* 0x78: Vec3f bits */
    int32_t lightId;                /* 0x84 */
    int32_t unk88[4];               /* 0x88 */
} GuestLensflare;
_Static_assert(sizeof(GuestLensflare) == 0x98, "GuestLensflare");
_Static_assert(offsetof(GuestLensflare, world) == 0x68, "GuestLensflare.world");
_Static_assert(offsetof(GuestLensflare, dir) == 0x6C, "GuestLensflare.dir");
_Static_assert(offsetof(GuestLensflare, color) == 0x78, "GuestLensflare.color");
_Static_assert(offsetof(GuestLensflare, lightId) == 0x84, "GuestLensflare.lightId");
_Static_assert(offsetof(GuestLensflare, unk88) == 0x88, "GuestLensflare.unk88");

typedef struct GuestLensflareItem {
    GuestTask task;                 /* 0x00 */
    uint32_t world;                 /* 0x20 */
    uint32_t size;                  /* 0x24: float bits */
    uint32_t range;                 /* 0x28: float bits */
    uint32_t color[3];              /* 0x2C: Vec3f bits */
    uint32_t texture;               /* 0x38 */
    int32_t textureIndex;           /* 0x3C */
} GuestLensflareItem;
_Static_assert(sizeof(GuestLensflareItem) == 0x40, "GuestLensflareItem");
_Static_assert(offsetof(GuestLensflareItem, world) == 0x20, "GuestLensflareItem.world");
_Static_assert(offsetof(GuestLensflareItem, size) == 0x24, "GuestLensflareItem.size");
_Static_assert(offsetof(GuestLensflareItem, range) == 0x28, "GuestLensflareItem.range");
_Static_assert(offsetof(GuestLensflareItem, color) == 0x2C, "GuestLensflareItem.color");
_Static_assert(offsetof(GuestLensflareItem, texture) == 0x38, "GuestLensflareItem.texture");
_Static_assert(offsetof(GuestLensflareItem, textureIndex) == 0x3C, "GuestLensflareItem.textureIndex");

typedef struct GuestDirlight {
    GuestTask task;                 /* 0x00 */
    uint32_t world;                 /* 0x20 */
    uint32_t dir[3];                /* 0x24: Vec3f bits */
    uint32_t color[3];              /* 0x30: Vec3f bits */
    uint32_t ambient[3];            /* 0x3C: Vec3f bits */
    uint32_t light;                 /* 0x48: Light * */
    uint8_t unk4C;                  /* 0x4C */
    uint8_t on;                     /* 0x4D */
    uint8_t unk4E[2];               /* 0x4E */
    uint32_t unk50;                 /* 0x50: float bits */
    uint32_t minTime;               /* 0x54: float bits */
    uint32_t maxTime;               /* 0x58: float bits */
    uint32_t time;                  /* 0x5C: float bits */
    uint32_t slot;                  /* 0x60: void ** */
} GuestDirlight;
_Static_assert(sizeof(GuestDirlight) == 0x64, "GuestDirlight");
_Static_assert(offsetof(GuestDirlight, world) == 0x20, "GuestDirlight.world");
_Static_assert(offsetof(GuestDirlight, dir) == 0x24, "GuestDirlight.dir");
_Static_assert(offsetof(GuestDirlight, color) == 0x30, "GuestDirlight.color");
_Static_assert(offsetof(GuestDirlight, ambient) == 0x3C, "GuestDirlight.ambient");
_Static_assert(offsetof(GuestDirlight, light) == 0x48, "GuestDirlight.light");
_Static_assert(offsetof(GuestDirlight, time) == 0x5C, "GuestDirlight.time");
_Static_assert(offsetof(GuestDirlight, slot) == 0x60, "GuestDirlight.slot");

typedef struct GuestDirlightKeyframe {
    GuestTask task;                 /* 0x00 */
    uint32_t angleY;                /* 0x20: float bits */
    uint32_t angleZ;                /* 0x24: float bits */
    uint32_t dir[3];                /* 0x28: Vec3f bits */
    uint32_t color[3];              /* 0x34: Vec3f bits */
    uint32_t ambient[3];            /* 0x40: Vec3f bits */
    uint32_t editTime;              /* 0x4C: float bits */
    uint32_t time;                  /* 0x50: float bits */
} GuestDirlightKeyframe;
_Static_assert(sizeof(GuestDirlightKeyframe) == 0x54, "GuestDirlightKeyframe");
_Static_assert(offsetof(GuestDirlightKeyframe, dir) == 0x28, "GuestDirlightKeyframe.dir");
_Static_assert(offsetof(GuestDirlightKeyframe, color) == 0x34, "GuestDirlightKeyframe.color");
_Static_assert(offsetof(GuestDirlightKeyframe, ambient) == 0x40, "GuestDirlightKeyframe.ambient");
_Static_assert(offsetof(GuestDirlightKeyframe, editTime) == 0x4C, "GuestDirlightKeyframe.editTime");
_Static_assert(offsetof(GuestDirlightKeyframe, time) == 0x50, "GuestDirlightKeyframe.time");

typedef struct GuestVarString {
    uint32_t text;                 /* 0x00 */
    uint32_t expanded;             /* 0x04 */
    uint32_t expr;                 /* 0x08 */
    uint32_t refs[16];            /* 0x0C */
    uint32_t refCount;             /* 0x4C */
} GuestVarString;
_Static_assert(sizeof(GuestVarString) == 0x50, "GuestVarString");
_Static_assert(offsetof(GuestVarString, text) == 0x00, "GuestVarString.text");
_Static_assert(offsetof(GuestVarString, expanded) == 0x04, "GuestVarString.expanded");
_Static_assert(offsetof(GuestVarString, expr) == 0x08, "GuestVarString.expr");
_Static_assert(offsetof(GuestVarString, refs) == 0x0C, "GuestVarString.refs");
_Static_assert(offsetof(GuestVarString, refCount) == 0x4C, "GuestVarString.refCount");

/* menu/menutypes.h ToggleBox guest layout. */
typedef struct GuestToggleBox {
    GuestMenuWindow window;         /* 0x00 */
    char label[0x40];               /* 0x54 */
    uint32_t left;                  /* 0x94: MenuWindow * */
    uint32_t right;                 /* 0x98: MenuWindow * */
    uint32_t yes;                   /* 0x9C: Text * */
    uint32_t no;                    /* 0xA0: Text * */
    int32_t isOn;                   /* 0xA4 */
    uint8_t registered;             /* 0xA8 */
    uint8_t padA9[3];               /* 0xA9 */
    GuestVarString value;           /* 0xAC */
    GuestVarString forward;         /* 0xFC */
} GuestToggleBox;
_Static_assert(sizeof(GuestToggleBox) == 0x14C, "GuestToggleBox");
_Static_assert(offsetof(GuestToggleBox, label) == 0x54, "GuestToggleBox.label");
_Static_assert(offsetof(GuestToggleBox, left) == 0x94, "GuestToggleBox.left");
_Static_assert(offsetof(GuestToggleBox, right) == 0x98, "GuestToggleBox.right");
_Static_assert(offsetof(GuestToggleBox, yes) == 0x9C, "GuestToggleBox.yes");
_Static_assert(offsetof(GuestToggleBox, no) == 0xA0, "GuestToggleBox.no");
_Static_assert(offsetof(GuestToggleBox, isOn) == 0xA4, "GuestToggleBox.isOn");
_Static_assert(offsetof(GuestToggleBox, registered) == 0xA8, "GuestToggleBox.registered");
_Static_assert(offsetof(GuestToggleBox, value) == 0xAC, "GuestToggleBox.value");
_Static_assert(offsetof(GuestToggleBox, forward) == 0xFC, "GuestToggleBox.forward");


typedef struct GuestChunk {
    uint32_t id;                    /* 0x00 */
    uint32_t size;                  /* 0x04 */
    uint32_t align;                 /* 0x08 */
    uint32_t next;                  /* 0x0C */
    uint32_t form;                  /* 0x10 */
} GuestChunk;
_Static_assert(sizeof(GuestChunk) == 0x14, "GuestChunk");
_Static_assert(offsetof(GuestChunk, id) == 0x00, "GuestChunk.id");
_Static_assert(offsetof(GuestChunk, size) == 0x04, "GuestChunk.size");
_Static_assert(offsetof(GuestChunk, align) == 0x08, "GuestChunk.align");
_Static_assert(offsetof(GuestChunk, next) == 0x0C, "GuestChunk.next");
_Static_assert(offsetof(GuestChunk, form) == 0x10, "GuestChunk.form");

typedef struct GuestTerminal {
    GuestTask task;          /* 0x00 */
    uint8_t pad20[0x6C - 0x20];
    uint32_t model;          /* 0x6C */
    uint8_t pad70[0x98 - 0x70];
    float rangeA;            /* 0x98 */
    float rangeB;            /* 0x9C */
    float rangeC;            /* 0xA0 */
    uint8_t padA4[0x238 - 0xA4];
    uint8_t in_use;          /* 0x238 */
    uint8_t last_in_use;     /* 0x239 */
    uint8_t unk23A[2];       /* 0x23A */
    uint32_t use_tick;       /* 0x23C */
    uint8_t on;              /* 0x240 */
    uint8_t hacked;          /* 0x241 */
    uint8_t hacked_tick;     /* 0x242 */
    uint8_t unk243;          /* 0x243 */
    uint32_t hack_tick;      /* 0x244 */
    uint8_t field248;        /* 0x248 */
    uint8_t unk249[3];       /* 0x249 */
    uint32_t field24c;       /* 0x24C */
    uint8_t varString[0x50]; /* 0x250 */
} GuestTerminal;
_Static_assert(sizeof(GuestTerminal) == 0x2A0, "GuestTerminal");
_Static_assert(offsetof(GuestTerminal, model) == 0x6C, "GuestTerminal.model");
_Static_assert(offsetof(GuestTerminal, in_use) == 0x238, "GuestTerminal.in_use");
_Static_assert(offsetof(GuestTerminal, last_in_use) == 0x239, "GuestTerminal.last_in_use");
_Static_assert(offsetof(GuestTerminal, use_tick) == 0x23C, "GuestTerminal.use_tick");
_Static_assert(offsetof(GuestTerminal, on) == 0x240, "GuestTerminal.on");
_Static_assert(offsetof(GuestTerminal, hacked) == 0x241, "GuestTerminal.hacked");
_Static_assert(offsetof(GuestTerminal, hacked_tick) == 0x242, "GuestTerminal.hacked_tick");
_Static_assert(offsetof(GuestTerminal, hack_tick) == 0x244, "GuestTerminal.hack_tick");
_Static_assert(offsetof(GuestTerminal, varString) == 0x250, "GuestTerminal.varString");

/* core/coretypes.h RenderMode/RenderModeMethod, transctx Scene, animtrig LODSettings,
 * dxinit PolyList partial view. */
typedef struct GuestRenderModeEntry {
    uint32_t name;                  /* 0x00 */
    uint32_t methods[128];          /* 0x04 */
    uint8_t used;                   /* 0x204 */
    uint8_t tail[3];                /* 0x205 */
} GuestRenderModeEntry;
_Static_assert(sizeof(GuestRenderModeEntry) == 0x208, "GuestRenderModeEntry");
_Static_assert(offsetof(GuestRenderModeEntry, methods) == 0x04, "GuestRenderModeEntry.methods");
_Static_assert(offsetof(GuestRenderModeEntry, used) == 0x204, "GuestRenderModeEntry.used");

typedef struct GuestRenderModeMethod {
    uint32_t name;                  /* 0x00 */
    uint8_t used;                   /* 0x04 */
    uint8_t tail[3];                /* 0x05 */
} GuestRenderModeMethod;
_Static_assert(sizeof(GuestRenderModeMethod) == 0x08, "GuestRenderModeMethod");
_Static_assert(offsetof(GuestRenderModeMethod, used) == 0x04, "GuestRenderModeMethod.used");

typedef struct GuestScene {
    uint32_t next;                  /* 0x00 */
    uint32_t prev;                  /* 0x04 */
    int32_t renderMode;             /* 0x08 */
    uint32_t clip[3];               /* 0x0C: RenderNode; clip[1] is 0x10 */
    uint32_t x;                     /* 0x18: float bits */
    uint32_t y;                     /* 0x1C: float bits */
    uint32_t w;                     /* 0x20: float bits */
    uint32_t h;                     /* 0x24: float bits */
    uint32_t halfW;                 /* 0x28: float bits */
    uint32_t halfH;                 /* 0x2C: float bits */
    uint32_t minX;                  /* 0x30: float bits */
    uint32_t minY;                  /* 0x34: float bits */
    uint32_t maxX;                  /* 0x38: float bits */
    uint32_t maxY;                  /* 0x3C: float bits */
    int32_t queueCount;             /* 0x40 */
    uint32_t queues;                /* 0x44: RenderNode * */
    uint32_t extra;                 /* 0x48: RenderNode * */
} GuestScene;
_Static_assert(sizeof(GuestScene) == 0x4C, "GuestScene");
_Static_assert(offsetof(GuestScene, renderMode) == 0x08, "GuestScene.renderMode");
_Static_assert(offsetof(GuestScene, clip) == 0x0C, "GuestScene.clip");
_Static_assert(offsetof(GuestScene, x) == 0x18, "GuestScene.x");
_Static_assert(offsetof(GuestScene, minX) == 0x30, "GuestScene.minX");
_Static_assert(offsetof(GuestScene, maxY) == 0x3C, "GuestScene.maxY");
_Static_assert(offsetof(GuestScene, queueCount) == 0x40, "GuestScene.queueCount");
_Static_assert(offsetof(GuestScene, queues) == 0x44, "GuestScene.queues");
_Static_assert(offsetof(GuestScene, extra) == 0x48, "GuestScene.extra");

typedef struct GuestLODSettings {
    GuestTask task;                 /* 0x00 */
    uint32_t splineDetail;          /* 0x20: float bits */
    uint32_t rigidDetail;           /* 0x24: float bits */
    uint32_t boneDetail;            /* 0x28: float bits */
    uint32_t splineCull;            /* 0x2C: float bits */
    uint32_t rigidCull;             /* 0x30: float bits */
    uint32_t boneCull;              /* 0x34: float bits */
    uint32_t blend;                 /* 0x38: float bits */
    uint32_t range;                 /* 0x3C: float bits */
} GuestLODSettings;
_Static_assert(sizeof(GuestLODSettings) == 0x40, "GuestLODSettings");
_Static_assert(offsetof(GuestLODSettings, splineDetail) == 0x20, "GuestLODSettings.splineDetail");
_Static_assert(offsetof(GuestLODSettings, blend) == 0x38, "GuestLODSettings.blend");
_Static_assert(offsetof(GuestLODSettings, range) == 0x3C, "GuestLODSettings.range");

typedef struct GuestPolyList {
    GuestTask task;                 /* 0x00 */
    uint32_t position[6];           /* 0x20: six dwords of the position */
    uint8_t unk38[0x30];            /* 0x38 */
    uint32_t world;                 /* 0x68: Terrain * */
    uint32_t tris;                  /* 0x6C */
    uint32_t rotation[10];          /* 0x70: ten dwords of the rotation */
    uint32_t unusedMode;            /* 0x98 */
    uint32_t count;                 /* 0x9C */
    uint32_t flags;                 /* 0xA0 */
    uint32_t lit;                   /* 0xA4 */
    int32_t inWorld;                /* 0xA8 */
    uint32_t unkAC;                 /* 0xAC */
    uint32_t unkB0;                 /* 0xB0 */
    uint32_t taskRef;               /* 0xB4: TaskRef slot */
} GuestPolyList;
_Static_assert(sizeof(GuestPolyList) == 0xB8, "GuestPolyList");
_Static_assert(offsetof(GuestPolyList, position) == 0x20, "GuestPolyList.position");
_Static_assert(offsetof(GuestPolyList, world) == 0x68, "GuestPolyList.world");
_Static_assert(offsetof(GuestPolyList, tris) == 0x6C, "GuestPolyList.tris");
_Static_assert(offsetof(GuestPolyList, rotation) == 0x70, "GuestPolyList.rotation");
_Static_assert(offsetof(GuestPolyList, unusedMode) == 0x98, "GuestPolyList.unusedMode");
_Static_assert(offsetof(GuestPolyList, count) == 0x9C, "GuestPolyList.count");
_Static_assert(offsetof(GuestPolyList, flags) == 0xA0, "GuestPolyList.flags");
_Static_assert(offsetof(GuestPolyList, lit) == 0xA4, "GuestPolyList.lit");
_Static_assert(offsetof(GuestPolyList, inWorld) == 0xA8, "GuestPolyList.inWorld");
_Static_assert(offsetof(GuestPolyList, taskRef) == 0xB4, "GuestPolyList.taskRef");

/* haze/hazetypes.h Camera guest layout (0x60). */
typedef struct GuestCamera {
    uint32_t axes[0x0A];             /* 0x00: 10-word transform block */
    GuestVec3d pos;                 /* 0x28 */
    float fov;                      /* 0x40 */
    float aspect;                   /* 0x44 */
    float priority;                 /* 0x48 */
    int32_t frame;                  /* 0x4C */
    int32_t count;                  /* 0x50 */
    uint32_t owner;                 /* 0x54 */
    int32_t unk58;                  /* 0x58 */
    int32_t unk5C;                  /* 0x5C */
} GuestCamera;
_Static_assert(sizeof(GuestCamera) == 0x60, "GuestCamera");
_Static_assert(offsetof(GuestCamera, pos) == 0x28, "GuestCamera.pos");
_Static_assert(offsetof(GuestCamera, frame) == 0x4C, "GuestCamera.frame");
_Static_assert(offsetof(GuestCamera, count) == 0x50, "GuestCamera.count");
_Static_assert(offsetof(GuestCamera, owner) == 0x54, "GuestCamera.owner");

/* sound/soundtypes.h CellMask view and levelflow/guardgen.c GuardGenerator layout. */
typedef struct GuestCellMask {
    uint32_t item;                  /* 0x00: CellMask ** */
    int32_t shift;                  /* 0x04 */
    int32_t size;                   /* 0x08 */
    uint8_t bits[];                 /* 0x0C */
} GuestCellMask;
_Static_assert(offsetof(GuestCellMask, item) == 0x00, "GuestCellMask.item");
_Static_assert(offsetof(GuestCellMask, shift) == 0x04, "GuestCellMask.shift");
_Static_assert(offsetof(GuestCellMask, size) == 0x08, "GuestCellMask.size");
_Static_assert(offsetof(GuestCellMask, bits) == 0x0C, "GuestCellMask.bits");

typedef struct GuestGuardGenerator {
    GuestTask task;                 /* 0x00 */
    uint8_t on[0x50];               /* 0x20: VarString */
    uint8_t isOn;                   /* 0x70 */
    uint8_t registered;             /* 0x71 */
    uint8_t isSpawned;              /* 0x72 */
    uint8_t unk73;                  /* 0x73 */
    int32_t nSpawns;                /* 0x74 */
    int32_t maxSpawns;              /* 0x78 */
    uint32_t tree;                  /* 0x7C: GuardTemplate * */
} GuestGuardGenerator;
_Static_assert(sizeof(GuestGuardGenerator) == 0x80, "GuestGuardGenerator");
_Static_assert(offsetof(GuestGuardGenerator, on) == 0x20, "GuestGuardGenerator.on");
_Static_assert(offsetof(GuestGuardGenerator, isOn) == 0x70, "GuestGuardGenerator.isOn");
_Static_assert(offsetof(GuestGuardGenerator, registered) == 0x71, "GuestGuardGenerator.registered");
_Static_assert(offsetof(GuestGuardGenerator, isSpawned) == 0x72, "GuestGuardGenerator.isSpawned");
_Static_assert(offsetof(GuestGuardGenerator, nSpawns) == 0x74, "GuestGuardGenerator.nSpawns");
_Static_assert(offsetof(GuestGuardGenerator, maxSpawns) == 0x78, "GuestGuardGenerator.maxSpawns");
_Static_assert(offsetof(GuestGuardGenerator, tree) == 0x7C, "GuestGuardGenerator.tree");

/* task/tasktypes.h TaskType entry (0x30), task.h TaskEvent (6), QTaskList. */
typedef struct GuestTaskTypeEntry {
    uint32_t name;                  /* 0x00: guest pointer to string */
    uint8_t fields04[0x24 - 0x04];
    uint8_t pooled;                 /* 0x24 */
    uint8_t used;                   /* 0x25 */
    uint8_t unk26[2];               /* 0x26 */
    uint16_t mask;                  /* 0x28 */
    uint16_t unk2A;                 /* 0x2A */
    uint32_t flags;                 /* 0x2C */
} GuestTaskTypeEntry;
_Static_assert(sizeof(GuestTaskTypeEntry) == 0x30, "GuestTaskTypeEntry");
_Static_assert(offsetof(GuestTaskTypeEntry, name) == 0x00, "GuestTaskTypeEntry.name");
_Static_assert(offsetof(GuestTaskTypeEntry, pooled) == 0x24, "GuestTaskTypeEntry.pooled");
_Static_assert(offsetof(GuestTaskTypeEntry, used) == 0x25, "GuestTaskTypeEntry.used");
_Static_assert(offsetof(GuestTaskTypeEntry, flags) == 0x2C, "GuestTaskTypeEntry.flags");

typedef struct GuestTaskEvent {
    uint16_t type;                  /* 0x00 */
    uint8_t used;                   /* 0x02 */
    uint8_t flag;                   /* 0x03 */
    uint16_t unk4;                  /* 0x04 */
} GuestTaskEvent;
_Static_assert(sizeof(GuestTaskEvent) == 6, "GuestTaskEvent");
_Static_assert(offsetof(GuestTaskEvent, type) == 0x00, "GuestTaskEvent.type");
_Static_assert(offsetof(GuestTaskEvent, used) == 0x02, "GuestTaskEvent.used");
_Static_assert(offsetof(GuestTaskEvent, flag) == 0x03, "GuestTaskEvent.flag");

typedef struct GuestQTaskList {
    int32_t count;                  /* 0x00 */
    int32_t max;                    /* 0x04 */
    uint32_t items[];               /* 0x08 */
} GuestQTaskList;
_Static_assert(offsetof(GuestQTaskList, count) == 0x00, "GuestQTaskList.count");
_Static_assert(offsetof(GuestQTaskList, max) == 0x04, "GuestQTaskList.max");
_Static_assert(offsetof(GuestQTaskList, items) == 0x08, "GuestQTaskList.items");

/* mission/missiontypes.h ConditionalContainer, define/definetypes.h SoundDef
 * base, transctx SoundParams, flatwater SoundManager views. */
typedef struct GuestConditionalContainer {
    GuestTask task;                 /* 0x00 */
    uint8_t cond[0x50];             /* 0x20: VarString */
    uint8_t onTrue[0x50];           /* 0x70: VarString */
    uint8_t onFalse[0x50];          /* 0xC0: VarString */
    uint8_t active;                 /* 0x110 */
    uint8_t registered;             /* 0x111 */
    uint8_t shown;                  /* 0x112 */
    uint8_t pad113;                 /* 0x113 */
} GuestConditionalContainer;
_Static_assert(sizeof(GuestConditionalContainer) == 0x114, "GuestConditionalContainer");
_Static_assert(offsetof(GuestConditionalContainer, cond) == 0x20, "GuestConditionalContainer.cond");
_Static_assert(offsetof(GuestConditionalContainer, onTrue) == 0x70, "GuestConditionalContainer.onTrue");
_Static_assert(offsetof(GuestConditionalContainer, onFalse) == 0xC0, "GuestConditionalContainer.onFalse");
_Static_assert(offsetof(GuestConditionalContainer, active) == 0x110, "GuestConditionalContainer.active");
_Static_assert(offsetof(GuestConditionalContainer, registered) == 0x111, "GuestConditionalContainer.registered");
_Static_assert(offsetof(GuestConditionalContainer, shown) == 0x112, "GuestConditionalContainer.shown");

typedef struct GuestSoundDefBase {
    GuestTask task;                 /* 0x00 */
    uint32_t bucket;                /* 0x20 */
    uint32_t hash;                  /* 0x24 */
    int32_t id;                     /* 0x28 */
    uint32_t flags;                 /* 0x2C */
    uint8_t params[0x88 - 0x30];    /* 0x30: SoundParams */
    uint8_t pos[0x18];              /* 0x88: Vec3d */
    uint32_t offset[6];             /* 0xA0: Vec3d bits */
} GuestSoundDefBase;
_Static_assert(offsetof(GuestSoundDefBase, bucket) == 0x20, "GuestSoundDefBase.bucket");
_Static_assert(offsetof(GuestSoundDefBase, hash) == 0x24, "GuestSoundDefBase.hash");
_Static_assert(offsetof(GuestSoundDefBase, id) == 0x28, "GuestSoundDefBase.id");
_Static_assert(offsetof(GuestSoundDefBase, flags) == 0x2C, "GuestSoundDefBase.flags");
_Static_assert(offsetof(GuestSoundDefBase, pos) == 0x88, "GuestSoundDefBase.pos");
_Static_assert(offsetof(GuestSoundDefBase, offset) == 0xA0, "GuestSoundDefBase.offset");

typedef struct GuestSoundParams {
    uint32_t volume;                /* 0x00: float bits */
    uint32_t pitch;                 /* 0x04: float bits */
    uint32_t pan;                   /* 0x08: float bits */
    uint32_t unkC;                  /* 0x0C */
    uint32_t minDist[2];            /* 0x10: double bits */
    uint32_t maxDist[2];            /* 0x18: double bits */
    uint32_t field20[13];           /* 0x20 */
    uint8_t pad54[4];
} GuestSoundParams;
_Static_assert(sizeof(GuestSoundParams) == 0x58, "GuestSoundParams");
_Static_assert(offsetof(GuestSoundParams, volume) == 0x00, "GuestSoundParams.volume");
_Static_assert(offsetof(GuestSoundParams, minDist) == 0x10, "GuestSoundParams.minDist");
_Static_assert(offsetof(GuestSoundParams, maxDist) == 0x18, "GuestSoundParams.maxDist");

typedef struct GuestSoundManager {
    GuestTask task;                 /* 0x00 */
    uint8_t name[0x20];             /* 0x20 */
    uint32_t sound;                 /* 0x40: Task ** */
} GuestSoundManager;
_Static_assert(sizeof(GuestSoundManager) == 0x44, "GuestSoundManager");
_Static_assert(offsetof(GuestSoundManager, name) == 0x20, "GuestSoundManager.name");
_Static_assert(offsetof(GuestSoundManager, sound) == 0x40, "GuestSoundManager.sound");

/* Recovered from the US binary and the reference weapon/weapontypes.h. */
#define US_WEAPON_TYPE_SIZE 0x6E8u
#define US_WEAPON_TYPES_BASE 0x0056E258u
#define US_SKELETONS_BASE 0x00A542F0u
#define US_ANIM_SETS_BASE 0x00A538F0u
#define US_D3D_CALLBACK_POOL_BASE 0x00BCAD20u
#define US_HEIGHTMAP_RANDOM_BASE 0x00A7B138u

/* Guest data: BoneObj module (US v1.0 layout).
 * Addresses verified against BoneObj_Init (0x004D2C30): its five Pool_Init
 * calls and trailing globals occupy 0xA545F0-0xA54688. The 0xB01Axx values
 * were unverified earlier-pass placeholders that left the real pools zeroed. */
#define US_BONEOBJ_SMOOTH_ADDR      0x00A54678u
#define US_BONEOBJ_FADE_POOL_ADDR   0x00A54640u
#define US_BONEOBJ_INST_POOL_ADDR   0x00A54620u
#define US_BONEOBJ_ORIENT_POOL_ADDR 0x00A54608u
#define US_BONEOBJ_NODE_POOL_ADDR   0x00A54660u
#define US_BONEOBJ_SOURCE_POOL_ADDR 0x00A545F0u
#define US_BONEOBJ_UNUSED0_ADDR    0x00A54684u
#define US_BONEOBJ_UNUSED1_ADDR    0x00A54688u
#define US_BONEOBJ_TICKS_ADDR      0x00A54658u
#define US_BONE_COUNT               0x40u

/* Guest data: LensFlare module (US v1.0 layout). */
#define US_LENSFLARE_POOL_ADDR      0x00A800D0u
#define US_LENSFLARE_GLOW_POOL_ADDR 0x00B015A0u

/* Guest data: CellMask module (US v1.0 layout). */
#define US_CELLMASK_POOL_ADDR      0x00B019E0u
#define US_CELLMASK_EVENT_ADDR     0x00A5E408u

/* Guest data: D3DTex module (US v1.0 layout). */
#define US_D3DTEX_POOL_ADDR        0x00A7C128u

/* Guest data: DebugText module (US v1.0 layout). */
#define US_DEBUG_TEXT_FONT_ADDR       0x00A5EBD4u
#define US_DEBUG_TEXT_WIN_ADDR        0x00A5EBD0u
#define US_DEBUG_TEXT_OWN_SCENE_ADDR  0x005488D8u
#define US_DEBUG_TEXT_TASK_ADDR       0x00A5EA70u
#define US_DEBUG_TEXT_SCENE_ADDR      0x00A5EB80u

/* Guest data: Resource module (US v1.0 layout). */
#define US_RESOURCE_LIST_ADDR      0x00943E38u
#define US_RESOURCE_POOL_ADDR      0x00943E20u
#define US_RESOURCE_UNUSED_ADDR    0x00943B90u

/* Guest data: CubeModifier module (US v1.0 layout). */
#define US_CUBE_MODIFIERS_BASE     0x00A843ACu

/* Guest data: HumanCamera module (US v1.0 layout). */
#define US_HUMAN_CAMERA_LIST_SIZE  128u

/* Guest data: Light module (US v1.0 layout). */
#define US_LIGHT_POOL_ADDR         0x00B041E0u

/* Guest data: FileAlias module (US v1.0 layout). */
#define US_FILE_ALIAS_MAX          32u

/* Guest data: QCube object module (US v1.0 layout). */
#define US_QCUBE_CACHE_COUNT       2048u
#define US_QCUBE_POOL0_ADDR        0x00B12B60u
#define US_QCUBE_POOL1_ADDR        0x00B12C40u
#define US_QCUBE_POOL2_ADDR        0x00B16CC0u

/* Guest data: RenderMode module (US v1.0 layout). */
#define US_RENDER_MODE_MAX         8u
#define US_RENDER_MODE_METHOD_MAX  128u

/* Guest data: ParamEvent script module (US v1.0 layout). */
#define US_PARAM_EVENT_USED_BASE   0x00A758C8u

/* Guest data: Script module (US v1.0 layout). */
#define US_SCRIPT_WARNING_STACK_BASE  0x00A965C0u
#define US_SCRIPT_REF_COUNT_ADDR      0x00A43E8Cu
#define US_SCRIPT_REF_FREE_LIST_BASE  0x00A43EB0u

/* Guest data: collision bump table (US v1.0 layout). */
#define US_COLL_BUMP_LIST_BASE     0x00B97D40u
#define US_COLL_BUMP_DEPTH_ADDR    0x00B97DF4u
#define US_COLL_BUMP_TOP_ADDR      0x00BA2058u

/* Guest data: TaskNote / misc strings (US v1.0 layout). */
#define US_EMPTY_STRING_ADDR       0x00567C74u

/* Guest data: palette slots (US v1.0 layout). Slots are 1-based; the host
 * array starts one byte above the [base-1 + slot] addressing in the binary. */
#define US_PALETTE_SLOTS_BASE      0x00A7CEC8u

/* Guest table bases (US v1.0); strides/counts verified from the image. */
#define US_HUMAN_CAMERA_LIST_BASE  0x005C1188u
#define US_FILE_ALIASES_BASE       0x00942330u
#define US_QCUBE_CACHE_BASE        0x00B04350u
#define US_TASK_STACK_BASE         0x00AFA6E0u
#define US_RENDER_MODES_BASE       0x00A950A0u
#define US_RENDER_METHODS_BASE     0x00A94A80u
#define US_RENDER_CURRENT_BASE     0x00A94E80u
#define US_AREA_CRITERIA_BASE      0x00A7A640u

/* ---- Guest layouts for active natives (US v1.0) ---- */

/* anim/animtypes.h: AnimDesc (pos at 0x8), PosTrack (keys at 0x4), PosKey.
 * PosKey stride 0x28; position[3] at 0x00, time at 0x0C. */
typedef struct GuestAnimDesc {
    uint32_t unk0[2];
    uint32_t pos;          /* 0x08: GuestAnimPosTrack* */
} GuestAnimDesc;

typedef struct GuestAnimPosTrack {
    uint32_t unk0;
    uint32_t keys;         /* 0x04: GuestAnimPosKey* */
} GuestAnimPosTrack;

typedef struct GuestAnimPosKey {
    uint32_t position[3];  /* 0x00 */
    uint32_t time;         /* 0x0C */
    uint8_t  unk10[0x18];  /* 0x10..0x27 */
} GuestAnimPosKey;

/* boneobj/boneobjtypes.h AnimInst guest layout (0x34). */
typedef struct GuestAnimInst {
    int32_t bone;                   /* 0x00 */
    int32_t id;                     /* 0x04 */
    uint32_t flags;                 /* 0x08 */
    uint32_t desc;                  /* 0x0C: AnimDesc * */
    float pos[3];                   /* 0x10 */
    float delta[3];                 /* 0x1C */
    float speed;                    /* 0x28 */
    float time;                     /* 0x2C */
    uint32_t cache;                 /* 0x30: KeyCache * */
} GuestAnimInst;
_Static_assert(sizeof(GuestAnimInst) == 0x34, "GuestAnimInst");
_Static_assert(offsetof(GuestAnimInst, desc) == 0x0C, "GuestAnimInst.desc");
_Static_assert(offsetof(GuestAnimInst, speed) == 0x28, "GuestAnimInst.speed");

/* AnimTask guest layout (animation/animtypes.h): the fields AnimTask_Create
 * initialises, with byte padding up to the 0x2015A-byte guest object. */
typedef struct GuestAnimTask {
    uint8_t task[0x20];         /* 0x0000: Task prefix */
    uint32_t field20;           /* 0x0020 */
    uint32_t field24;           /* 0x0024 */
    uint32_t field28;           /* 0x0028 */
    uint32_t field2C;           /* 0x002C */
    uint32_t field30;           /* 0x0030 */
    uint32_t field34;           /* 0x0034 */
    uint32_t scale38;           /* 0x0038: float 1.0 */
    uint32_t field3C;           /* 0x003C */
    uint32_t field40;           /* 0x0040 */
    uint32_t field44;           /* 0x0044 */
    uint32_t scale48;           /* 0x0048: float 1.0 */
    uint32_t field4C;           /* 0x004C */
    uint32_t field50;           /* 0x0050 */
    uint32_t field54;           /* 0x0054 */
    uint32_t scale58;           /* 0x0058: float 1.0 */
    uint32_t field5C;           /* 0x005C */
    uint32_t listNode;          /* 0x0060: Node in the AnimTask list */
    uint32_t field64;           /* 0x0064 */
    int32_t self;               /* 0x0068: guest address of this task */
    uint32_t channels[0x22];    /* 0x006C */
    union {
        struct {
            uint8_t fieldF4;    /* 0x00F4 */
            uint8_t padF5[3];   /* 0x00F5 */
            uint32_t fieldF8;   /* 0x00F8 */
        };
        uint32_t keys[0x8000];  /* 0x00F4: key frames */
        struct {
            uint8_t kind;           /* 0x00F4 */
            uint8_t kindPad[3];
            float value;            /* 0x00F8 */
        } keyRecords[0x4000];
    };
    uint8_t isRun;              /* 0x200F4 */
    uint8_t registered;         /* 0x200F5 */
    uint8_t pad200F6[2];        /* 0x200F6 */
    GuestVarString cond;        /* 0x200F8 */
    uint32_t field20148;        /* 0x20148 */
    uint32_t field2014C;        /* 0x2014C */
    uint32_t field20150;        /* 0x20150 */
    uint32_t field20154;        /* 0x20154 */
    uint8_t field20158;         /* 0x20158 */
    uint8_t field20159;         /* 0x20159 */
} GuestAnimTask;
_Static_assert(offsetof(GuestAnimTask, scale38) == 0x0038, "GuestAnimTask.scale38");
_Static_assert(offsetof(GuestAnimTask, scale48) == 0x0048, "GuestAnimTask.scale48");
_Static_assert(offsetof(GuestAnimTask, scale58) == 0x0058, "GuestAnimTask.scale58");
_Static_assert(offsetof(GuestAnimTask, listNode) == 0x0060, "GuestAnimTask.listNode");
_Static_assert(offsetof(GuestAnimTask, self) == 0x0068, "GuestAnimTask.self");
_Static_assert(offsetof(GuestAnimTask, channels) == 0x006C, "GuestAnimTask.channels");
_Static_assert(offsetof(GuestAnimTask, fieldF4) == 0x00F4, "GuestAnimTask.fieldF4");
_Static_assert(offsetof(GuestAnimTask, isRun) == 0x200F4, "GuestAnimTask.isRun");
_Static_assert(offsetof(GuestAnimTask, cond) == 0x200F8, "GuestAnimTask.cond");

/* boneobj/boneobjtypes.h Bone guest layout (0x84). */
typedef struct GuestBone {
    int32_t index;                  /* 0x00 */
    uint32_t flags;                 /* 0x04 */
    uint8_t unk08[0x74 - 0x08];     /* 0x08 */
    uint32_t field74;               /* 0x74: non-zero when a blend source is attached */
    uint8_t unk78[0x80 - 0x78];     /* 0x78 */
    uint32_t blend;                 /* 0x80: BlendNode * */
    uint8_t tail[0x84 - 0x84];      /* trailing pad */
} GuestBone;
_Static_assert(sizeof(GuestBone) == 0x84, "GuestBone");
_Static_assert(offsetof(GuestBone, flags) == 0x04, "GuestBone.flags");
_Static_assert(offsetof(GuestBone, field74) == 0x74, "GuestBone.field74");
_Static_assert(offsetof(GuestBone, blend) == 0x80, "GuestBone.blend");

/* nodereg/splinepath.h SplinePathNode guest layout (pos 0x20, matrix 0x38). */
typedef struct GuestSplinePathNode {
    GuestTask task;                 /* 0x00 */
    GuestVec3d pos;                 /* 0x20 */
    Matrix matrix;                  /* 0x38 */
    uint8_t tail[0x9C - 0x60];      /* 0x60: quat, tangent, ... */
    float stepScale[10];            /* 0x9C: per-step segment scale */
} GuestSplinePathNode;
_Static_assert(offsetof(GuestSplinePathNode, pos) == 0x20, "GuestSplinePathNode.pos");
_Static_assert(offsetof(GuestSplinePathNode, matrix) == 0x38, "GuestSplinePathNode.matrix");
_Static_assert(offsetof(GuestSplinePathNode, stepScale) == 0x9C, "GuestSplinePathNode.stepScale");

/* boneobj BoneDynCubeObj guest layout: model 0x74, matrix 0x78, radius 0xA0. */
typedef struct GuestBoneDynCubeObj {
    GuestTask task;                 /* 0x00 */
    GuestVec3d pos;                 /* 0x20 */
    uint8_t pad38[0x74 - 0x38];
    int32_t model;                  /* 0x74: VirModel * */
    Matrix matrix;                  /* 0x78 */
    float radius;                   /* 0xA0 */
    uint8_t padA4[0x18];            /* 0xA4 */
} GuestBoneDynCubeObj;
_Static_assert(offsetof(GuestBoneDynCubeObj, pos) == 0x20, "GuestBoneDynCubeObj.pos");
_Static_assert(offsetof(GuestBoneDynCubeObj, model) == 0x74, "GuestBoneDynCubeObj.model");
_Static_assert(offsetof(GuestBoneDynCubeObj, matrix) == 0x78, "GuestBoneDynCubeObj.matrix");
_Static_assert(offsetof(GuestBoneDynCubeObj, radius) == 0xA0, "GuestBoneDynCubeObj.radius");

/* boneobj/boneobjtypes.h OrientData guest layout: bone, mode, quat words. */
typedef struct GuestOrientData {
    int32_t bone;                   /* 0x00 */
    int32_t mode;                   /* 0x04 */
    uint32_t quat[5];               /* 0x08 */
} GuestOrientData;
_Static_assert(offsetof(GuestOrientData, quat) == 0x08, "GuestOrientData.quat");

/* splineobj/splineobjtypes.h SplineObj guest layout (0x5C+). */
typedef struct GuestSplineObj {
    GuestTask task;                 /* 0x00 */
    int32_t unk20;                  /* 0x20 */
    int32_t maxSegments;            /* 0x24 */
    float length;                   /* 0x28 */
    float pos[3];                   /* 0x2C */
    float oldPos[3];                /* 0x38 */
    float angle;                    /* 0x44 */
    float oldAngle;                 /* 0x48 */
    uint8_t snap;                   /* 0x4C */
    uint8_t collide;                /* 0x4D */
    uint8_t rigid;                  /* 0x4E */
    uint8_t autoOrient;             /* 0x4F */
} GuestSplineObj;
_Static_assert(offsetof(GuestSplineObj, length) == 0x28, "GuestSplineObj.length");
_Static_assert(offsetof(GuestSplineObj, pos) == 0x2C, "GuestSplineObj.pos");
_Static_assert(offsetof(GuestSplineObj, snap) == 0x4C, "GuestSplineObj.snap");
_Static_assert(offsetof(GuestSplineObj, collide) == 0x4D, "GuestSplineObj.collide");
_Static_assert(offsetof(GuestSplineObj, rigid) == 0x4E, "GuestSplineObj.rigid");
_Static_assert(offsetof(GuestSplineObj, autoOrient) == 0x4F, "GuestSplineObj.autoOrient");

/* boneobj/boneobjtypes.h BlendNode guest layout (0x1C). */
typedef struct GuestBlendNode {
    uint8_t unk00[0x0C];            /* 0x00 */
    uint32_t unk0C;                 /* 0x0C */
    uint32_t freeFn;                /* 0x10: callback */
    uint32_t unk14;                 /* 0x14 */
    uint32_t data;                  /* 0x18 */
} GuestBlendNode;
_Static_assert(offsetof(GuestBlendNode, freeFn) == 0x10, "GuestBlendNode.freeFn");
_Static_assert(offsetof(GuestBlendNode, data) == 0x18, "GuestBlendNode.data");

/* DebugText text window; grid is the first field. */
typedef struct GuestTextWin {
    uint32_t grid;         /* 0x00: Grid* */
    int32_t visible;       /* 0x04 */
    int32_t x;             /* 0x08 */
    int32_t y;             /* 0x0C */
    int32_t columns;       /* 0x10 */
    int32_t rows;          /* 0x14 */
    int32_t unk18;         /* 0x18 */
    int32_t unk1C;         /* 0x1C */
    int32_t unk20;         /* 0x20 */
} GuestTextWin;
_Static_assert(offsetof(GuestTextWin, visible) == 0x04, "GuestTextWin.visible");
_Static_assert(offsetof(GuestTextWin, columns) == 0x10, "GuestTextWin.columns");
_Static_assert(offsetof(GuestTextWin, rows) == 0x14, "GuestTextWin.rows");

/* core resource sentinel list head (intrusive list: head/tail/tailpred). */
typedef struct GuestResourceList {
    uint32_t head;         /* 0x00 */
    uint32_t tail;         /* 0x04 */
    uint32_t tailpred;     /* 0x08 */
} GuestResourceList;

/* human/humantypes.h camera list entry; stride 8, ref at 0, used at 5. */
typedef struct GuestHumanCameraEntry {
    uint32_t ref;          /* 0x00 */
    uint8_t  unk4;         /* 0x04 */
    uint8_t  used;         /* 0x05 */
    uint8_t  pad6[2];      /* 0x06 */
} GuestHumanCameraEntry;

/* misc file alias; stride 0x94: name[16]@0x00, path[128]@0x10, device@0x90. */
typedef struct GuestFileAlias {
    char     name[16];     /* 0x00 */
    char     path[128];    /* 0x10 */
    uint32_t device;       /* 0x90 */
} GuestFileAlias;

/* object QCube cache entry; stride 0x1C, frame@0, data@8. */
typedef struct GuestQCubeCacheEntry {
    int32_t  frame;        /* 0x00 */
    uint32_t unk4;         /* 0x04 */
    uint32_t data;         /* 0x08 */
    uint8_t  unkC[0x10];   /* 0x0C..0x1B */
} GuestQCubeCacheEntry;

/* render palette; slot index at 0x04. */
typedef struct GuestPalette {
    uint32_t unk0;         /* 0x00 */
    uint32_t slot;         /* 0x04 */
} GuestPalette;

/* render mode table; stride 0x208, name@0, used@0x204. */
typedef struct GuestRenderMode {
    uint32_t name;         /* 0x000 */
    uint8_t  unk4[0x200];  /* 0x004 */
    uint8_t  used;         /* 0x204 */
    uint8_t  pad205[3];    /* 0x205 */
} GuestRenderMode;

/* world area activate criterion; stride 12, used@0, name@4. */
typedef struct GuestAreaCriterion {
    uint8_t  used;         /* 0x00 */
    uint8_t  unk1[3];      /* 0x01 */
    uint32_t name;         /* 0x04: const char* */
    uint32_t unk8;         /* 0x08 */
} GuestAreaCriterion;

/* world terrain: per-hmp state holds the map array at 0xDD0; map stride 12. */
typedef struct GuestTerrainMap {
    uint32_t data;         /* 0x00 */
    uint32_t unk4[2];      /* 0x04 */
} GuestTerrainMap;

typedef struct GuestTerrainHmpState {
    uint8_t  unk0[0xDD0];  /* 0x000 */
    uint32_t hmp;          /* 0xDD0: GuestTerrainMap* */
} GuestTerrainHmpState;

/* keys/keys.c fixed-size input key queue (US 0x005C8B20).
 * Retail layout: uint32 keys[32] @0x00, int32 head @0x80, int32 count @0x84.
 * Pop reads keys[head], advances head and wraps at 32, decrements count;
 * Push writes the next slot (head + count) mod 32 while count < 31. */
#define US_KEY_QUEUE_BASE   0x005C8B20u
#define US_KEY_QUEUE_SLOTS  32
#define US_KEY_QUEUE_LIMIT  31   /* retail drops pushes once count reaches 31 */

typedef struct GuestKeyQueue {
    uint32_t keys[US_KEY_QUEUE_SLOTS]; /* 0x00: queued key codes */
    int32_t  head;                     /* 0x80: pop index, wraps at 32 */
    int32_t  count;                    /* 0x84: queued entries (<= 31) */
} GuestKeyQueue;
_Static_assert(sizeof(GuestKeyQueue) == 0x88, "GuestKeyQueue");
_Static_assert(offsetof(GuestKeyQueue, keys) == 0x00, "GuestKeyQueue.keys");
_Static_assert(offsetof(GuestKeyQueue, head) == 0x80, "GuestKeyQueue.head");
_Static_assert(offsetof(GuestKeyQueue, count) == 0x84, "GuestKeyQueue.count");

/* script/param range descriptor singletons (US 0x00A76BE0).
 * Three adjacent 8-byte { min, max } ranges stored as raw IEEE-754 bit
 * patterns (the decompiler represented the float constants as hex integers,
 * so no x87/float ABI is involved). Each Param_Range* accessor lazily
 * initialises its own descriptor and returns its guest pointer. The three
 * bases are in accessor order: Range01=BE0, Range0100=BE8, Range02=BF0. */
#define US_PARAM_RANGE_01_BASE    0x00A76BE0u  /* [0.0f, 1.0f]   */
#define US_PARAM_RANGE_0100_BASE  0x00A76BE8u  /* [0.0f, 100.0f] */
#define US_PARAM_RANGE_02_BASE    0x00A76BF0u  /* [0.0f, 2.0f]   */
#define US_PARAM_RANGE_01_MAX     0x3F800000u  /* 1.0f   */
#define US_PARAM_RANGE_02_MAX     0x40000000u  /* 2.0f   */
#define US_PARAM_RANGE_0100_MAX   0x42C80000u  /* 100.0f */

typedef struct GuestParamRange {
    uint32_t min_bits;   /* 0x00: lower bound, IEEE-754 bits (0.0f) */
    uint32_t max_bits;   /* 0x04: upper bound, IEEE-754 bits */
} GuestParamRange;
_Static_assert(sizeof(GuestParamRange) == 8, "GuestParamRange");
_Static_assert(offsetof(GuestParamRange, min_bits) == 0x00, "GuestParamRange.min_bits");
_Static_assert(offsetof(GuestParamRange, max_bits) == 0x04, "GuestParamRange.max_bits");

/* weapon/ammo type table (US 0x005BE3E0). AmmoType records are 0x168 bytes;
 * the host AmmoType* widens guest pointers, so fields are not modelled here —
 * the accessor only performs base + index*stride address arithmetic. The
 * enum accessor returns the fixed global table at 0x005C10F0. (Distinct from
 * the 0x6E8-byte weapon-type table at US_WEAPON_TYPES_BASE.) */
#define US_AMMO_TYPE_TABLE_BASE  0x005BE3E0u
#define US_AMMO_TYPE_SIZE        0x168u
#define US_AMMO_ENUM_BASE        0x005C10F0u

/* config/configtypes.h GraphicOptions guest layout (0x218). */
typedef struct GuestGraphicOptions {
    int32_t width;                  /* 0x00 */
    int32_t height;                 /* 0x04 */
    int32_t depth;                  /* 0x08 */
    int32_t perfFlags;              /* 0x0C */
    int8_t transparency;            /* 0x10 */
    uint8_t pad11[2];               /* 0x11 */
    char device[0x100];             /* 0x13 */
    char deviceDesc[0x100];         /* 0x113 */
    uint8_t pad213;                 /* 0x213 */
    float gamma;                    /* 0x214 */
} GuestGraphicOptions;
_Static_assert(sizeof(GuestGraphicOptions) == 0x218, "GuestGraphicOptions");
_Static_assert(offsetof(GuestGraphicOptions, perfFlags) == 0x0C, "GuestGraphicOptions.perfFlags");
_Static_assert(offsetof(GuestGraphicOptions, transparency) == 0x10, "GuestGraphicOptions.transparency");
_Static_assert(offsetof(GuestGraphicOptions, device) == 0x13, "GuestGraphicOptions.device");
_Static_assert(offsetof(GuestGraphicOptions, deviceDesc) == 0x113, "GuestGraphicOptions.deviceDesc");
_Static_assert(offsetof(GuestGraphicOptions, gamma) == 0x214, "GuestGraphicOptions.gamma");

/* config/configtypes.h SoundOptions guest layout (0x10). */
typedef struct GuestSoundOptions {
    float fxVolume;                 /* 0x00 */
    float musicVolume;              /* 0x04 */
    float speechVolume;             /* 0x08 */
    int8_t fx;                      /* 0x0C */
    int8_t music;                   /* 0x0D */
    int8_t speech;                  /* 0x0E */
    int8_t reverseStereo;           /* 0x0F */
} GuestSoundOptions;
_Static_assert(sizeof(GuestSoundOptions) == 0x10, "GuestSoundOptions");
_Static_assert(offsetof(GuestSoundOptions, fxVolume) == 0x00, "GuestSoundOptions.fxVolume");
_Static_assert(offsetof(GuestSoundOptions, musicVolume) == 0x04, "GuestSoundOptions.musicVolume");
_Static_assert(offsetof(GuestSoundOptions, speechVolume) == 0x08, "GuestSoundOptions.speechVolume");
_Static_assert(offsetof(GuestSoundOptions, reverseStereo) == 0x0F, "GuestSoundOptions.reverseStereo");

/* animtrig/animtrigtypes.h InputBinding/InputState guest views. */
typedef struct GuestInputBinding {
    uint32_t bits;                  /* 0x00 */
    int32_t device;                 /* 0x04 */
    uint32_t key;                   /* 0x08 */
} GuestInputBinding;
_Static_assert(sizeof(GuestInputBinding) == 0x0C, "GuestInputBinding");

typedef struct GuestInputState {
    int32_t unk0;                   /* 0x00 */
    float x;                        /* 0x04 */
    float y;                        /* 0x08 */
    float throttle;                 /* 0x0C */
    float rudder;                   /* 0x10 */
    int32_t unk14[2];               /* 0x14 */
    uint32_t bits;                  /* 0x1C */
} GuestInputState;
_Static_assert(sizeof(GuestInputState) == 0x20, "GuestInputState");

/* animtrig/animtrigtypes.h InputPort guest layout (0xB0). */
typedef struct GuestInputPort {
    int32_t active;                 /* 0x00 */
    int32_t count;                  /* 0x04 */
    uint32_t bindings;              /* 0x08: InputBinding * */
    int32_t analog;                 /* 0x0C */
    float axis[4];                  /* 0x10 */
    float limit[4];                 /* 0x20 */
    float accel[4];                 /* 0x30 */
    float ret[4];                   /* 0x40 */
    GuestInputState state;          /* 0x50 */
    uint8_t unk70[0x40];            /* 0x70 */
} GuestInputPort;
_Static_assert(sizeof(GuestInputPort) == 0xB0, "GuestInputPort");
_Static_assert(offsetof(GuestInputPort, count) == 0x04, "GuestInputPort.count");
_Static_assert(offsetof(GuestInputPort, bindings) == 0x08, "GuestInputPort.bindings");
_Static_assert(offsetof(GuestInputPort, analog) == 0x0C, "GuestInputPort.analog");
_Static_assert(offsetof(GuestInputPort, axis) == 0x10, "GuestInputPort.axis");
_Static_assert(offsetof(GuestInputPort, limit) == 0x20, "GuestInputPort.limit");
_Static_assert(offsetof(GuestInputPort, accel) == 0x30, "GuestInputPort.accel");
_Static_assert(offsetof(GuestInputPort, ret) == 0x40, "GuestInputPort.ret");
_Static_assert(offsetof(GuestInputPort, state) == 0x50, "GuestInputPort.state");

/* COM-style guest object whose first word is the vtable guest pointer. */
typedef struct GuestComObject {
    uint32_t vtable;                /* 0x00 */
} GuestComObject;
_Static_assert(sizeof(GuestComObject) == 4, "GuestComObject");

/* player profile table (US 0x00BC2388): flat array of 0x564-byte PlayerProfile
 * records; the signed active-profile index is the int32 at 0x00BC2384. */
#define US_PROFILE_INDEX_ADDR       0x00BC2384u
#define US_PROFILE_TABLE_BASE       0x00BC2388u
#define US_PROFILE_STRIDE           0x564u
#define US_PROFILE_KEYCOUNT_OFFSET  0x534u

typedef struct GuestInputRemap {
    int32_t action;                 /* 0x00 */
    int32_t device;                 /* 0x04 */
    int32_t key;                    /* 0x08 */
} GuestInputRemap;
_Static_assert(sizeof(GuestInputRemap) == 0x0C, "GuestInputRemap");

/* profile/playertypes.h PlayerProfile guest layout (0x564). */
typedef struct GuestPlayerProfile {
    int32_t difficulty;             /* 0x000 */
    int32_t language;               /* 0x004 */
    int8_t blood;                   /* 0x008 */
    uint8_t pad9[3];                /* 0x009 */
    GuestGraphicOptions gfx;        /* 0x00C */
    GuestSoundOptions sound;        /* 0x224 */
    uint8_t remaps[0x300];          /* 0x234 */
    uint32_t keyCount;              /* 0x534 */
    int32_t invertMouse;            /* 0x538 */
    float mouseSensitivity;         /* 0x53C */
    char name[0x20];                /* 0x540 */
    int32_t activeMission;          /* 0x560 */
} GuestPlayerProfile;
_Static_assert(sizeof(GuestPlayerProfile) == US_PROFILE_STRIDE, "GuestPlayerProfile");
_Static_assert(offsetof(GuestPlayerProfile, blood) == 0x008, "GuestPlayerProfile.blood");
_Static_assert(offsetof(GuestPlayerProfile, gfx) == 0x00C, "GuestPlayerProfile.gfx");
_Static_assert(offsetof(GuestPlayerProfile, sound) == 0x224, "GuestPlayerProfile.sound");
_Static_assert(offsetof(GuestPlayerProfile, keyCount) == US_PROFILE_KEYCOUNT_OFFSET,
               "GuestPlayerProfile.keyCount");
_Static_assert(offsetof(GuestPlayerProfile, invertMouse) == 0x538, "GuestPlayerProfile.invertMouse");
_Static_assert(offsetof(GuestPlayerProfile, mouseSensitivity) == 0x53C, "GuestPlayerProfile.mouseSensitivity");
_Static_assert(offsetof(GuestPlayerProfile, activeMission) == 0x560, "GuestPlayerProfile.activeMission");

/* game managed event flag bytes (US 0x00539540). The Game_GetEvent* leaf
 * getters each return one byte of this block; events 5 and 10 have no active
 * accessor in this build. Kept as individual bytes to preserve the exact
 * original access width and addresses. */
#define US_GAME_EVENT_FLAGS_BASE 0x00539540u

typedef struct GuestGameEventFlags {
    uint8_t event0;   /* 0x00: 0x00539540 */
    uint8_t event1;   /* 0x01: 0x00539541 */
    uint8_t event2;   /* 0x02: 0x00539542 */
    uint8_t event3;   /* 0x03: 0x00539543 */
    uint8_t event4;   /* 0x04: 0x00539544 */
    uint8_t event5;   /* 0x05: 0x00539545 */
    uint8_t event6;   /* 0x06: 0x00539546 */
    uint8_t event7;   /* 0x07: 0x00539547 */
    uint8_t event8;   /* 0x08: 0x00539548 */
    uint8_t event9;   /* 0x09: 0x00539549 */
    uint8_t event10;  /* 0x0A: 0x0053954A */
    uint8_t event11;  /* 0x0B: 0x0053954B */
    uint8_t event12;  /* 0x0C: 0x0053954C */
    uint8_t event13;  /* 0x0D: 0x0053954D */
    uint8_t event14;  /* 0x0E: 0x0053954E */
} GuestGameEventFlags;
_Static_assert(sizeof(GuestGameEventFlags) == 0x0F, "GuestGameEventFlags");
_Static_assert(offsetof(GuestGameEventFlags, event0) == 0x00, "GuestGameEventFlags.event0");
_Static_assert(offsetof(GuestGameEventFlags, event14) == 0x0E, "GuestGameEventFlags.event14");

/* script parameter type-code globals returned by the Param_* descriptor
 * accessors (US addresses). Each getter reads one 32-bit value; the names
 * mirror the recovered accessor that owns the address. */
#define US_PARAM_TYPE_INT16_ADDR   0x00A70C78u
#define US_PARAM_TYPE_INT32_ADDR   0x00A70C7Cu
#define US_PARAM_TYPE_ANGLE_ADDR   0x00A70C84u
#define US_PARAM_TYPE_BOOL8_ADDR   0x00A70C90u
#define US_PARAM_TYPE_GRAPH_ADDR   0x00A70CA0u
#define US_PARAM_TYPE_DEGREES_ADDR 0x00A70CA4u
#define US_PARAM_TYPE_REAL32_ADDR  0x00A71870u
#define US_PARAM_TYPE_REAL64_ADDR  0x00A71874u
#define US_PARAM_TYPE_RGB_ADDR     0x00A71880u

/* per-module task/object type codes returned by the *_GetType leaf getters
 * (each getter reads one 16-bit word at its US address). */
#define US_HUMAN_TYPE_ADDR  0x005BDAF8u
#define US_GUN_TYPE_ADDR    0x005BE3C6u
#define US_GEAR_TYPE_ADDR   0x0057BD64u
#define US_GLASS_TYPE_ADDR  0x0057C220u
#define US_DOOR_TYPE_ADDR   0x0057C1C0u
#define US_CAR_TYPE_ADDR    0x0053BDA8u
#define US_TRAIN_TYPE_ADDR  0x0057BCB8u
#define US_WHEEL_TYPE_ADDR  0x0057BD30u
#define US_GRAPH_TYPE_ADDR  0x0054E364u

/* misc/QObj_GetEvent: current queued-object event byte. */
#define US_QOBJ_EVENT_ADDR  0x0054863Au

/* mem/Mem_GetMode: allocator mode selector byte. */
#define US_MEM_MODE_ADDR    0x009422FDu

/* core/Level_IsRunning: adjacent level-state flag bytes. */
#define US_LEVEL_RUN_FLAGS_ADDR 0x00A758BDu
typedef struct GuestLevelRunFlags {
    uint8_t flagBD;   /* 0x00: 0x00A758BD */
    uint8_t flagBE;   /* 0x01: 0x00A758BE */
} GuestLevelRunFlags;
_Static_assert(sizeof(GuestLevelRunFlags) == 0x02, "GuestLevelRunFlags");
_Static_assert(offsetof(GuestLevelRunFlags, flagBD) == 0x00, "GuestLevelRunFlags.flagBD");
_Static_assert(offsetof(GuestLevelRunFlags, flagBE) == 0x01, "GuestLevelRunFlags.flagBE");

/* graph/graph.h GraphNode (0x240) view. */
typedef struct GuestGraphNode {
    int32_t itemId;                 /* 0x00 */
    uint8_t pad04[4];
    uint8_t position[0x18];         /* 0x08 */
    int32_t gamma;                  /* 0x20 */
    float radius;                   /* 0x24 */
    float radius2;                  /* 0x28 */
    int32_t field2c;                /* 0x2C */
    int32_t expression;             /* 0x30 */
    char criteria[0x100];           /* 0x34 */
    uint32_t graph;                 /* 0x134 */
    int32_t material;               /* 0x138 */
    uint32_t field13c[0x40];        /* 0x13C */
    uint8_t pad23c[4];
} GuestGraphNode;
_Static_assert(sizeof(GuestGraphNode) == 0x240, "GuestGraphNode");
_Static_assert(offsetof(GuestGraphNode, radius) == 0x24, "GuestGraphNode.radius");
_Static_assert(offsetof(GuestGraphNode, criteria) == 0x34, "GuestGraphNode.criteria");

/* graphstream/graphstream.h GraphStream view (8 bytes). */
typedef struct GuestGraphStream {
    uint32_t field0;                /* 0x00 */
    uint32_t file;                  /* 0x04: File * guest pointer */
} GuestGraphStream;
_Static_assert(sizeof(GuestGraphStream) == 0x08, "GuestGraphStream");
_Static_assert(offsetof(GuestGraphStream, file) == 0x04, "GuestGraphStream.file");

/* resource/lzss.c Lzss tree node (6 bytes) and tree (0x3006) views. */
typedef struct GuestLzssNode {
    int16_t parent;                 /* 0x00 */
    int16_t left;                   /* 0x02 */
    int16_t right;                  /* 0x04 */
} GuestLzssNode;
_Static_assert(sizeof(GuestLzssNode) == 6, "GuestLzssNode");
typedef struct GuestLzssTree {
    GuestLzssNode nodes[0x800];     /* 0x0000 */
    uint16_t pad3000[2];            /* 0x3000 */
    int16_t root;                   /* 0x3004 */
} GuestLzssTree;
_Static_assert(sizeof(GuestLzssTree) == 0x3006, "GuestLzssTree");
_Static_assert(offsetof(GuestLzssTree, root) == 0x3004, "GuestLzssTree.root");

/* genericpickup/genericpickup.h GenericPickup view (0x120). */
typedef struct GuestGenericPickup {
    GuestTask task;                 /* 0x00 */
    double posX;                    /* 0x20 */
    double posY;                    /* 0x28 */
    double posZ;                    /* 0x30 */
    uint8_t pad38[0x6C - 0x38];
    uint32_t model;                 /* 0x6C */
    uint8_t pad70[0x98 - 0x70];
    float rangeA;                   /* 0x98 */
    float rangeB;                   /* 0x9C */
    float rangeC;                   /* 0xA0 */
    uint8_t padA4[0xF0 - 0xA4];
    uint32_t bounds[6];             /* 0xF0 */
    uint8_t modelPath[0x10];        /* 0x108 */
    uint8_t pickedUp;               /* 0x118 */
    uint8_t actionRequested;        /* 0x119 */
    uint8_t active;                 /* 0x11A */
    uint8_t pad11B[5];
} GuestGenericPickup;
_Static_assert(sizeof(GuestGenericPickup) == 0x120, "GuestGenericPickup");
_Static_assert(offsetof(GuestGenericPickup, model) == 0x6C, "GuestGenericPickup.model");
_Static_assert(offsetof(GuestGenericPickup, bounds) == 0xF0, "GuestGenericPickup.bounds");
_Static_assert(offsetof(GuestGenericPickup, active) == 0x11A, "GuestGenericPickup.active");

/* cutscene/cutscenetask.h CutScene (0x278) and CutKey (0x08) views. */
typedef struct GuestCutKey {
    int32_t editCamera;             /* 0x00 */
    float time;                     /* 0x04 */
} GuestCutKey;
_Static_assert(sizeof(GuestCutKey) == 0x08, "GuestCutKey");
_Static_assert(offsetof(GuestCutKey, editCamera) == 0x00, "GuestCutKey.editCamera");
_Static_assert(offsetof(GuestCutKey, time) == 0x04, "GuestCutKey.time");

typedef struct GuestCutScene {
    GuestTask task;                 /* 0x00 */
    uint32_t coordinate[6];         /* 0x20 */
    uint32_t axes[0x0A];            /* 0x38 */
    uint8_t show;                   /* 0x60 */
    uint8_t skip;                   /* 0x61 */
    uint8_t field62;                /* 0x62 */
    uint8_t pad63;                  /* 0x63 */
    int32_t field64;                /* 0x64 */
    float field68;                  /* 0x68 */
    uint32_t field6c;               /* 0x6C */
    uint32_t field70;               /* 0x70 */
    float field74;                  /* 0x74 */
    float field78;                  /* 0x78 */
    uint8_t variables[5][0x50];     /* 0x7C, five VarString slots */
    int32_t currentKeyIndex;        /* 0x20C */
    float defaultDuration;          /* 0x210 */
    uint8_t pad214[0x258 - 0x214];
    uint32_t field258;              /* 0x258 */
    uint32_t field25c;              /* 0x25C */
    uint32_t field260;              /* 0x260 */
    uint32_t field264;              /* 0x264 */
    uint32_t field268;              /* 0x268 */
    uint8_t field26c;               /* 0x26C */
    uint8_t field26d;               /* 0x26D */
    uint8_t pad26e[2];
    int32_t lastFrame;              /* 0x270 */
    uint8_t pad274[4];
} GuestCutScene;
_Static_assert(sizeof(GuestCutScene) == 0x278, "GuestCutScene");
_Static_assert(offsetof(GuestCutScene, variables) == 0x7C, "GuestCutScene.variables");
_Static_assert(offsetof(GuestCutScene, currentKeyIndex) == 0x20C, "GuestCutScene.currentKeyIndex");
_Static_assert(offsetof(GuestCutScene, lastFrame) == 0x270, "GuestCutScene.lastFrame");

/* movie/movie.h Movie subtitle/def and top-level movie view (0x1150). */
typedef struct GuestMovieSubtitleDef {
    uint32_t filePath;              /* 0x00 */
    uint32_t field04;               /* 0x04 */
    int32_t x;                      /* 0x08 */
    int32_t y;                      /* 0x0C */
    uint32_t field10;               /* 0x10 */
    uint32_t field14;               /* 0x14 */
    uint32_t field18;               /* 0x18 */
    uint32_t field1c;               /* 0x1C */
    uint32_t field20;               /* 0x20 */
    float start;                    /* 0x24 */
    float end;                      /* 0x28 */
    float fadeIn;                   /* 0x2C */
    float fadeOut;                  /* 0x30 */
    uint8_t align;                  /* 0x34 */
    uint8_t pad35[3];
} GuestMovieSubtitleDef;
_Static_assert(sizeof(GuestMovieSubtitleDef) == 0x38, "GuestMovieSubtitleDef");

typedef struct GuestMovieSubtitle {
    uint32_t field00;               /* 0x00 */
    int32_t x;                      /* 0x04 */
    int32_t y;                      /* 0x08 */
    uint32_t field0C;
    int32_t field10;
    int32_t startScaled;            /* 0x14 */
    int32_t endScaled;              /* 0x18 */
    int32_t fadeInScaled;           /* 0x1C */
    int32_t fadeOutScaled;          /* 0x20 */
    int32_t lineCount;              /* 0x24 */
    int32_t colorR;                 /* 0x28 */
    int32_t colorG;                 /* 0x2C */
    int32_t colorB;                 /* 0x30 */
    uint32_t textBuffer;            /* 0x34 */
    uint32_t linePointers[6];       /* 0x38 */
    uint8_t pad50[8];
    uint32_t textHandles[6];        /* 0x58 */
    uint8_t pad70[8];
    uint8_t align;                  /* 0x78 */
    uint8_t pad79[3];
} GuestMovieSubtitle;
_Static_assert(sizeof(GuestMovieSubtitle) == 0x7C, "GuestMovieSubtitle");

typedef struct GuestMovieBitmapInfo {
    uint32_t size;                  /* 0x00 */
    int32_t width;                  /* 0x04 */
    int32_t height;                 /* 0x08 */
    uint16_t planes;                /* 0x0C */
    uint16_t bitCount;              /* 0x0E */
    uint32_t compression;           /* 0x10 */
    uint32_t sizeImage;             /* 0x14 */
    int32_t xPelsPerMeter;          /* 0x18 */
    int32_t yPelsPerMeter;          /* 0x1C */
    uint32_t clrUsed;               /* 0x20 */
    uint32_t clrImportant;          /* 0x24 */
} GuestMovieBitmapInfo;
_Static_assert(sizeof(GuestMovieBitmapInfo) == 0x28, "GuestMovieBitmapInfo");

typedef struct GuestMovie {
    int32_t currentTime;            /* 0x00 */
    int32_t baseTime;               /* 0x04 */
    int32_t startTime;              /* 0x08 */
    int32_t duration;               /* 0x0C */
    int32_t field10;                /* 0x10 */
    int32_t field14;                /* 0x14 */
    uint8_t pad18[4];
    int32_t currentFrame;           /* 0x1C */
    int32_t displayedFrame;         /* 0x20 */
    uint8_t pad24[4];
    uint8_t flag28;                 /* 0x28 */
    uint8_t flag29;                 /* 0x29 */
    uint8_t pad2A[2];
    uint32_t aviFile;               /* 0x2C */
    uint32_t aviInfo0;              /* 0x30 */
    uint32_t aviInfo1;              /* 0x34 */
    uint32_t aviInfo2;              /* 0x38 */
    int32_t streamCount;            /* 0x3C */
    uint8_t aviInfoRest[0x9C - 0x40];
    uint32_t videoStream;           /* 0x9C */
    uint8_t aviStreamHead[4];       /* 0xA0 */
    uint32_t fieldA4;               /* 0xA4 */
    uint8_t aviStreamRest[0xB4 - 0xA8];
    uint32_t fieldB4;               /* 0xB4 */
    uint32_t fieldB8;               /* 0xB8 */
    uint32_t fieldBC;               /* 0xBC */
    uint32_t fieldC0;               /* 0xC0 */
    uint8_t aviStreamTail[0x12C - 0xC4];
    GuestMovieBitmapInfo bitmap;    /* 0x12C */
    uint32_t videoFormat;           /* 0x154 */
    uint32_t voice;                 /* 0x158 */
    uint32_t field15c;              /* 0x15C */
    uint32_t buffer;                /* 0x160 */
    uint32_t palette;               /* 0x164 */
    uint8_t showSubtitles;          /* 0x168 */
    uint8_t pad169[3];
    uint8_t scene[0x5C];            /* 0x16C */
    GuestMovieSubtitle subtitles[32]; /* 0x1C8 */
    int32_t subtitleCount;          /* 0x1148 */
    int32_t currentSubtitle;        /* 0x114C */
} GuestMovie;
_Static_assert(sizeof(GuestMovie) == 0x1150, "GuestMovie");
_Static_assert(offsetof(GuestMovie, bitmap) == 0x12C, "GuestMovie.bitmap");
_Static_assert(offsetof(GuestMovie, subtitles) == 0x1C8, "GuestMovie.subtitles");
_Static_assert(offsetof(GuestMovie, subtitleCount) == 0x1148, "GuestMovie.subtitleCount");

/* movie/Movie_IsPlaying: adjacent movie-state flag bytes. */
#define US_MOVIE_PLAY_FLAGS_ADDR 0x005C8E70u
typedef struct GuestMoviePlayFlags {
    uint8_t flag70;   /* 0x00: 0x005C8E70 */
    uint8_t flag71;   /* 0x01: 0x005C8E71 */
} GuestMoviePlayFlags;
_Static_assert(sizeof(GuestMoviePlayFlags) == 0x02, "GuestMoviePlayFlags");
_Static_assert(offsetof(GuestMoviePlayFlags, flag70) == 0x00, "GuestMoviePlayFlags.flag70");
_Static_assert(offsetof(GuestMoviePlayFlags, flag71) == 0x01, "GuestMoviePlayFlags.flag71");

/* render/ScreenGrab_IsActive: adjacent screen-grab flag bytes. */
#define US_SCREENGRAB_FLAGS_ADDR 0x00A70C5Au
typedef struct GuestScreenGrabFlags {
    uint8_t flag5A;   /* 0x00: 0x00A70C5A */
    uint8_t flag5B;   /* 0x01: 0x00A70C5B */
} GuestScreenGrabFlags;
_Static_assert(sizeof(GuestScreenGrabFlags) == 0x02, "GuestScreenGrabFlags");
_Static_assert(offsetof(GuestScreenGrabFlags, flag5A) == 0x00, "GuestScreenGrabFlags.flag5A");
_Static_assert(offsetof(GuestScreenGrabFlags, flag5B) == 0x01, "GuestScreenGrabFlags.flag5B");

/* core/Level_Delete: active level handle cleared on teardown. */
#define US_LEVEL_HANDLE_ADDR 0x00A758A4u

/* core/Flow_RunHandler: active player profile mission slot written by the
 * cheat key handler. */
typedef struct GuestActiveProfile {
    uint8_t prefix0[0x560];
    int32_t activeMission;          /* 0x560 */
} GuestActiveProfile;
_Static_assert(offsetof(GuestActiveProfile, activeMission) == 0x560,
               "GuestActiveProfile.activeMission");

/* humanbase/humanbasetypes.h HumanMotion input flags used by the body input
 * natives. */
typedef struct GuestHumanMotion {
    int32_t unk0;                   /* 0x00 */
    uint32_t flags;                 /* 0x04 */
} GuestHumanMotion;
_Static_assert(offsetof(GuestHumanMotion, flags) == 0x04, "GuestHumanMotion.flags");



/* building/building.h Building guest layout (RigidDynCubeObj header). */
typedef struct GuestBuilding {
    GuestRigidDynCubeObj obj;       /* 0x000 */
    uint8_t unkF0[0x1A0 - 0x0F0];   /* 0x0F0 */
    Matrix matrix;                  /* 0x1A0 */
    uint8_t model[0x10];            /* 0x1C8 */
    GuestVec3d pos;                 /* 0x1D8 */
    uint8_t tail[0x10];             /* 0x1F0 */
} GuestBuilding;
_Static_assert(offsetof(GuestBuilding, obj.world) == 0x68, "GuestBuilding.obj.world");
_Static_assert(offsetof(GuestBuilding, matrix) == 0x1A0, "GuestBuilding.matrix");
_Static_assert(offsetof(GuestBuilding, model) == 0x1C8, "GuestBuilding.model");
_Static_assert(offsetof(GuestBuilding, pos) == 0x1D8, "GuestBuilding.pos");

/* elevator/elevatortypes.h Elevator guest layout (US 0x654). */
typedef struct GuestElevator {
    GuestRigidDynCubeObj obj;       /* 0x00 */
    GuestVec3d place;               /* 0xF0 */
    GuestVec3d lastPos;             /* 0x108 */
    Matrix placeMatrix;             /* 0x120 */
    Matrix lastMatrix;              /* 0x148 */
    uint8_t model[0x10];            /* 0x170 */
    int32_t graph;                  /* 0x180 */
    float height;                   /* 0x184 */
    float startHeight;              /* 0x188 */
    uint8_t unk18C;                 /* 0x18C */
    uint8_t unk18D;                 /* 0x18D */
    uint8_t pad18E[2];              /* 0x18E */
    float speed;                    /* 0x190 */
    float maxSpeed;                 /* 0x194 */
    float accel;                    /* 0x198 */
    int32_t wanted;                 /* 0x19C */
    union {
        double floorPos;            /* 0x1A0 */
        uint32_t floorPosWords[2];  /* 0x1A0 */
    };
    union {
        double lastFloorPos;        /* 0x1A8 */
        uint32_t lastFloorPosWords[2]; /* 0x1A8 */
    };
    uint8_t request[10];            /* 0x1B0 */
    uint8_t pad1BA[2];              /* 0x1BA */
    int32_t restTicks;              /* 0x1BC */
    uint8_t registered;             /* 0x1C0 */
    uint8_t pad1C1[3];              /* 0x1C1 */
    uint8_t wantedFloor[10][0x50];  /* 0x1C4: VarString wantedFloor[10] */
    uint8_t up[0x50];               /* 0x4E4: VarString */
    uint8_t down[0x50];             /* 0x534 */
    uint8_t move[0x50];             /* 0x584 */
    uint8_t lastUp;                 /* 0x5D4: lastUp */
    uint8_t lastDown;               /* 0x5D5 */
    uint8_t isMoving;               /* 0x5D6 */
    uint8_t isStarting;             /* 0x5D7 */
    uint8_t isStopping;             /* 0x5D8 */
    uint8_t startSound[32];         /* 0x5D9 */
    uint8_t stopSound[32];          /* 0x5F9 */
    uint8_t moveSound[32];          /* 0x619 */
    uint8_t pad639[3];              /* 0x639 */
    uint32_t moving;                /* 0x63C: Task * */
    uint8_t lastMove;               /* 0x640 */
    uint8_t tail[0x658 - 0x641];
} GuestElevator;
_Static_assert(sizeof(GuestElevator) == 0x658, "GuestElevator");
_Static_assert(offsetof(GuestElevator, place) == 0xF0, "GuestElevator.place");
_Static_assert(offsetof(GuestElevator, wanted) == 0x19C, "GuestElevator.wanted");
_Static_assert(offsetof(GuestElevator, floorPos) == 0x1A0, "GuestElevator.floorPos");
_Static_assert(offsetof(GuestElevator, request) == 0x1B0, "GuestElevator.request");
_Static_assert(offsetof(GuestElevator, restTicks) == 0x1BC, "GuestElevator.restTicks");
_Static_assert(offsetof(GuestElevator, registered) == 0x1C0, "GuestElevator.registered");
_Static_assert(offsetof(GuestElevator, isMoving) == 0x5D6, "GuestElevator.isMoving");
_Static_assert(offsetof(GuestElevator, isStarting) == 0x5D7, "GuestElevator.isStarting");
_Static_assert(offsetof(GuestElevator, isStopping) == 0x5D8, "GuestElevator.isStopping");
_Static_assert(offsetof(GuestElevator, moving) == 0x63C, "GuestElevator.moving");
_Static_assert(offsetof(GuestElevator, lastMove) == 0x640, "GuestElevator.lastMove");
_Static_assert(offsetof(GuestElevator, floorPosWords) == 0x1A0, "GuestElevator.floorPosWords");

/* guncasing/guncasing.h Gun guest layout (0x1B0). */
typedef struct GuestGun {
    GuestRigidDynCubeObj object;    /* 0x000 */
    uint8_t inWorld;                /* 0x0F0 */
    uint8_t unkF1;                  /* 0x0F1 */
    uint8_t unkF2[2];               /* 0x0F2 */
    uint8_t unkF4;                  /* 0x0F4 */
    uint8_t unkF5[3];               /* 0x0F5 */
    int32_t unkF8;                  /* 0x0F8 */
    uint8_t remove;                 /* 0x0FC */
    uint8_t unkFD[3];               /* 0x0FD */
    int32_t id;                     /* 0x100 */
    char name[0x20];                /* 0x104 */
    int16_t unk124;                 /* 0x124 */
    uint8_t unk126[2];              /* 0x126 */
    uint32_t wt;                    /* 0x128: WeaponType * */
    uint32_t ammoType;              /* 0x12C: AmmoType * */
    uint32_t shots;                 /* 0x130: Task ** */
    uint8_t firing;                 /* 0x134 */
    uint8_t unk135[3];              /* 0x135 */
    int32_t lastShot;               /* 0x138 */
    int32_t cooldown;               /* 0x13C */
    int32_t burst;                  /* 0x140 */
    int32_t rounds;                 /* 0x144: loaded magazine */
    float spin;                     /* 0x148 */
    uint8_t unk14C[4];              /* 0x14C */
    union {
        GuestVec3d muzzle;          /* 0x150 */
        uint32_t muzzleWords[6];    /* 0x150: same three doubles as dwords */
    };
    float dir[3];                   /* 0x168 */
    uint8_t unk174[4];              /* 0x174 */
    GuestVec3d point;               /* 0x178 */
    uint32_t unk190;                /* 0x190: Task ** */
    uint32_t loopSound;             /* 0x194: Task ** */
    float recoil;                   /* 0x198 */
    int32_t unk19C;                 /* 0x19C */
    int32_t unk1A0;                 /* 0x1A0 */
    int32_t unk1A4;                 /* 0x1A4 */
    int32_t unk1A8;                 /* 0x1A8 */
    int32_t reload;                 /* 0x1AC */
} GuestGun;
_Static_assert(sizeof(GuestGun) == 0x1B0, "GuestGun");
_Static_assert(offsetof(GuestGun, id) == 0x100, "GuestGun.id");
_Static_assert(offsetof(GuestGun, name) == 0x104, "GuestGun.name");
_Static_assert(offsetof(GuestGun, wt) == 0x128, "GuestGun.wt");
_Static_assert(offsetof(GuestGun, ammoType) == 0x12C, "GuestGun.ammoType");
_Static_assert(offsetof(GuestGun, lastShot) == 0x138, "GuestGun.lastShot");
_Static_assert(offsetof(GuestGun, cooldown) == 0x13C, "GuestGun.cooldown");
_Static_assert(offsetof(GuestGun, burst) == 0x140, "GuestGun.burst");
_Static_assert(offsetof(GuestGun, rounds) == 0x144, "GuestGun.rounds");
_Static_assert(offsetof(GuestGun, spin) == 0x148, "GuestGun.spin");
_Static_assert(offsetof(GuestGun, muzzle) == 0x150, "GuestGun.muzzle");
_Static_assert(offsetof(GuestGun, dir) == 0x168, "GuestGun.dir");
_Static_assert(offsetof(GuestGun, loopSound) == 0x194, "GuestGun.loopSound");
_Static_assert(offsetof(GuestGun, recoil) == 0x198, "GuestGun.recoil");
_Static_assert(offsetof(GuestGun, reload) == 0x1AC, "GuestGun.reload");

/* guncasing/guncasing.h GunFire guest message (0x2C). */
typedef struct GuestGunFire {
    uint8_t trigger;                /* 0x00 */
    uint8_t fired;                  /* 0x01 */
    uint8_t unk2[2];                /* 0x02 */
    uint32_t muzzle;                /* 0x04: Vec3d * */
    uint32_t aim;                   /* 0x08: Matrix * */
    uint32_t vel;                   /* 0x0C: Vec3f * */
    uint8_t unk10[0x18];            /* 0x10 */
    int32_t unk28;                  /* 0x28 */
} GuestGunFire;
_Static_assert(sizeof(GuestGunFire) == 0x2C, "GuestGunFire");
_Static_assert(offsetof(GuestGunFire, fired) == 0x01, "GuestGunFire.fired");
_Static_assert(offsetof(GuestGunFire, muzzle) == 0x04, "GuestGunFire.muzzle");
_Static_assert(offsetof(GuestGunFire, aim) == 0x08, "GuestGunFire.aim");
_Static_assert(offsetof(GuestGunFire, vel) == 0x0C, "GuestGunFire.vel");
_Static_assert(offsetof(GuestGunFire, unk28) == 0x28, "GuestGunFire.unk28");

/* weapon/weapontypes.h WeaponType guest layout (0x6E8). */
typedef struct GuestWeaponType {
    int32_t id;                     /* 0x000 */
    int32_t unk004;                 /* 0x004 */
    int32_t unk008;                 /* 0x008 */
    int32_t unk00C;                 /* 0x00C */
    char name[0x100];               /* 0x010 */
    char displayName[0x100];        /* 0x110 */
    char unk210[0x100];             /* 0x210 */
    char unk310[0x100];             /* 0x310 */
    char unk410[0x100];             /* 0x410 */
    char unk510[0x100];             /* 0x510 */
    int32_t category;               /* 0x610 */
    int32_t sightDisplay;           /* 0x614 */
    int32_t ammoDisplay;            /* 0x618 */
    char modelKey[0x10];            /* 0x61C */
    char casing[0x10];              /* 0x62C */
    int32_t caliber;                /* 0x63C */
    int32_t pellets;                /* 0x640 */
    int32_t rate;                   /* 0x644 */
    int32_t clipSize;               /* 0x648 */
    int32_t burst;                  /* 0x64C */
    float range;                    /* 0x650 */
    uint32_t unk654[4];             /* 0x654 */
    float spread[2];                /* 0x664 */
    float recoilPitch;              /* 0x66C */
    float recoilYaw;                /* 0x670 */
    float recoilPitchRand;          /* 0x674 */
    float recoilYawRand;            /* 0x678 */
    int32_t anim[6];                /* 0x67C */
    int32_t anim2[7];               /* 0x694 */
    char sound[0x10];               /* 0x6B0 */
    char sound2[0x10];              /* 0x6C0 */
    float detectRange;              /* 0x6D0 */
    int32_t taskType;               /* 0x6D4 */
    int32_t taskType2;              /* 0x6D8 */
    uint8_t unk6DC;                 /* 0x6DC */
    uint8_t pad6DD[3];              /* 0x6DD */
    uint32_t data;                  /* 0x6E0 */
    uint32_t data2;                 /* 0x6E4 */
} GuestWeaponType;
_Static_assert(sizeof(GuestWeaponType) == 0x6E8, "GuestWeaponType");
_Static_assert(offsetof(GuestWeaponType, displayName) == 0x110, "GuestWeaponType.displayName");
_Static_assert(offsetof(GuestWeaponType, modelKey) == 0x61C, "GuestWeaponType.modelKey");
_Static_assert(offsetof(GuestWeaponType, caliber) == 0x63C, "GuestWeaponType.caliber");
_Static_assert(offsetof(GuestWeaponType, pellets) == 0x640, "GuestWeaponType.pellets");
_Static_assert(offsetof(GuestWeaponType, rate) == 0x644, "GuestWeaponType.rate");
_Static_assert(offsetof(GuestWeaponType, clipSize) == 0x648, "GuestWeaponType.clipSize");
_Static_assert(offsetof(GuestWeaponType, burst) == 0x64C, "GuestWeaponType.burst");
_Static_assert(offsetof(GuestWeaponType, spread) == 0x664, "GuestWeaponType.spread");
_Static_assert(offsetof(GuestWeaponType, anim) == 0x67C, "GuestWeaponType.anim");
_Static_assert(offsetof(GuestWeaponType, sound) == 0x6B0, "GuestWeaponType.sound");

/* core/m203.h M203 guest layout (0x128). */
typedef struct GuestM203 {
    GuestRigidDynCubeObj object;    /* 0x000 */
    GuestVec3d position;            /* 0x0F0 */
    float velocity[3];              /* 0x108 */
    uint32_t owner;                 /* 0x114: TaskRef handle */
    uint32_t other;                 /* 0x118: TaskRef handle */
    uint32_t particle;              /* 0x11C: Particle2DTask * */
    float damage;                   /* 0x120 */
    uint32_t power;                 /* 0x124 */
} GuestM203;
_Static_assert(sizeof(GuestM203) == 0x128, "GuestM203");
_Static_assert(offsetof(GuestM203, position) == 0x0F0, "GuestM203.position");
_Static_assert(offsetof(GuestM203, velocity) == 0x108, "GuestM203.velocity");
_Static_assert(offsetof(GuestM203, owner) == 0x114, "GuestM203.owner");
_Static_assert(offsetof(GuestM203, other) == 0x118, "GuestM203.other");
_Static_assert(offsetof(GuestM203, particle) == 0x11C, "GuestM203.particle");
_Static_assert(offsetof(GuestM203, damage) == 0x120, "GuestM203.damage");
_Static_assert(offsetof(GuestM203, power) == 0x124, "GuestM203.power");
_Static_assert(offsetof(GuestWeaponType, sound2) == 0x6C0, "GuestWeaponType.sound2");
_Static_assert(offsetof(GuestWeaponType, data) == 0x6E0, "GuestWeaponType.data");
_Static_assert(offsetof(GuestWeaponType, data2) == 0x6E4, "GuestWeaponType.data2");

/* weapon/weapontypes.h WeaponState selected flag. */
typedef struct GuestWeaponState {
    uint8_t selected;               /* 0x00 */
} GuestWeaponState;
_Static_assert(offsetof(GuestWeaponState, selected) == 0x00, "GuestWeaponState.selected");

/* ammotype/ammotype.h AmmoType guest id used by Gun_Reload. */
typedef struct GuestAmmoType {
    int32_t id;                     /* 0x00 */
} GuestAmmoType;
_Static_assert(offsetof(GuestAmmoType, id) == 0x00, "GuestAmmoType.id");

/* elevator/elevatortypes.h AlarmLight guest layout (0x1F8). */
typedef struct GuestAlarmLight {
    GuestRigidDynCubeObj object;    /* 0x000 */
    GuestVec3d place;               /* 0x0F0 */
    Matrix placeMatrix;             /* 0x108 */
    char offModel[0x10];            /* 0x130 */
    char onModel[0x10];             /* 0x140 */
    char deadModel[0x10];           /* 0x150 */
    char onSound[0x20];             /* 0x160 */
    char deadSound[0x20];           /* 0x180 */
    uint8_t isOn;                   /* 0x1A0 */
    uint8_t isDestroyed;            /* 0x1A1 */
    uint8_t registered;             /* 0x1A2 */
    uint8_t pad1A3;                 /* 0x1A3 */
    uint8_t condition[0x50];        /* 0x1A4: VarString */
    uint32_t sound;                 /* 0x1F4: Task * */
} GuestAlarmLight;
_Static_assert(sizeof(GuestAlarmLight) == 0x1F8, "GuestAlarmLight");
_Static_assert(offsetof(GuestAlarmLight, offModel) == 0x130, "GuestAlarmLight.offModel");
_Static_assert(offsetof(GuestAlarmLight, onModel) == 0x140, "GuestAlarmLight.onModel");
_Static_assert(offsetof(GuestAlarmLight, onSound) == 0x160, "GuestAlarmLight.onSound");
_Static_assert(offsetof(GuestAlarmLight, isOn) == 0x1A0, "GuestAlarmLight.isOn");
_Static_assert(offsetof(GuestAlarmLight, isDestroyed) == 0x1A1, "GuestAlarmLight.isDestroyed");
_Static_assert(offsetof(GuestAlarmLight, registered) == 0x1A2, "GuestAlarmLight.registered");
_Static_assert(offsetof(GuestAlarmLight, condition) == 0x1A4, "GuestAlarmLight.condition");
_Static_assert(offsetof(GuestAlarmLight, sound) == 0x1F4, "GuestAlarmLight.sound");

/* scamera/scamera.h SCamera guest layout (0x1C8). */
typedef struct GuestSCamera {
    GuestRigidDynCubeObj object;    /* 0x000 */
    GuestVec3d place;               /* 0x0F0 */
    float yaw;                      /* 0x108 */
    char model[0x10];               /* 0x10C */
    uint8_t unk11C[4];              /* 0x11C */
    float pitch;                    /* 0x120 */
    float yawOffset;                /* 0x124 */
    char lensModel[0x10];           /* 0x128 */
    char brokenModel[0x10];         /* 0x138 */
    int16_t yawMin;                 /* 0x148 */
    int16_t yawMax;                 /* 0x14A */
    int16_t turnSpeed;              /* 0x14C */
    uint8_t unk14E[2];              /* 0x14E */
    float wait;                     /* 0x150 */
    int16_t fovX;                   /* 0x154 */
    int16_t fovY;                   /* 0x156 */
    float range;                    /* 0x158 */
    uint32_t lens;                  /* 0x15C: Task * */
    int32_t unk160;                 /* 0x160 */
    int32_t alarm;                  /* 0x164 */
    uint8_t on;                     /* 0x168 */
    uint8_t detect;                 /* 0x169 */
    uint8_t lastDetect;             /* 0x16A */
    uint8_t unk16B;                 /* 0x16B */
    int32_t detectTime;             /* 0x16C */
    uint8_t exploded;               /* 0x170 */
    uint8_t registered;             /* 0x171 */
    uint8_t unk172[2];              /* 0x172 */
    uint8_t condition[0x50];        /* 0x174: VarString */
    uint8_t unk1C4[4];              /* 0x1C4 */
} GuestSCamera;
_Static_assert(sizeof(GuestSCamera) == 0x1C8, "GuestSCamera");
_Static_assert(offsetof(GuestSCamera, lens) == 0x15C, "GuestSCamera.lens");
_Static_assert(offsetof(GuestSCamera, on) == 0x168, "GuestSCamera.on");
_Static_assert(offsetof(GuestSCamera, detect) == 0x169, "GuestSCamera.detect");
_Static_assert(offsetof(GuestSCamera, exploded) == 0x170, "GuestSCamera.exploded");
_Static_assert(offsetof(GuestSCamera, condition) == 0x174, "GuestSCamera.condition");

/* AI detector target mask (0x18 view used by SCameraLens). */
typedef struct GuestAIDetector {
    uint8_t prefix[0x4];
    int32_t unk4;                   /* 0x04 */
    int32_t unk8;                   /* 0x08 */
    uint32_t unkC;                  /* 0x0C */
    uint8_t pad10[0x4];
    uint32_t targetMask;            /* 0x14 */
} GuestAIDetector;
_Static_assert(sizeof(GuestAIDetector) == 0x18, "GuestAIDetector");
_Static_assert(offsetof(GuestAIDetector, targetMask) == 0x14, "GuestAIDetector.targetMask");

/* scamera/scamera.h SCameraEye guest layout (0x78). */
typedef struct GuestCameraEye {
    union {
        GuestVec3d pos;             /* 0x00 */
        uint32_t posWords[6];       /* 0x00: same three doubles as dwords */
    };
    Matrix matrix;                  /* 0x18 */
    double halfX;                   /* 0x40 */
    double halfY;                   /* 0x48 */
    double range;                   /* 0x50 */
    uint8_t unk58[0x18];            /* 0x58 */
    uint8_t unk180;                 /* 0x70 */
    uint8_t unk181[7];              /* 0x71 */
} GuestCameraEye;
_Static_assert(sizeof(GuestCameraEye) == 0x78, "GuestCameraEye");
_Static_assert(offsetof(GuestCameraEye, matrix) == 0x18, "GuestCameraEye.matrix");
_Static_assert(offsetof(GuestCameraEye, unk180) == 0x70, "GuestCameraEye.unk180");

/* scamera/scamera.h SCameraLens guest layout (0x25E8). */
typedef struct GuestSCameraLens {
    GuestRigidDynCubeObj object;    /* 0x000 */
    float pitch;                    /* 0x0F0 */
    float yaw;                      /* 0x0F4 */
    float yawTarget;                /* 0x0F8 */
    int32_t wait;                   /* 0x0FC */
    int32_t dir;                    /* 0x100 */
    float damage;                   /* 0x104 */
    float maxDamage;                /* 0x108 */
    uint8_t unk10C[4];              /* 0x10C */
    GuestCameraEye eye;             /* 0x110: SCameraEye / DetectView */
    GuestAIDetector detector;       /* 0x188 */
    uint32_t seen;                  /* 0x1A0 */
    uint8_t unk1A4[8];              /* 0x1A4 */
    uint32_t seenAlarm;             /* 0x1AC */
    uint8_t unk1B0[0x25B8 - 0x1B0];
    uint32_t target;                /* 0x25B8 */
    int32_t lost;                   /* 0x25BC */
    uint32_t moveSound;             /* 0x25C0 */
    uint32_t beep;                  /* 0x25C4 */
    uint32_t beepLoop;              /* 0x25C8 */
    uint8_t explode;                /* 0x25CC */
    uint8_t unk25CD[3];             /* 0x25CD */
    uint32_t camera;                /* 0x25D0 */
    int32_t blinkWait;              /* 0x25D4 */
    int32_t blink;                  /* 0x25D8 */
    int32_t frameWait;              /* 0x25DC */
    int32_t frame;                  /* 0x25E0 */
    uint8_t unk25E4[4];             /* 0x25E4 */
} GuestSCameraLens;
_Static_assert(sizeof(GuestSCameraLens) == 0x25E8, "GuestSCameraLens");
_Static_assert(offsetof(GuestSCameraLens, pitch) == 0x0F0, "GuestSCameraLens.pitch");
_Static_assert(offsetof(GuestSCameraLens, eye) == 0x110, "GuestSCameraLens.eye");
_Static_assert(offsetof(GuestSCameraLens, detector) == 0x188, "GuestSCameraLens.detector");
_Static_assert(offsetof(GuestSCameraLens, target) == 0x25B8, "GuestSCameraLens.target");
_Static_assert(offsetof(GuestSCameraLens, moveSound) == 0x25C0, "GuestSCameraLens.moveSound");
_Static_assert(offsetof(GuestSCameraLens, beep) == 0x25C4, "GuestSCameraLens.beep");
_Static_assert(offsetof(GuestSCameraLens, beepLoop) == 0x25C8, "GuestSCameraLens.beepLoop");
_Static_assert(offsetof(GuestSCameraLens, explode) == 0x25CC, "GuestSCameraLens.explode");
_Static_assert(offsetof(GuestSCameraLens, camera) == 0x25D0, "GuestSCameraLens.camera");
_Static_assert(offsetof(GuestSCameraLens, blinkWait) == 0x25D4, "GuestSCameraLens.blinkWait");
_Static_assert(offsetof(GuestSCameraLens, blink) == 0x25D8, "GuestSCameraLens.blink");
_Static_assert(offsetof(GuestSCameraLens, frameWait) == 0x25DC, "GuestSCameraLens.frameWait");
_Static_assert(offsetof(GuestSCameraLens, frame) == 0x25E0, "GuestSCameraLens.frame");

/* scamera/SCamera_GetDetectInfo dispatch record (0x28). */
typedef struct GuestCameraDetectRecord {
    int32_t mask;                   /* 0x00 */
    int32_t pad04;
    uint32_t position[6];           /* 0x08: six dwords of the double position */
    int32_t hasTarget;              /* 0x20 */
    uint8_t visible;                /* 0x24 */
    uint8_t detected;               /* 0x25 */
    uint8_t pad26[2];
} GuestCameraDetectRecord;
_Static_assert(sizeof(GuestCameraDetectRecord) == 0x28, "GuestCameraDetectRecord");
_Static_assert(offsetof(GuestCameraDetectRecord, mask) == 0x00, "GuestCameraDetectRecord.mask");
_Static_assert(offsetof(GuestCameraDetectRecord, position) == 0x08, "GuestCameraDetectRecord.position");
_Static_assert(offsetof(GuestCameraDetectRecord, hasTarget) == 0x20, "GuestCameraDetectRecord.hasTarget");
_Static_assert(offsetof(GuestCameraDetectRecord, visible) == 0x24, "GuestCameraDetectRecord.visible");
_Static_assert(offsetof(GuestCameraDetectRecord, detected) == 0x25, "GuestCameraDetectRecord.detected");

/* scamera/scamera.h SCameraControl guest layout (0x2F4): a Terminal plus the
 * detection symbol flag and the "isDetection" script variable. */
typedef struct GuestSCameraControl {
    GuestRigidDynCubeObj object;    /* 0x000 */
    uint8_t unkF0[0xA0];            /* 0x0F0 */
    uint8_t exploded;               /* 0x190: terminal destroyed */
    uint8_t unk191[0x238 - 0x191];
    uint8_t inUse;                  /* 0x238 */
    uint8_t lastInUse;              /* 0x239 */
    uint8_t unk23A[2];              /* 0x23A */
    int32_t useTick;                /* 0x23C */
    uint8_t on;                     /* 0x240 */
    uint8_t hacked;                 /* 0x241 */
    uint8_t hackedTick;             /* 0x242 */
    uint8_t unk243;                 /* 0x243 */
    int32_t hackTick;               /* 0x244 */
    uint8_t registered;             /* 0x248 */
    uint8_t unk249[3];              /* 0x249 */
    float unk24C;                   /* 0x24C */
    GuestVarString script;          /* 0x250: Terminal expression */
    uint8_t detect;                 /* 0x2A0: detection boolean published to script */
    uint8_t symbolRegistered;       /* 0x2A1: isDetection symbol registered */
    uint8_t unk2A2[2];              /* 0x2A2 */
    GuestVarString condition;       /* 0x2A4: detection expression */
} GuestSCameraControl;
/* Retail size is 0x2F4; the embedded doubles give the host struct 8-byte alignment. */
_Static_assert(sizeof(GuestSCameraControl) == 0x2F8, "GuestSCameraControl");
_Static_assert(offsetof(GuestSCameraControl, exploded) == 0x190, "GuestSCameraControl.exploded");
_Static_assert(offsetof(GuestSCameraControl, useTick) == 0x23C, "GuestSCameraControl.useTick");
_Static_assert(offsetof(GuestSCameraControl, script) == 0x250, "GuestSCameraControl.script");
_Static_assert(offsetof(GuestSCameraControl, detect) == 0x2A0, "GuestSCameraControl.detect");
_Static_assert(offsetof(GuestSCameraControl, symbolRegistered) == 0x2A1, "GuestSCameraControl.symbolRegistered");
_Static_assert(offsetof(GuestSCameraControl, condition) == 0x2A4, "GuestSCameraControl.condition");

/* compmap/compmap.h ComputerRes frame count field used by SCameraLens_Run. */
typedef struct GuestComputerRes {
    uint8_t prefix0[0x4AC];
    uint16_t frameCount;            /* 0x4AC */
} GuestComputerRes;
_Static_assert(offsetof(GuestComputerRes, frameCount) == 0x4AC, "GuestComputerRes.frameCount");

/* fx/raingl.c RainEffect guest layout (0x88). */
typedef struct GuestRainEffect {
    GuestTask task;                 /* 0x00 */
    uint32_t rain;                  /* 0x20: Rain * */
    uint8_t isRain;                 /* 0x24 */
    uint8_t pad25[3];               /* 0x25 */
    float extentX;                  /* 0x28 */
    float extentY;                  /* 0x2C */
    float alpha;                    /* 0x30 */
    float alphaApplied;             /* 0x34 */
    uint8_t condition[0x50];        /* 0x38: VarString */
} GuestRainEffect;
_Static_assert(sizeof(GuestRainEffect) == 0x88, "GuestRainEffect");
_Static_assert(offsetof(GuestRainEffect, rain) == 0x20, "GuestRainEffect.rain");
_Static_assert(offsetof(GuestRainEffect, isRain) == 0x24, "GuestRainEffect.isRain");
_Static_assert(offsetof(GuestRainEffect, extentX) == 0x28, "GuestRainEffect.extentX");
_Static_assert(offsetof(GuestRainEffect, alpha) == 0x30, "GuestRainEffect.alpha");
_Static_assert(offsetof(GuestRainEffect, condition) == 0x38, "GuestRainEffect.condition");

/* fx/raingl.c Rain manager layout (fields Rain_New, Rain_Render,
 * Rain_UpdateGrid and Rain_Update_00499CF0 read and write). */
typedef struct GuestRain {
    uint8_t prefix0[0x68];
    uint32_t world;                 /* 0x68: Terrain * the drops collide against */
    uint8_t pad6C[0x57C - 0x6C];
    uint8_t drops[0x50][0x1C];      /* 0x57C: drop particles, seven floats each */
    int32_t dropCount;              /* 0xE3C */
    uint8_t padE40[0x1C];           /* 0xE40 */
    uint8_t grid[0x47E4];           /* 0xE5C: 0x240 grid rows of 0x20 bytes */
    int32_t cellX;                  /* 0x5640: current weather cell column */
    int32_t cellY;                  /* 0x5644: current weather cell row */
    int32_t tickCounter;            /* 0x5648: advanced by 3 each update */
    float spawnAccumulator;         /* 0x564C: drop spawn distance accumulator */
    int32_t isSnow;                 /* 0x5650: 1 when created with rain == 0 */
    uint32_t texture;               /* 0x5654: drop texture name */
    uint8_t pad5658[0x5698 - 0x5658];
    double heightHigh;              /* 0x5698: drop spawn height + depth */
    double heightLow;               /* 0x56A0: drop spawn height */
    float timer;                    /* 0x56A8: fall timer clamped to 0..1 */
    uint8_t isFalling;              /* 0x56AC */
    uint8_t gridDirty;              /* 0x56AD: grid rebuilt for this camera cell */
    uint8_t pad56AE[2];
    double camera[3];               /* 0x56B0: camera position the grid was built for */
    uint32_t color;                 /* 0x56C8: ARGB colour with alpha */
} GuestRain;
_Static_assert(offsetof(GuestRain, world) == 0x68, "GuestRain.world");
_Static_assert(offsetof(GuestRain, drops) == 0x57C, "GuestRain.drops");
_Static_assert(offsetof(GuestRain, dropCount) == 0xE3C, "GuestRain.dropCount");
_Static_assert(offsetof(GuestRain, grid) == 0xE5C, "GuestRain.grid");
_Static_assert(offsetof(GuestRain, cellX) == 0x5640, "GuestRain.cellX");
_Static_assert(offsetof(GuestRain, tickCounter) == 0x5648, "GuestRain.tickCounter");
_Static_assert(offsetof(GuestRain, spawnAccumulator) == 0x564C, "GuestRain.spawnAccumulator");
_Static_assert(offsetof(GuestRain, isSnow) == 0x5650, "GuestRain.isSnow");
_Static_assert(offsetof(GuestRain, heightHigh) == 0x5698, "GuestRain.heightHigh");
_Static_assert(offsetof(GuestRain, timer) == 0x56A8, "GuestRain.timer");
_Static_assert(offsetof(GuestRain, isFalling) == 0x56AC, "GuestRain.isFalling");
_Static_assert(offsetof(GuestRain, gridDirty) == 0x56AD, "GuestRain.gridDirty");
_Static_assert(offsetof(GuestRain, camera) == 0x56B0, "GuestRain.camera");
_Static_assert(offsetof(GuestRain, color) == 0x56C8, "GuestRain.color");

/* sky/skytypes.h SkyDome guest layout (0x48 angle field). */
typedef struct GuestSkyDome {
    uint8_t prefix0[0x48];
    float angle;                    /* 0x48 */
} GuestSkyDome;
_Static_assert(offsetof(GuestSkyDome, angle) == 0x48, "GuestSkyDome.angle");

/* watermesh/watermesh.h WaterMesh guest layout (light colour only). */
typedef struct GuestWaterMesh {
    uint8_t prefix0[0x4A54];
    float lightColor[3];            /* 0x4A54 */
} GuestWaterMesh;
_Static_assert(offsetof(GuestWaterMesh, lightColor) == 0x4A54, "GuestWaterMesh.lightColor");
/* mission/mission.h StatusMessage guest layout. */
typedef struct GuestStatusMessage {
    GuestTask task;                 /* 0x00 */
    GuestVec3d pos;                 /* 0x20 */
    Matrix matrix;                  /* 0x38 */
    uint8_t condition[0x50];        /* 0x60: VarString */
    uint32_t text;                  /* 0xB0: char * */
    char portrait[0x100];           /* 0xB4: portrait sprite name */
    char sound[0x10];               /* 0x1B4: sound name */
    uint8_t once;                   /* 0x1C4 */
    uint8_t shown;                  /* 0x1C5 */
    uint8_t plain;                  /* 0x1C6: draw as plain text, no portrait */
    uint8_t pad1C7;                 /* 0x1C7 */
    int32_t tickSent;               /* 0x1C8 */
    int32_t tickFinished;           /* 0x1CC */
    int32_t ticksSinceFinished;     /* 0x1D0 */
    uint8_t isSent;                 /* 0x1D4 */
    uint8_t registered;             /* 0x1D5 */
    uint8_t isFinished;             /* 0x1D6 */
    uint8_t pad1D7;                 /* 0x1D7 */
    uint32_t duration;              /* 0x1D8: float bits */
    int32_t pad1DC;                 /* 0x1DC */
} GuestStatusMessage;
_Static_assert(sizeof(GuestStatusMessage) == 0x1E0, "GuestStatusMessage");
_Static_assert(offsetof(GuestStatusMessage, condition) == 0x60, "GuestStatusMessage.condition");
_Static_assert(offsetof(GuestStatusMessage, text) == 0xB0, "GuestStatusMessage.text");
_Static_assert(offsetof(GuestStatusMessage, portrait) == 0xB4, "GuestStatusMessage.portrait");
_Static_assert(offsetof(GuestStatusMessage, sound) == 0x1B4, "GuestStatusMessage.sound");
_Static_assert(offsetof(GuestStatusMessage, once) == 0x1C4, "GuestStatusMessage.once");
_Static_assert(offsetof(GuestStatusMessage, shown) == 0x1C5, "GuestStatusMessage.shown");
_Static_assert(offsetof(GuestStatusMessage, plain) == 0x1C6, "GuestStatusMessage.plain");
_Static_assert(offsetof(GuestStatusMessage, tickSent) == 0x1C8, "GuestStatusMessage.tickSent");
_Static_assert(offsetof(GuestStatusMessage, tickFinished) == 0x1CC, "GuestStatusMessage.tickFinished");
_Static_assert(offsetof(GuestStatusMessage, ticksSinceFinished) == 0x1D0, "GuestStatusMessage.ticksSinceFinished");
_Static_assert(offsetof(GuestStatusMessage, isFinished) == 0x1D6, "GuestStatusMessage.isFinished");
_Static_assert(offsetof(GuestStatusMessage, duration) == 0x1D8, "GuestStatusMessage.duration");

/* TaskRef slot (qtask/TaskRef_Add returns Task **): the first dword holds the task. */
typedef struct GuestTaskRef {
    uint32_t task;                  /* 0x00: Task * */
} GuestTaskRef;
_Static_assert(offsetof(GuestTaskRef, task) == 0x00, "GuestTaskRef.task");

/* mission/mission.h StatusLine guest layout (0x102C). */
typedef struct GuestStatusLine {
    uint32_t msg;                   /* 0x00: Task ** */
    int32_t ticks;                  /* 0x04 */
    int32_t shownTicks;             /* 0x08 */
    uint32_t cursor;                /* 0x0C: char * */
    uint32_t texts[3];              /* 0x10 */
    uint32_t portrait;              /* 0x1C */
    uint8_t used;                   /* 0x20 */
    uint8_t pad21[3];               /* 0x21 */
    float width;                    /* 0x24 */
    float height;                   /* 0x28 */
    char text[0x1000];              /* 0x2C */
} GuestStatusLine;
_Static_assert(sizeof(GuestStatusLine) == 0x102C, "GuestStatusLine");
_Static_assert(offsetof(GuestStatusLine, msg) == 0x00, "GuestStatusLine.msg");
_Static_assert(offsetof(GuestStatusLine, used) == 0x20, "GuestStatusLine.used");

typedef struct GuestStatusMessageScreen {
    GuestTask task;                 /* 0x00 */
    GuestStatusLine lines[24];      /* 0x20 */
} GuestStatusMessageScreen;
_Static_assert(offsetof(GuestStatusMessageScreen, lines) == 0x20, "GuestStatusMessageScreen.lines");

/* d3d/d3d.h ClipRect guest layout (left/top at 0xC/0x10, sizes at 0x14/0x18). */
typedef struct GuestClipRect {
    uint8_t prefix0[0x0C];
    float left;                     /* 0x0C */
    float top;                      /* 0x10 */
    float width;                    /* 0x14 */
    float height;                   /* 0x18 */
} GuestClipRect;
_Static_assert(offsetof(GuestClipRect, left) == 0x0C, "GuestClipRect.left");
_Static_assert(offsetof(GuestClipRect, top) == 0x10, "GuestClipRect.top");
_Static_assert(offsetof(GuestClipRect, width) == 0x14, "GuestClipRect.width");
_Static_assert(offsetof(GuestClipRect, height) == 0x18, "GuestClipRect.height");

/* d3d/ExcludeArg guest layout (16 bytes). */
typedef struct GuestExcludeArg {
    uint32_t center;                /* 0x00: GuestVec3f * */
    uint32_t radius;                /* 0x04: float value read through a uint32 cast */
    uint32_t inside;                /* 0x08: int * */
    int32_t outside;                /* 0x0C */
} GuestExcludeArg;
_Static_assert(sizeof(GuestExcludeArg) == 0x10, "GuestExcludeArg");
_Static_assert(offsetof(GuestExcludeArg, center) == 0x00, "GuestExcludeArg.center");
_Static_assert(offsetof(GuestExcludeArg, radius) == 0x04, "GuestExcludeArg.radius");
_Static_assert(offsetof(GuestExcludeArg, inside) == 0x08, "GuestExcludeArg.inside");
_Static_assert(offsetof(GuestExcludeArg, outside) == 0x0C, "GuestExcludeArg.outside");

/* modelobj/modelobj.h ModelObj guest view used by SetObjectFog. */
typedef struct GuestModelObj {
    uint8_t prefix0[0x20];
    double position[3];             /* 0x20: world position */
    uint8_t unk38[0x70 - 0x38];
    float basis[3][3];              /* 0x70: orientation basis */
} GuestModelObj;
_Static_assert(offsetof(GuestModelObj, position) == 0x20, "GuestModelObj.position");
_Static_assert(offsetof(GuestModelObj, basis) == 0x70, "GuestModelObj.basis");

/* d3d/DDPIXELFORMAT fields read by the z-buffer caps callback. */
typedef struct GuestDxPixelFormat {
    uint32_t size;                  /* 0x00 */
    uint32_t flags;                 /* 0x04 */
    uint32_t fourCC;                /* 0x08 */
    uint32_t bitCount;              /* 0x0C */
} GuestDxPixelFormat;
_Static_assert(offsetof(GuestDxPixelFormat, flags) == 0x04, "GuestDxPixelFormat.flags");
_Static_assert(offsetof(GuestDxPixelFormat, bitCount) == 0x0C, "GuestDxPixelFormat.bitCount");

/* display/display.h DisplayMode guest view. */
typedef struct GuestDisplayMode {
    uint8_t prefix0[0x04];
    int32_t width;                  /* 0x04 */
    int32_t height;                 /* 0x08 */
    uint8_t unk0C[0x04];
    int32_t depth;                  /* 0x10 */
    uint8_t unk14[2];
    uint8_t fullscreen;             /* 0x16 */
    uint8_t unk17;
    int32_t refreshRate;            /* 0x18 */
    char name[];                    /* 0x1C: display mode description */
} GuestDisplayMode;
_Static_assert(offsetof(GuestDisplayMode, width) == 0x04, "GuestDisplayMode.width");
_Static_assert(offsetof(GuestDisplayMode, height) == 0x08, "GuestDisplayMode.height");
_Static_assert(offsetof(GuestDisplayMode, depth) == 0x10, "GuestDisplayMode.depth");
_Static_assert(offsetof(GuestDisplayMode, fullscreen) == 0x16, "GuestDisplayMode.fullscreen");
_Static_assert(offsetof(GuestDisplayMode, refreshRate) == 0x18, "GuestDisplayMode.refreshRate");
_Static_assert(offsetof(GuestDisplayMode, name) == 0x1C, "GuestDisplayMode.name");

/* display/display.h DisplayCallback list node (8 bytes). */
typedef struct GuestDisplayCallback {
    uint32_t next;                  /* 0x00: DisplayCallback * */
    uint32_t callback;              /* 0x04: guest code pointer */
} GuestDisplayCallback;
_Static_assert(sizeof(GuestDisplayCallback) == 0x08, "GuestDisplayCallback");
_Static_assert(offsetof(GuestDisplayCallback, next) == 0x00, "GuestDisplayCallback.next");
_Static_assert(offsetof(GuestDisplayCallback, callback) == 0x04, "GuestDisplayCallback.callback");

/* mission/mission.h StatusScreen guest view holding the message screen pointer. */
typedef struct GuestStatusScreen {
    uint8_t prefix0[0x4E4];
    uint32_t messages;              /* 0x4E4: StatusMessageScreen * */
} GuestStatusScreen;
_Static_assert(offsetof(GuestStatusScreen, messages) == 0x4E4, "GuestStatusScreen.messages");

/* weapon/HumanPlayer_UpdateWeaponInput weapon pickup grant argument (8 bytes). */
typedef struct GuestWeaponGrantArg {
    int32_t weaponId;               /* 0x00 */
    int32_t amount;                 /* 0x04 */
} GuestWeaponGrantArg;
_Static_assert(sizeof(GuestWeaponGrantArg) == 0x08, "GuestWeaponGrantArg");
_Static_assert(offsetof(GuestWeaponGrantArg, weaponId) == 0x00, "GuestWeaponGrantArg.weaponId");
_Static_assert(offsetof(GuestWeaponGrantArg, amount) == 0x04, "GuestWeaponGrantArg.amount");

/* human/Human_SendPosition position message built on the guest stack (0x28). */
typedef struct GuestPositionMessage {
    uint32_t human;                 /* 0x00 */
    uint32_t reserved04;            /* 0x04 */
    uint32_t position[6];           /* 0x08: six dwords of the double position */
    uint32_t radius;                /* 0x20 */
    uint32_t reserved24;            /* 0x24 */
} GuestPositionMessage;
_Static_assert(sizeof(GuestPositionMessage) == 0x28, "GuestPositionMessage");
_Static_assert(offsetof(GuestPositionMessage, position) == 0x08, "GuestPositionMessage.position");
_Static_assert(offsetof(GuestPositionMessage, radius) == 0x20, "GuestPositionMessage.radius");

/* core/Game guest layout additions: player table and PlayerXPHit byte. */
/* (defined below as a completion of the earlier GuestGame declaration) */

/* fx module guest layouts used by the typed-field sweep. */
typedef struct GuestVec3f {
    float x, y, z;
} GuestVec3f;
_Static_assert(sizeof(GuestVec3f) == 0x0C, "GuestVec3f");

typedef struct GuestBackgroundFX {
    uint8_t prefix20[0x20];
    uint32_t state;                 /* 0x20 */
} GuestBackgroundFX;
_Static_assert(offsetof(GuestBackgroundFX, state) == 0x20, "GuestBackgroundFX.state");

typedef struct GuestBandFilter {
    uint8_t prefix2c[0x2C];
    uint8_t texture[0x38];          /* 0x2C: embedded Texture */
    float color[3];                 /* 0x64 */
    uint32_t sprite;                /* 0x70: Sprite * */
} GuestBandFilter;
_Static_assert(offsetof(GuestBandFilter, texture) == 0x2C, "GuestBandFilter.texture");
_Static_assert(offsetof(GuestBandFilter, color) == 0x64, "GuestBandFilter.color");
_Static_assert(offsetof(GuestBandFilter, sprite) == 0x70, "GuestBandFilter.sprite");

typedef struct GuestFilterPrim {
    uint8_t prefix0c[0x0C];
    uint32_t state;                 /* 0x0C */
} GuestFilterPrim;
_Static_assert(offsetof(GuestFilterPrim, state) == 0x0C, "GuestFilterPrim.state");

typedef struct GuestCubeModifierView {
    uint8_t unk000[0x20];
    uint32_t world;                 /* 0x20: Terrain * */
    uint32_t unk024;
    uint32_t unk028;
    uint32_t unk02c;
    uint32_t unk030;
    uint32_t unk034;
    uint32_t unk038;
    uint32_t unk03c;
    uint32_t unk040;
    uint32_t unk044;
    uint32_t unk048;
    uint32_t unk04c;
    uint32_t unk050;
    uint32_t unk054;
    uint32_t unk058;
    uint32_t unk05c;
    uint32_t unk060;
    uint32_t unk064;
    uint32_t unk068;
    uint32_t unk06c;
    uint32_t level;                 /* 0x70 */
    char name[0x100];               /* 0x74 */
    uint32_t unk174;
} GuestCubeModifierView;
_Static_assert(offsetof(GuestCubeModifierView, world) == 0x20, "GuestCubeModifierView.world");
_Static_assert(offsetof(GuestCubeModifierView, level) == 0x70, "GuestCubeModifierView.level");
_Static_assert(offsetof(GuestCubeModifierView, name) == 0x74, "GuestCubeModifierView.name");
_Static_assert(sizeof(GuestCubeModifierView) == 0x178, "GuestCubeModifierView");

typedef struct GuestExplodeMagicObj {
    uint8_t prefix13c[0x13C];
    float damage;                   /* 0x13C */
} GuestExplodeMagicObj;
_Static_assert(offsetof(GuestExplodeMagicObj, damage) == 0x13C, "GuestExplodeMagicObj.damage");

typedef struct GuestHitArg {
    uint8_t prefix04[0x04];
    float damage;                   /* 0x04 */
} GuestHitArg;
_Static_assert(offsetof(GuestHitArg, damage) == 0x04, "GuestHitArg.damage");

typedef struct GuestExplodeObject {
    GuestTask task;                 /* 0x00 */
    uint8_t unk20[0x170];           /* 0x20 */
    uint8_t exploded;               /* 0x190 */
    uint8_t registered;             /* 0x191 */
    uint8_t pad192[0x1E8 - 0x192];
    float damage;                   /* 0x1E8 */
    float maxDamage;                /* 0x1EC */
    uint8_t pad1F0[0x1F4 - 0x1F0];
    uint32_t state;                 /* 0x1F4 */
    uint8_t pad1F8[0x234 - 0x1F8];
    uint8_t active;                 /* 0x234 */
} GuestExplodeObject;
_Static_assert(offsetof(GuestExplodeObject, exploded) == 0x190, "GuestExplodeObject.exploded");
_Static_assert(offsetof(GuestExplodeObject, registered) == 0x191, "GuestExplodeObject.registered");
_Static_assert(offsetof(GuestExplodeObject, damage) == 0x1E8, "GuestExplodeObject.damage");
_Static_assert(offsetof(GuestExplodeObject, maxDamage) == 0x1EC, "GuestExplodeObject.maxDamage");
_Static_assert(offsetof(GuestExplodeObject, state) == 0x1F4, "GuestExplodeObject.state");
_Static_assert(offsetof(GuestExplodeObject, active) == 0x234, "GuestExplodeObject.active");
_Static_assert(offsetof(GuestExplodeObject, task) == 0x00, "GuestExplodeObject.task");

typedef struct GuestExplosionSmoke {
    uint8_t prefix20[0x20];
    uint32_t frames;                /* 0x20 */
    uint32_t maxFrames;             /* 0x24 */
    GuestVec3d pos;                 /* 0x28 */
    uint32_t size;                  /* 0x40 */
    uint32_t dynamic;               /* 0x44 */
} GuestExplosionSmoke;
_Static_assert(offsetof(GuestExplosionSmoke, pos) == 0x28, "GuestExplosionSmoke.pos");
_Static_assert(offsetof(GuestExplosionSmoke, size) == 0x40, "GuestExplosionSmoke.size");

typedef struct GuestExplosion {
    uint8_t prefix40[0x40];
    uint32_t state;                 /* 0x40 */
    uint8_t pad44[0x40];            /* 0x44 */
    uint32_t field84;               /* 0x84 */
} GuestExplosion;
_Static_assert(offsetof(GuestExplosion, state) == 0x40, "GuestExplosion.state");
_Static_assert(offsetof(GuestExplosion, field84) == 0x84, "GuestExplosion.field84");

typedef struct GuestGlowFrame {
    uint8_t prefix04[0x04];
    uint32_t context;               /* 0x04 */
    uint8_t pad08[0x04];            /* 0x08 */
    uint32_t values[7];             /* 0x0C */
} GuestGlowFrame;
_Static_assert(sizeof(GuestGlowFrame) == 0x28, "GuestGlowFrame");
_Static_assert(offsetof(GuestGlowFrame, values) == 0x0C, "GuestGlowFrame.values");

typedef struct GuestLightmapInfo {
    uint8_t prefix3c[0x3C];
    int16_t refCount;               /* 0x3C */
    uint8_t pad3e[0x3A];            /* 0x3E */
    char name[0x10];                /* 0x78 */
} GuestLightmapInfo;
_Static_assert(offsetof(GuestLightmapInfo, refCount) == 0x3C, "GuestLightmapInfo.refCount");
_Static_assert(offsetof(GuestLightmapInfo, name) == 0x78, "GuestLightmapInfo.name");

typedef struct GuestScanEntry {
    uint32_t name;                  /* 0x00 */
    uint8_t pad04[0x04];            /* 0x04 */
    uint8_t skip;                   /* 0x08 */
} GuestScanEntry;
_Static_assert(offsetof(GuestScanEntry, skip) == 0x08, "GuestScanEntry.skip");

typedef struct GuestLightmapChunk {
    uint32_t words[10];             /* 0x00, 0x28 bytes */
} GuestLightmapChunk;
_Static_assert(sizeof(GuestLightmapChunk) == 0x28, "GuestLightmapChunk");

typedef struct GuestLightmapTex {
    uint8_t prefix24[0x24];
    uint32_t data;                  /* 0x24 */
    uint8_t pad28[0x04];
} GuestLightmapTex;
_Static_assert(sizeof(GuestLightmapTex) == 0x2C, "GuestLightmapTex");
_Static_assert(offsetof(GuestLightmapTex, data) == 0x24, "GuestLightmapTex.data");

typedef struct GuestLightmapRef {
    uint32_t lightmaps;             /* 0x00 */
    uint8_t pad04[0x1C];            /* 0x04 */
    uint32_t uploaded;              /* 0x20 */
} GuestLightmapRef;
_Static_assert(sizeof(GuestLightmapRef) == 0x24, "GuestLightmapRef");
_Static_assert(offsetof(GuestLightmapRef, uploaded) == 0x20, "GuestLightmapRef.uploaded");

typedef struct GuestLightmaps {
    uint8_t prefix24[0x24];
    uint32_t flag24;                /* 0x24 */
    uint8_t pad28[0x04];
    int32_t count;                  /* 0x2C */
    uint8_t pad30[0x08];
    uint32_t chunks;                /* 0x38 */
    GuestLightmapTex textures[];    /* 0x3C */
} GuestLightmaps;
_Static_assert(offsetof(GuestLightmaps, flag24) == 0x24, "GuestLightmaps.flag24");
_Static_assert(offsetof(GuestLightmaps, count) == 0x2C, "GuestLightmaps.count");
_Static_assert(offsetof(GuestLightmaps, chunks) == 0x38, "GuestLightmaps.chunks");
_Static_assert(offsetof(GuestLightmaps, textures) == 0x3C, "GuestLightmaps.textures");

typedef struct GuestLightmapObject {
    uint8_t prefix6c[0x6C];
    uint32_t info;                  /* 0x6C: GuestLightmapInfo * */
    uint8_t pad70[0x6C];            /* 0x70 */
    uint32_t refs;                  /* 0xDC: GuestLightmapRef * */
} GuestLightmapObject;
_Static_assert(offsetof(GuestLightmapObject, info) == 0x6C, "GuestLightmapObject.info");
_Static_assert(offsetof(GuestLightmapObject, refs) == 0xDC, "GuestLightmapObject.refs");

typedef struct GuestParticle2DItem {
    GuestVec3d pos;                 /* 0x00 */
    GuestVec3f vel;                 /* 0x18 */
    uint8_t pad24[0x0C];            /* 0x24 */
    uint32_t level;                 /* 0x30 */
} GuestParticle2DItem;
_Static_assert(offsetof(GuestParticle2DItem, pos) == 0x00, "GuestParticle2DItem.pos");
_Static_assert(offsetof(GuestParticle2DItem, vel) == 0x18, "GuestParticle2DItem.vel");
_Static_assert(offsetof(GuestParticle2DItem, level) == 0x30, "GuestParticle2DItem.level");

typedef struct GuestRainDrop {
    float pos[3];                   /* 0x00 */
    float vel[3];                   /* 0x0C */
} GuestRainDrop;
_Static_assert(offsetof(GuestRainDrop, vel) == 0x0C, "GuestRainDrop.vel");

typedef struct GuestParticle2DTask {
    uint8_t prefix68[0x68];
    uint32_t field68;               /* 0x68 */
    uint32_t items;                 /* 0x6C: GuestParticle2DItem ** */
    uint32_t field70;               /* 0x70 */
    uint32_t field74;               /* 0x74 */
    uint32_t field78;               /* 0x78 */
    uint32_t field7c;               /* 0x7C */
    uint32_t field80;               /* 0x80 */
    uint8_t pad84[0x04];
    double min[3];                  /* 0x88 */
    double max[3];                  /* 0xA0 */
    uint32_t dynObj;                /* 0xB8 */
    uint8_t padBC[0xDC - 0xBC];     /* 0xBC */
    float lightScale;               /* 0xDC */
    uint8_t padE0[0xF0 - 0xE0];     /* 0xE0 */
    uint32_t count;                 /* 0xF0 */
    uint32_t padF4;
    int32_t allocated;              /* 0xF8 */
    uint8_t fieldFC;                /* 0xFC */
    uint8_t autoDelete;             /* 0xFD */
} GuestParticle2DTask;
_Static_assert(offsetof(GuestParticle2DTask, items) == 0x6C, "GuestParticle2DTask.items");
_Static_assert(offsetof(GuestParticle2DTask, min) == 0x88, "GuestParticle2DTask.min");
_Static_assert(offsetof(GuestParticle2DTask, max) == 0xA0, "GuestParticle2DTask.max");
_Static_assert(offsetof(GuestParticle2DTask, dynObj) == 0xB8, "GuestParticle2DTask.dynObj");
_Static_assert(offsetof(GuestParticle2DTask, count) == 0xF0, "GuestParticle2DTask.count");
_Static_assert(offsetof(GuestParticle2DTask, allocated) == 0xF8, "GuestParticle2DTask.allocated");
_Static_assert(offsetof(GuestParticle2DTask, autoDelete) == 0xFD, "GuestParticle2DTask.autoDelete");

typedef struct GuestParticleSystem {
    uint8_t prefix7c[0x7C];
    uint32_t list;                  /* 0x7C */
    uint32_t world;                 /* 0x80: Terrain * */
} GuestParticleSystem;
_Static_assert(offsetof(GuestParticleSystem, list) == 0x7C, "GuestParticleSystem.list");
_Static_assert(offsetof(GuestParticleSystem, world) == 0x80, "GuestParticleSystem.world");

typedef struct GuestRainCell {
    GuestVec3d pos;                 /* 0x00 */
    uint8_t pad18[4];               /* 0x18 */
    uint32_t visible;               /* 0x1C */
} GuestRainCell;
_Static_assert(sizeof(GuestRainCell) == 0x20, "GuestRainCell");
_Static_assert(offsetof(GuestRainCell, visible) == 0x1C, "GuestRainCell.visible");

typedef struct GuestRainObj {
    GuestTask task;                 /* 0x00 */
    uint8_t pad20[0x68 - 0x20];     /* 0x20 */
    GuestRainCell cells[343];       /* 0x68: 7x7x7 grid */
    uint32_t dropBuffer;            /* 0x2B48 */
    uint32_t drops[20];             /* 0x2B4C */
    uint8_t pad2b9c[4];
    uint32_t soundBucket;           /* 0x2BA0 */
    uint32_t soundName;             /* 0x2BA4 */
    uint32_t field2ba8;             /* 0x2BA8 */
    uint32_t field2bac;             /* 0x2BAC */
    uint32_t field2bb0;             /* 0x2BB0 */
    uint32_t field2bb4;             /* 0x2BB4 */
    uint32_t field2bb8;             /* 0x2BB8 */
    uint8_t pad2bbc[0x4C];          /* 0x2BBC */
    double bounds[8];               /* 0x2C08 */
    uint8_t pad2c48[0x0C];          /* 0x2C48 */
    uint32_t field2c54;             /* 0x2C54 */
    uint32_t field2c58;             /* 0x2C58 */
    uint32_t field2c5c;             /* 0x2C5C */
    uint8_t pad2c60[0x0C];
    float field2c6c;                /* 0x2C6C */
    float field2c70;                /* 0x2C70 */
    uint32_t field2c74;             /* 0x2C74 */
    uint32_t field2c78;             /* 0x2C78 */
    float field2c7c;                /* 0x2C7C */
    uint8_t pad2c80[4];
    uint32_t field2c84;             /* 0x2C84 */
    uint8_t pad2c88[0x10];          /* 0x2C88 */
    float field2c98;                /* 0x2C98 */
    float field2c9c;                /* 0x2C9C */
    float field2ca0;                /* 0x2CA0 */
    float field2ca4;                /* 0x2CA4 */
    int32_t dropCount;              /* 0x2CA8 */
    uint32_t field2cac;             /* 0x2CAC */
    uint32_t field2cb0;             /* 0x2CB0 */
    uint8_t field2cb4;              /* 0x2CB4 */
    uint8_t pad2cb5[3];
    uint8_t condition[0x50];        /* 0x2CB8 */
    uint8_t pad2d08[4];
    uint32_t field2d0c;             /* 0x2D0C */
    uint8_t pad2d10[0x4288 - 0x2D10];
    uint32_t hitCount;              /* 0x4288 */
} GuestRainObj;
_Static_assert(offsetof(GuestRainObj, drops) == 0x2B4C, "GuestRainObj.drops");
_Static_assert(offsetof(GuestRainObj, bounds) == 0x2C08, "GuestRainObj.bounds");
_Static_assert(offsetof(GuestRainObj, dropCount) == 0x2CA8, "GuestRainObj.dropCount");
_Static_assert(offsetof(GuestRainObj, condition) == 0x2CB8, "GuestRainObj.condition");
_Static_assert(offsetof(GuestRainObj, hitCount) == 0x4288, "GuestRainObj.hitCount");

typedef struct GuestSkyTask {
    uint8_t prefix68[0x68];
    uint32_t world;                 /* 0x68: Terrain * */
    uint32_t field6c;               /* 0x6C */
    uint32_t field70;               /* 0x70 */
} GuestSkyTask;
_Static_assert(offsetof(GuestSkyTask, world) == 0x68, "GuestSkyTask.world");
_Static_assert(offsetof(GuestSkyTask, field6c) == 0x6C, "GuestSkyTask.field6c");
_Static_assert(offsetof(GuestSkyTask, field70) == 0x70, "GuestSkyTask.field70");

typedef struct GuestSmoke {
    GuestTask task;                 /* 0x00 */
    uint8_t registered;             /* 0x20 */
    uint8_t pad21[7];
    GuestVec3d origin;              /* 0x28 */
    GuestVec3d position;            /* 0x40 */
    uint8_t pad58[0x24];            /* 0x58 */
    uint32_t field7c;               /* 0x7C */
    uint32_t field80;               /* 0x80 */
    float field84;                  /* 0x84 */
    float field88;                  /* 0x88 */
    float field8c;                  /* 0x8C */
    float field90;                  /* 0x90 */
    uint32_t pad94;
    uint32_t field98;               /* 0x98 */
    float field9c;                  /* 0x9C */
    float fielda0;                  /* 0xA0 */
    uint8_t condition[0x50];        /* 0xA4 */
    uint32_t fieldf4;               /* 0xF4 */
    int32_t fieldf8;                /* 0xF8 */
    float fieldfc;                  /* 0xFC */
    float field100;                 /* 0x100 */
    float field104;                 /* 0x104 */
    float field108;                 /* 0x108 */
    float field10c;                 /* 0x10C */
    float field110;                 /* 0x110 */
    float field114;                 /* 0x114 */
    int32_t field118;               /* 0x118 */
    uint32_t field11c;              /* 0x11C */
    uint32_t field120;              /* 0x120 */
    float field124;                 /* 0x124 */
    float field128;                 /* 0x128 */
    uint8_t pad12c[4];
    GuestVec3d axes;                /* 0x130 */
    uint8_t pad148[0x28];           /* 0x148 */
    uint8_t field170;               /* 0x170 */
    uint8_t field171;               /* 0x171 */
} GuestSmoke;
_Static_assert(offsetof(GuestSmoke, task) == 0x00, "GuestSmoke.task");
_Static_assert(offsetof(GuestSmoke, origin) == 0x28, "GuestSmoke.origin");
_Static_assert(offsetof(GuestSmoke, position) == 0x40, "GuestSmoke.position");
_Static_assert(offsetof(GuestSmoke, condition) == 0xA4, "GuestSmoke.condition");
_Static_assert(offsetof(GuestSmoke, axes) == 0x130, "GuestSmoke.axes");
_Static_assert(offsetof(GuestSmoke, field170) == 0x170, "GuestSmoke.field170");

typedef struct GuestVisibility {
    float axis[9];                  /* 0x00: 0x00BCAAE0 */
    uint8_t pad24[4];
    double center[3];               /* 0x28: 0x00BCAB08 */
    float limitX;                   /* 0x40 */
    float limitY;                   /* 0x44 */
} GuestVisibility;
_Static_assert(offsetof(GuestVisibility, center) == 0x28, "GuestVisibility.center");
_Static_assert(offsetof(GuestVisibility, limitX) == 0x40, "GuestVisibility.limitX");

typedef struct GuestWater {
    uint8_t prefix20[0x20];
    GuestVec3d pos;                 /* 0x20 */
    uint8_t prefix38[0xB8];         /* 0x38 */
    uint32_t world;                 /* 0xF0: Terrain * */
    uint8_t padF4[0x4B4C - 0xF4];
    float field4b4c;                /* 0x4B4C */
    float field4b50;                /* 0x4B50 */
    float field4b54;                /* 0x4B54 */
    float field4b58;                /* 0x4B58 */
    float field4b5c;                /* 0x4B5C */
    float field4b60;                /* 0x4B60 */
    uint8_t pad4b64[0x4B78 - 0x4B64];
    float waveHeight;               /* 0x4B78 */
    uint8_t pad4b7c[0x4B8C - 0x4B7C];
    float baseHeight;               /* 0x4B8C */
    uint8_t pad4b90[0x4BA0 - 0x4B90];
    int32_t runCount;               /* 0x4BA0: incremented on every Water_Run */
    uint8_t pad4ba4[0x4BE8 - 0x4BA4];
    double bounds[6];               /* 0x4BE8 */
    int32_t field4c18;              /* 0x4C18 */
    float level;                    /* 0x4C1C */
    int32_t id;                     /* 0x4C20 */
    uint32_t field4c24;             /* 0x4C24 */
    uint32_t field4c28;             /* 0x4C28 */
    uint32_t field4c2c;             /* 0x4C2C */
    uint32_t field4c30;             /* 0x4C30 */
    uint32_t field4c34;             /* 0x4C34 */
    int32_t field4c38;              /* 0x4C38 */
    int32_t field4c3c;              /* 0x4C3C */
    int32_t field4c40;              /* 0x4C40 */
    int32_t field4c44;              /* 0x4C44 */
} GuestWater;
_Static_assert(offsetof(GuestWater, pos) == 0x20, "GuestWater.pos");
_Static_assert(offsetof(GuestWater, world) == 0xF0, "GuestWater.world");
_Static_assert(offsetof(GuestWater, field4b4c) == 0x4B4C, "GuestWater.field4b4c");
_Static_assert(offsetof(GuestWater, runCount) == 0x4BA0, "GuestWater.runCount");
_Static_assert(offsetof(GuestWater, waveHeight) == 0x4B78, "GuestWater.waveHeight");
_Static_assert(offsetof(GuestWater, baseHeight) == 0x4B8C, "GuestWater.baseHeight");
_Static_assert(offsetof(GuestWater, bounds) == 0x4BE8, "GuestWater.bounds");
_Static_assert(offsetof(GuestWater, level) == 0x4C1C, "GuestWater.level");
_Static_assert(offsetof(GuestWater, id) == 0x4C20, "GuestWater.id");
_Static_assert(offsetof(GuestWater, field4c44) == 0x4C44, "GuestWater.field4c44");


/* humanai/humanaitypes.h AIAction guest layout (0x30). */
typedef struct GuestAIAction {
    uint8_t pad14[0x14];
    uint32_t start;                 /* 0x14: start callback */
    uint32_t update;                /* 0x18: update callback */
    uint32_t resume;                /* 0x1C: resume callback */
    uint32_t end;                   /* 0x20: end callback */
    uint32_t step;                  /* 0x24: step callback */
    int32_t param;                  /* 0x28: parameter block (AIParam *) */
    uint8_t tail2C[0x4];
} GuestAIAction;
_Static_assert(offsetof(GuestAIAction, resume) == 0x1C, "GuestAIAction.resume");
_Static_assert(offsetof(GuestAIAction, end) == 0x20, "GuestAIAction.end");
_Static_assert(offsetof(GuestAIAction, step) == 0x24, "GuestAIAction.step");
_Static_assert(offsetof(GuestAIAction, param) == 0x28, "GuestAIAction.param");

/* humanai/humanaitypes.h AIView guest layout (0xC0): position, eye, body and view rotations. */
typedef struct GuestAIView {
    uint8_t pad18[0x18];
    double eyeX;                    /* 0x18 */
    double eyeY;                    /* 0x20 */
    double eyeZ;                    /* 0x28 */
    uint8_t pad34[0x4];
    float body1;                    /* 0x34: body[1] */
    uint8_t pad38[0x8];
    float body4;                    /* 0x40: body[4] */
    uint8_t pad44[0x8];
    float body7;                    /* 0x4C: body[7] */
    uint8_t pad50[0x8];
    float view0;                    /* 0x58: view[0] */
    float view1;                    /* 0x5C */
    float view2;                    /* 0x60 */
    float view3;                    /* 0x64 */
    float view4;                    /* 0x68 */
    float view5;                    /* 0x6C */
    float view6;                    /* 0x70 */
    float view7;                    /* 0x74 */
    float view8;                    /* 0x78 */
    uint8_t pad7C[0x4];
    double alpha;                   /* 0x80 */
    double gamma;                   /* 0x88 */
    uint32_t lengthLow;             /* 0x90: low dword of length */
    uint32_t lengthHigh;            /* 0x94: high dword of length */
    uint32_t alarmLengthLow;        /* 0x98: low dword of alarmLength */
    uint32_t alarmLengthHigh;       /* 0x9C: high dword of alarmLength */
    double secAlpha;                /* 0xA0 */
    double secGamma;                /* 0xA8 */
    double secLength;               /* 0xB0 */
    double secAlarmLength;          /* 0xB8 */
} GuestAIView;
_Static_assert(offsetof(GuestAIView, alpha) == 0x80, "GuestAIView.alpha");
_Static_assert(offsetof(GuestAIView, secAlarmLength) == 0xB8, "GuestAIView.secAlarmLength");

/* humanai/humanaitypes.h CombatData guest layout (the AIAction_Combat parameter block). */
typedef struct GuestCombatData {
    uint8_t pad8[0x8];
    double dist;                    /* 0x08 */
    uint8_t pad10[0x8];
    int32_t count;                  /* 0x18 */
    int32_t frame;                  /* 0x1C */
    uint8_t pad20[0x1];
    uint8_t spoke;                  /* 0x21 */
    uint8_t tail22[0x6];
} GuestCombatData;
_Static_assert(offsetof(GuestCombatData, dist) == 0x08, "GuestCombatData.dist");
_Static_assert(offsetof(GuestCombatData, count) == 0x18, "GuestCombatData.count");
_Static_assert(offsetof(GuestCombatData, spoke) == 0x21, "GuestCombatData.spoke");

/* ai/guardgenerator partial guest view of a GuardTemplate. */
typedef struct GuestGuardTemplate {
    uint8_t pad1C[0x1C];
    uint16_t unk1C;                 /* 0x1C */
    uint8_t pad1E[0x2];
    int32_t unk20;                  /* 0x20 */
    uint8_t pad24[0x4];
    int32_t unk28;                  /* 0x28 */
} GuestGuardTemplate;
_Static_assert(offsetof(GuestGuardTemplate, unk1C) == 0x1C, "GuestGuardTemplate.unk1C");
_Static_assert(offsetof(GuestGuardTemplate, unk28) == 0x28, "GuestGuardTemplate.unk28");

/* ai/AIDetector slot: a Node followed by the tracked task and its state. */
typedef struct GuestAIDetectSlot {
    uint8_t pad8[0x8];
    uint32_t unk8;                  /* 0x08 */
    uint8_t padC[0x4];
    int32_t unk10;                  /* 0x10 */
    int32_t unk14;                  /* 0x14 */
    uint8_t pad18[0x8];
    double unk20;                   /* 0x20 */
    uint8_t unk28;                  /* 0x28 */
    uint8_t unk29;                  /* 0x29 */
    uint8_t unk2A;                  /* 0x2A */
} GuestAIDetectSlot;
_Static_assert(offsetof(GuestAIDetectSlot, unk20) == 0x20, "GuestAIDetectSlot.unk20");

/* ai/view partial guest view. */
typedef struct GuestViewObj {
    uint8_t pad50[0x50];
    float unk50;                    /* 0x50 */
    float unk54;                    /* 0x54 */
    float unk58;                    /* 0x58 */
    float unk5C;                    /* 0x5C */
    float unk60;                    /* 0x60 */
    float unk64;                    /* 0x64 */
    float unk68;                    /* 0x68 */
    float unk6C;                    /* 0x6C */
    float unk70;                    /* 0x70 */
    int32_t unk74;                  /* 0x74 */
} GuestViewObj;
_Static_assert(offsetof(GuestViewObj, unk74) == 0x74, "GuestViewObj.unk74");

/* ai/panic partial guest view. */
typedef struct GuestPanicData {
    uint8_t pad18[0x18];
    double unk18;                   /* 0x18 */
    uint32_t unk20;                 /* 0x20 */
} GuestPanicData;
_Static_assert(offsetof(GuestPanicData, unk20) == 0x20, "GuestPanicData.unk20");

/* humanai/graphnodetypes.h NodeGrid guest view: grid extent and cells. */
typedef struct GuestNodeGrid {
    uint8_t pad14[0x14];
    int32_t w;                      /* 0x14 */
    int32_t h;                      /* 0x18 */
} GuestNodeGrid;
_Static_assert(offsetof(GuestNodeGrid, w) == 0x14, "GuestNodeGrid.w");
_Static_assert(offsetof(GuestNodeGrid, h) == 0x18, "GuestNodeGrid.h");


/* Partial render/offscreen buffer layout (0x0C). */
typedef struct GuestOffscreenBuffer {
    int32_t width;                  /* 0x00 */
    int32_t height;                 /* 0x04 */
    uint32_t pixels;                /* 0x08: pixel buffer guest pointer */
} GuestOffscreenBuffer;
_Static_assert(sizeof(GuestOffscreenBuffer) == 0x0C, "GuestOffscreenBuffer");
_Static_assert(offsetof(GuestOffscreenBuffer, width) == 0x00, "GuestOffscreenBuffer.width");
_Static_assert(offsetof(GuestOffscreenBuffer, height) == 0x04, "GuestOffscreenBuffer.height");
_Static_assert(offsetof(GuestOffscreenBuffer, pixels) == 0x08, "GuestOffscreenBuffer.pixels");

/* Partial menu/menutypes.h picture entry and its table in MenuManager (32 x 0x44). */
typedef struct GuestMenuManagerElement {
    char name[0x40];                /* 0x00 */
    uint32_t text;                  /* 0x40: Text * */
} GuestMenuManagerElement;
_Static_assert(sizeof(GuestMenuManagerElement) == 0x44, "GuestMenuManagerElement");
_Static_assert(offsetof(GuestMenuManagerElement, text) == 0x40, "GuestMenuManagerElement.text");

typedef struct GuestMenuManagerPics {
    uint8_t prefix0[0x1DE4];
    GuestMenuManagerElement elements[32]; /* 0x1DE4 */
    uint8_t pad2664[4];             /* 0x2664 */
    int16_t count;                  /* 0x2668 */
} GuestMenuManagerPics;
_Static_assert(offsetof(GuestMenuManagerPics, elements) == 0x1DE4, "GuestMenuManagerPics.elements");
_Static_assert(offsetof(GuestMenuManagerPics, count) == 0x2668, "GuestMenuManagerPics.count");

/* Partial menu/menutypes.h list box layout (64 entries of 0x2C at 0xE0). */
typedef struct GuestListBoxItem {
    int32_t id;                     /* 0x00 */
    char text[0x28];                /* 0x04 */
} GuestListBoxItem;
_Static_assert(sizeof(GuestListBoxItem) == 0x2C, "GuestListBoxItem");
_Static_assert(offsetof(GuestListBoxItem, text) == 0x04, "GuestListBoxItem.text");

typedef struct GuestListBox {
    uint8_t prefix0[0xE0];
    GuestListBoxItem items[64];     /* 0xE0 */
    int32_t count;                  /* 0xBE0 */
} GuestListBox;
_Static_assert(offsetof(GuestListBox, items) == 0xE0, "GuestListBox.items");
_Static_assert(offsetof(GuestListBox, count) == 0xBE0, "GuestListBox.count");

/* Partial conditional menu-text view (enabled flag at 0x214). */
typedef struct GuestMenuTextConditional {
    uint8_t prefix0[0x214];
    int32_t enabled;                /* 0x214 */
} GuestMenuTextConditional;
_Static_assert(offsetof(GuestMenuTextConditional, enabled) == 0x214, "GuestMenuTextConditional.enabled");
#endif
