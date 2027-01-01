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
    union { double x; uint32_t xBits[2]; };
    union { double y; uint32_t yBits[2]; };
    union { double z; uint32_t zBits[2]; };
} GuestVec3d;
_Static_assert(offsetof(GuestVec3d, yBits) == 0x08, "GuestVec3d.yBits");
_Static_assert(offsetof(GuestVec3d, zBits) == 0x10, "GuestVec3d.zBits");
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
    union { float pitch; uint32_t pitchBits; };
    union { float yaw; uint32_t yawBits; };
    union { float dist; uint32_t distBits; };
    union { float target; uint32_t targetBits; };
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
    union { double eye[3]; uint32_t eyeBits[6]; };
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
    union { double camPos[3]; uint32_t camPosBits[6]; };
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
    uint8_t animEvent[0x1C];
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
    uint8_t graphPrefix[0x58 - 0x20];
    int32_t capacity;               /* 0x58 */
    int32_t nodeCount;              /* 0x5C */
    int32_t linkCount;              /* 0x60 */
    uint8_t flags[0x6C - 0x64];
    uint32_t nodes;                 /* 0x6C: guest pointer */
    uint8_t links[0x10];            /* 0x70: guest List */
} GuestGraph;
_Static_assert(sizeof(GuestGraph) == 0x80, "GuestGraph");
_Static_assert(offsetof(GuestGraph, taskType) == 0x1C, "GuestGraph.taskType");
_Static_assert(offsetof(GuestGraph, capacity) == 0x58, "GuestGraph.capacity");
_Static_assert(offsetof(GuestGraph, linkCount) == 0x60, "GuestGraph.linkCount");
_Static_assert(offsetof(GuestGraph, nodes) == 0x6C, "GuestGraph.nodes");
_Static_assert(offsetof(GuestGraph, links) == 0x70, "GuestGraph.links");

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

/* door/door.h Door guest layout (0x328); only active simple fields named. */
typedef struct GuestDoor {
    uint8_t prefix0[0x13C];
    uint8_t pickable;               /* 0x13C */
    uint8_t unk13D[3];
    uint8_t fields140[0x198 - 0x140];
    uint8_t isLocked;               /* 0x198 */
    uint8_t isOpen;                 /* 0x199 */
    uint8_t isClosed;               /* 0x19A */
    uint8_t isLastOpen;             /* 0x19B */
    uint8_t isLastClosed;           /* 0x19C */
    uint8_t isPicked;               /* 0x19D */
    uint8_t registered;             /* 0x19E */
    uint8_t unk19F;
    uint8_t expressions[0x290 - 0x1A0];
    uint8_t opening;                /* 0x290 */
    uint8_t tail[0x328 - 0x291];
} GuestDoor;
_Static_assert(sizeof(GuestDoor) == 0x328, "GuestDoor");
_Static_assert(offsetof(GuestDoor, pickable) == 0x13C, "GuestDoor.pickable");
_Static_assert(offsetof(GuestDoor, isLocked) == 0x198, "GuestDoor.isLocked");
_Static_assert(offsetof(GuestDoor, isOpen) == 0x199, "GuestDoor.isOpen");
_Static_assert(offsetof(GuestDoor, isClosed) == 0x19A, "GuestDoor.isClosed");
_Static_assert(offsetof(GuestDoor, opening) == 0x290, "GuestDoor.opening");

/* door/doortypes.h Cabinet guest layout (0x138). */
typedef struct GuestCabinet {
    uint8_t prefix0[0x11C];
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
    uint8_t taskPrefix[0x20];
    uint8_t cond[0x90];             /* VarString at 0x20; following name/state bytes are reserved */
    uint8_t isRun;                  /* 0xB0 */
    uint8_t isLastRun;              /* 0xB1 */
    uint8_t tail[0x128 - 0xB2];
} GuestConditionalSound;
_Static_assert(sizeof(GuestConditionalSound) == 0x128, "GuestConditionalSound");
_Static_assert(offsetof(GuestConditionalSound, cond) == 0x20, "GuestConditionalSound.cond");
_Static_assert(offsetof(GuestConditionalSound, isRun) == 0xB0, "GuestConditionalSound.isRun");
_Static_assert(offsetof(GuestConditionalSound, isLastRun) == 0xB1, "GuestConditionalSound.isLastRun");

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
    uint8_t prefix0[0x7C];
    int16_t vertexCount;            /* 0x7C */
    int16_t attachCount;            /* 0x7E */
    uint8_t unk80[8];
    uint32_t verts;                 /* 0x88 */
    uint32_t attach;                /* 0x8C */
} GuestMeshHeader;
_Static_assert(sizeof(GuestMeshHeader) == 0x90, "GuestMeshHeader");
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


/* binocular/binoculartypes.h AIStationaryGun/DetectQuery partial views. */
typedef struct GuestAIStationaryGun {
    uint8_t taskPrefix[0x14];
    uint32_t parent;                /* 0x14: Task *parent */
    uint8_t fields18[0x130 - 0x18];
    uint32_t owner;                 /* 0x130: RigidDynCubeObj *owner */
} GuestAIStationaryGun;
_Static_assert(offsetof(GuestAIStationaryGun, parent) == 0x14, "GuestAIStationaryGun.parent");
_Static_assert(offsetof(GuestAIStationaryGun, owner) == 0x130, "GuestAIStationaryGun.owner");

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
    uint8_t prefix0[0x208];
    uint32_t user;                  /* 0x208: carrier Human/Task pointer */
    uint8_t prefix20C[0x21C - 0x20C];
    uint8_t used;                   /* 0x21C */
} GuestStatGun;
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
    uint8_t aiTail[0xB8 - 0x80];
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

/* flow/flow.h Flow guest layout; globalData_00567c8c is a Flow pointer. */
typedef struct GuestFlow {
    uint8_t taskPrefix[0x20];
    uint32_t screen;                /* 0x20 */
    uint32_t unk24;                 /* 0x24 */
    int32_t event;                  /* 0x28 */
    int32_t request;                /* 0x2C */
    int32_t startTime;              /* 0x30 */
    int32_t frames;                 /* 0x34 */
    int32_t renders;                /* 0x38 */
    int32_t fps;                    /* 0x3C */
    uint8_t reserved40[0x50 - 0x40]; /* 0x40..0x4F */
    int32_t pauseAccum;             /* 0x50: accumulated pause milliseconds */
} GuestFlow;
_Static_assert(offsetof(GuestFlow, screen) == 0x20, "GuestFlow.screen");
_Static_assert(offsetof(GuestFlow, request) == 0x2C, "GuestFlow.request");
_Static_assert(offsetof(GuestFlow, renders) == 0x38, "GuestFlow.renders");
_Static_assert(offsetof(GuestFlow, fps) == 0x3C, "GuestFlow.fps");
_Static_assert(offsetof(GuestFlow, pauseAccum) == 0x50, "GuestFlow.pauseAccum");

/* Verified US global slots that hold guest context pointers. */
#define US_FLOW_PTR_ADDR           0x00567C8Cu
#define US_FLOW_PAUSE_START_ADDR   0x00567C78u
#define US_FLOW_PAUSE_COUNT_ADDR   0x00567C80u
#define US_GAME_PTR_ADDR           0x0057BABCu
#define US_LEVEL_PTR_ADDR          0x00A758A4u
#define US_LEVEL_FLOW_PTR_ADDR     0x00BC2360u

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
    uint8_t taskPrefix[0x20];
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

/* Partial core context views: Game, LevelFlow, Level, GameScreen. */
typedef struct GuestGame {
    uint8_t taskPrefix[0x20];
    uint32_t world;                 /* 0x20 */
    uint32_t models;                /* 0x24 */
    int32_t unk28;                  /* 0x28 */
    uint8_t random1[0x0C];          /* 0x2C: embedded Random */
    uint8_t random2[0x0C];          /* 0x38: embedded Random */
    uint8_t fields44[0xE0 - 0x44];
    uint8_t paused;                 /* 0xE0 */
} GuestGame;
_Static_assert(offsetof(GuestGame, world) == 0x20, "GuestGame.world");
_Static_assert(offsetof(GuestGame, random1) == 0x2C, "GuestGame.random1");
_Static_assert(offsetof(GuestGame, random2) == 0x38, "GuestGame.random2");
_Static_assert(offsetof(GuestGame, paused) == 0xE0, "GuestGame.paused");

typedef struct GuestLevelFlow {
    uint8_t prefix0[0x60];
    uint8_t isComplete;             /* 0x60 */
    uint8_t isFailed;               /* 0x61 */
    uint8_t pad62[2];
    int32_t eDifficulty;            /* 0x64 */
    int32_t nTick;                  /* 0x68 */
} GuestLevelFlow;
_Static_assert(offsetof(GuestLevelFlow, isComplete) == 0x60, "GuestLevelFlow.isComplete");
_Static_assert(offsetof(GuestLevelFlow, isFailed) == 0x61, "GuestLevelFlow.isFailed");
_Static_assert(offsetof(GuestLevelFlow, eDifficulty) == 0x64, "GuestLevelFlow.eDifficulty");
_Static_assert(offsetof(GuestLevelFlow, nTick) == 0x68, "GuestLevelFlow.nTick");

typedef struct GuestLevel {
    uint8_t prefix0[0x28];
    int32_t tick;                   /* 0x28 */
} GuestLevel;
_Static_assert(offsetof(GuestLevel, tick) == 0x28, "GuestLevel.tick");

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
    uint8_t prefix0[0x2A1];
    uint8_t isAlarm;                /* 0x2A1 */
    uint8_t lastAlarm;              /* 0x2A2 */
    uint8_t pad2A3;
    int32_t nTriggerLastTick;       /* 0x2A4 */
    uint8_t registered;             /* 0x2A8 */
    uint8_t pad2A9[3];
    uint8_t triggerAndAlarm[0x350 - 0x2AC];
} GuestAlarmControl;
_Static_assert(sizeof(GuestAlarmControl) == 0x350, "GuestAlarmControl");
_Static_assert(offsetof(GuestAlarmControl, isAlarm) == 0x2A1, "GuestAlarmControl.isAlarm");
_Static_assert(offsetof(GuestAlarmControl, lastAlarm) == 0x2A2, "GuestAlarmControl.lastAlarm");
_Static_assert(offsetof(GuestAlarmControl, nTriggerLastTick) == 0x2A4, "GuestAlarmControl.nTriggerLastTick");

/* props/switch.c Switch guest layout (0x228). */
typedef struct GuestSwitch {
    uint8_t prefix0[0x1C0];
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
    uint8_t on[0x220 - 0x1D0];      /* VarString at 0x1D0 */
    uint8_t destroyable;            /* 0x220 */
    uint8_t tail[0x228 - 0x221];
} GuestSwitch;
_Static_assert(sizeof(GuestSwitch) == 0x228, "GuestSwitch");
_Static_assert(offsetof(GuestSwitch, isOn) == 0x1C0, "GuestSwitch.isOn");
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
    uint8_t fields98[0x2D8 - 0x98];
} GuestSiren;
_Static_assert(sizeof(GuestSiren) == 0x2D8, "GuestSiren");
_Static_assert(offsetof(GuestSiren, pos) == 0x20, "GuestSiren.pos");
_Static_assert(offsetof(GuestSiren, matrix) == 0x70, "GuestSiren.matrix");

/* graphnode/lightmap.c TerrainLightMap guest layout (US size 0x110). */
typedef struct GuestTerrainLightMap {
    uint8_t prefix0[0x68];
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

typedef struct GuestBinocularOverlay {
    GuestTask task;                 /* 0x00 */
    uint32_t text;                  /* 0x20 */
    uint32_t letters[4];            /* 0x24 */
    uint32_t unk34;                 /* 0x34 */
    uint8_t matrix[0x28];           /* 0x38 */
    GuestVec3d pos;                 /* 0x60 */
    uint8_t pad78[4];               /* 0x78: fov */
    uint32_t dir[3];                /* 0x7C: Vec3f bits */
    uint8_t tail[0x2E00 - 0x88];
} GuestBinocularOverlay;
_Static_assert(sizeof(GuestBinocularOverlay) == 0x2E00, "GuestBinocularOverlay");
_Static_assert(offsetof(GuestBinocularOverlay, text) == 0x20, "GuestBinocularOverlay.text");
_Static_assert(offsetof(GuestBinocularOverlay, letters) == 0x24, "GuestBinocularOverlay.letters");
_Static_assert(offsetof(GuestBinocularOverlay, unk34) == 0x34, "GuestBinocularOverlay.unk34");
_Static_assert(offsetof(GuestBinocularOverlay, matrix) == 0x38, "GuestBinocularOverlay.matrix");
_Static_assert(offsetof(GuestBinocularOverlay, pos) == 0x60, "GuestBinocularOverlay.pos");
_Static_assert(offsetof(GuestBinocularOverlay, dir) == 0x7C, "GuestBinocularOverlay.dir");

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
    uint8_t prefix0[0x238];
    uint8_t in_use;        /* 0x238 */
    uint8_t last_in_use;   /* 0x239 */
    uint8_t unk23A[2];     /* 0x23A */
    uint32_t use_tick;    /* 0x23C */
    uint8_t on;           /* 0x240 */
    uint8_t hacked;       /* 0x241 */
    uint8_t hacked_tick;  /* 0x242 */
    uint8_t unk243;       /* 0x243 */
    uint32_t hack_tick;   /* 0x244 */
} GuestTerminal;
_Static_assert(sizeof(GuestTerminal) == 0x248, "GuestTerminal");
_Static_assert(offsetof(GuestTerminal, in_use) == 0x238, "GuestTerminal.in_use");
_Static_assert(offsetof(GuestTerminal, last_in_use) == 0x239, "GuestTerminal.last_in_use");
_Static_assert(offsetof(GuestTerminal, use_tick) == 0x23C, "GuestTerminal.use_tick");
_Static_assert(offsetof(GuestTerminal, on) == 0x240, "GuestTerminal.on");
_Static_assert(offsetof(GuestTerminal, hacked) == 0x241, "GuestTerminal.hacked");
_Static_assert(offsetof(GuestTerminal, hacked_tick) == 0x242, "GuestTerminal.hacked_tick");
_Static_assert(offsetof(GuestTerminal, hack_tick) == 0x244, "GuestTerminal.hack_tick");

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
    uint8_t prefix0[0x30];
    uint32_t minX;                  /* 0x30: float bits */
    uint32_t minY;                  /* 0x34: float bits */
    uint32_t maxX;                  /* 0x38: float bits */
    uint32_t maxY;                  /* 0x3C: float bits */
} GuestScene;
_Static_assert(offsetof(GuestScene, minX) == 0x30, "GuestScene.minX");
_Static_assert(offsetof(GuestScene, maxY) == 0x3C, "GuestScene.maxY");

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
    uint8_t prefix0[0x98];
    uint32_t unusedMode;            /* 0x98 */
} GuestPolyList;
_Static_assert(offsetof(GuestPolyList, unusedMode) == 0x98, "GuestPolyList.unusedMode");

/* haze/hazetypes.h Camera guest layout (0x60). */
typedef struct GuestCamera {
    uint8_t axes[0x28];
    GuestVec3d pos;                 /* 0x28 */
    uint8_t fovAspectPriority[0x0C];/* 0x40 */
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
    uint8_t tail[0x58 - 0x20];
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
#define US_RENDER_MODES_BASE       0x00A950A0u
#define US_RENDER_METHODS_BASE     0x00A94A80u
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

/* DebugText text window; grid is the first field. */
typedef struct GuestTextWin {
    uint32_t grid;         /* 0x00: Grid* */
} GuestTextWin;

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

/* player profile table (US 0x00BC2388): flat array of 0x564-byte PlayerProfile
 * records; the signed active-profile index is the int32 at 0x00BC2384. The
 * host PlayerProfile type widens guest pointers, so records are an opaque
 * guest-stride byte view; only the key-count uint32 (profile offset 0x534;
 * profile[0] field VA 0x00BC28BC) is accessed by the recovered get/set pair. */
#define US_PROFILE_INDEX_ADDR       0x00BC2384u
#define US_PROFILE_TABLE_BASE       0x00BC2388u
#define US_PROFILE_STRIDE           0x564u
#define US_PROFILE_KEYCOUNT_OFFSET  0x534u

typedef struct GuestPlayerProfile {
    uint8_t pad_before_key_count[US_PROFILE_KEYCOUNT_OFFSET];
    uint32_t keyCount;
    uint8_t pad_after_key_count[US_PROFILE_STRIDE - US_PROFILE_KEYCOUNT_OFFSET - sizeof(uint32_t)];
} GuestPlayerProfile;
_Static_assert(sizeof(GuestPlayerProfile) == US_PROFILE_STRIDE, "GuestPlayerProfile");
_Static_assert(offsetof(GuestPlayerProfile, keyCount) == US_PROFILE_KEYCOUNT_OFFSET,
               "GuestPlayerProfile.keyCount");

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
    union { float radius; uint32_t radiusBits; };               /* 0xA0 */
    uint8_t unkA4[0x28];            /* 0xA4 */
    int32_t unkCC;                  /* 0xCC */
    uint8_t unkD0[8];               /* 0xD0 */
    uint8_t frozen;                 /* 0xD8 */
    uint8_t unkD9[7];               /* 0xD9 */
    GuestVec3d placePos;            /* 0xE0 */
    float yaw;                      /* 0xF8 */
    int32_t team;                   /* 0xFC */
    uint8_t modelName[0x10];        /* 0x100 */
    union { float prevInput[40]; uint32_t prevInputBits[40]; }; /* 0x110 */
    union { float input[40]; uint32_t inputBits[40]; };         /* 0x1B0 */
    uint8_t inputLocked;            /* 0x250 */
    uint8_t unk251[3];              /* 0x251 */
    GuestHumanDamage damage;        /* 0x254 */
    GuestHumanSM sm;                /* 0x2EC: body state machine */
    uint32_t animSlots;             /* 0x338: guest pointer (AnimSlot *) */
    uint8_t deadState;              /* 0x33C */
    uint8_t crouch;                 /* 0x33D */
    uint8_t unk33E[2];
    int32_t ammo[0x61];             /* 0x340 */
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
    union { float boneOffset[3]; uint32_t boneOffsetBits[3]; }; /* 0x514 */
    union { float delta[3]; uint32_t deltaBits[3]; };           /* 0x520 */
    uint8_t exactMotion;            /* 0x52C: reference label deltaScaled */
    uint8_t unk52D[3];
    float unk530;                   /* 0x530 */
    GuestHumanAnimEvent animEvent;  /* 0x534 */
    uint8_t unk550[0xFC];           /* 0x550 */
    uint8_t look;                   /* 0x64C */
    uint8_t unk64D[3];
    int32_t unk650[5];              /* 0x650 */
    union { float vel[3]; uint32_t velBits[3]; };               /* 0x664 */
    union { float push[3]; uint32_t pushBits[3]; };             /* 0x670 */
    union { float slide[3]; uint32_t slideBits[3]; };           /* 0x67C */
    union { float outVel[3]; uint32_t outVelBits[3]; };         /* 0x688 */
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


/* soldier/soldiertypes.h Soldier guest layout (0xD04): the human a soldier
 * command drives plus its model index and spawn state. The soldier types below
 * extend it; the layouts follow soldier/soldiertypes.h. */

#pragma pack(push, 4)
/* soldier/soldiertypes.h Soldier guest layout (0xD04): the human a soldier
 * command drives plus its model index and spawn state. Packed to 4 bytes like
 * the retail struct: the double fields below do not pad the tail to 8. */
typedef struct GuestSoldier {
    GuestHuman human;               /* 0x000 */
    int32_t model;                  /* 0xCF8 */
    int32_t idleAnim;               /* 0xCFC */
    uint8_t run;                    /* 0xD00 */
    uint8_t spawned;                /* 0xD01 */
    uint8_t unkD02[2];              /* 0xD02 */
} GuestSoldier;
_Static_assert(sizeof(GuestSoldier) == 0xD04, "GuestSoldier");
_Static_assert(offsetof(GuestSoldier, human) == 0x000, "GuestSoldier.human");
_Static_assert(offsetof(GuestSoldier, model) == 0xCF8, "GuestSoldier.model");
_Static_assert(offsetof(GuestSoldier, idleAnim) == 0xCFC, "GuestSoldier.idleAnim");
_Static_assert(offsetof(GuestSoldier, run) == 0xD00, "GuestSoldier.run");
_Static_assert(offsetof(GuestSoldier, spawned) == 0xD01, "GuestSoldier.spawned");

/* HumanSoldier and HumanSoldierPistol, 0xD50 bytes. */
typedef struct GuestHumanSoldier {
    GuestSoldier soldier;           /* 0x000 */
    float hitLimit;                 /* 0xD04 */
    float hitSum;                   /* 0xD08 */
    int32_t scriptAnim;             /* 0xD0C */
    int32_t useTarget;              /* 0xD10 */
    int32_t hitFrames;              /* 0xD14 */
    uint8_t thrown;                 /* 0xD18 */
    uint8_t meleeDone;              /* 0xD19 */
    uint8_t unkD1A[2];              /* 0xD1A */
    int32_t deathKind;              /* 0xD1C */
    double deathDir[3];             /* 0xD20 */
    double deathVel[3];             /* 0xD38 */
} GuestHumanSoldier;
_Static_assert(sizeof(GuestHumanSoldier) == 0xD50, "GuestHumanSoldier");
_Static_assert(offsetof(GuestHumanSoldier, hitLimit) == 0xD04, "GuestHumanSoldier.hitLimit");
_Static_assert(offsetof(GuestHumanSoldier, hitSum) == 0xD08, "GuestHumanSoldier.hitSum");
_Static_assert(offsetof(GuestHumanSoldier, scriptAnim) == 0xD0C, "GuestHumanSoldier.scriptAnim");
_Static_assert(offsetof(GuestHumanSoldier, useTarget) == 0xD10, "GuestHumanSoldier.useTarget");
_Static_assert(offsetof(GuestHumanSoldier, hitFrames) == 0xD14, "GuestHumanSoldier.hitFrames");
_Static_assert(offsetof(GuestHumanSoldier, thrown) == 0xD18, "GuestHumanSoldier.thrown");
_Static_assert(offsetof(GuestHumanSoldier, deathKind) == 0xD1C, "GuestHumanSoldier.deathKind");
_Static_assert(offsetof(GuestHumanSoldier, deathDir) == 0xD20, "GuestHumanSoldier.deathDir");
_Static_assert(offsetof(GuestHumanSoldier, deathVel) == 0xD38, "GuestHumanSoldier.deathVel");

/* HumanSoldierFemale, 0xD50 bytes. */
typedef struct GuestSoldierFemale {
    GuestSoldier soldier;           /* 0x000 */
    float hitLimit;                 /* 0xD04 */
    float hitSum;                   /* 0xD08 */
    int32_t scriptAnim;             /* 0xD0C */
    int32_t useTarget;              /* 0xD10 */
    uint8_t unkD14[4];              /* 0xD14 */
    int32_t deathKind;              /* 0xD18 */
    uint8_t unkD1C[4];              /* 0xD1C */
    double deathDir[3];             /* 0xD20 */
    double deathVel[3];             /* 0xD38 */
} GuestSoldierFemale;
_Static_assert(sizeof(GuestSoldierFemale) == 0xD50, "GuestSoldierFemale");
_Static_assert(offsetof(GuestSoldierFemale, hitLimit) == 0xD04, "GuestSoldierFemale.hitLimit");
_Static_assert(offsetof(GuestSoldierFemale, scriptAnim) == 0xD0C, "GuestSoldierFemale.scriptAnim");
_Static_assert(offsetof(GuestSoldierFemale, deathKind) == 0xD18, "GuestSoldierFemale.deathKind");
_Static_assert(offsetof(GuestSoldierFemale, deathDir) == 0xD20, "GuestSoldierFemale.deathDir");
_Static_assert(offsetof(GuestSoldierFemale, deathVel) == 0xD38, "GuestSoldierFemale.deathVel");
#pragma pack(pop)


/* graphtask/graphtasktypes.h Body guest layout (0x64): the rigid body of
 * vehicles and physics objects. Forces are collected by Body_AddForce and
 * applied by Body_Integrate. */
typedef struct GuestBody {
    float mass;                     /* 0x00 */
    float invMass;                  /* 0x04 */
    float speed;                    /* 0x08 */
    float invInertia[3];            /* 0x0C */
    float vel[3];                   /* 0x18 */
    float dir[3];                   /* 0x24 */
    float angMom[3];                /* 0x30 */
    float force[3];                 /* 0x3C */
    float angVel[3];                /* 0x48 */
    uint32_t forces;                /* 0x54: guest pointer (BodyForce *) */
    int32_t maxForces;              /* 0x58 */
    int32_t forceCount;             /* 0x5C */
    int32_t lastForceCount;         /* 0x60 */
} GuestBody;
_Static_assert(sizeof(GuestBody) == 0x64, "GuestBody");
_Static_assert(offsetof(GuestBody, mass) == 0x00, "GuestBody.mass");
_Static_assert(offsetof(GuestBody, invMass) == 0x04, "GuestBody.invMass");
_Static_assert(offsetof(GuestBody, speed) == 0x08, "GuestBody.speed");
_Static_assert(offsetof(GuestBody, invInertia) == 0x0C, "GuestBody.invInertia");
_Static_assert(offsetof(GuestBody, vel) == 0x18, "GuestBody.vel");
_Static_assert(offsetof(GuestBody, dir) == 0x24, "GuestBody.dir");
_Static_assert(offsetof(GuestBody, angMom) == 0x30, "GuestBody.angMom");
_Static_assert(offsetof(GuestBody, force) == 0x3C, "GuestBody.force");
_Static_assert(offsetof(GuestBody, angVel) == 0x48, "GuestBody.angVel");
_Static_assert(offsetof(GuestBody, forces) == 0x54, "GuestBody.forces");
_Static_assert(offsetof(GuestBody, maxForces) == 0x58, "GuestBody.maxForces");
_Static_assert(offsetof(GuestBody, forceCount) == 0x5C, "GuestBody.forceCount");
_Static_assert(offsetof(GuestBody, lastForceCount) == 0x60, "GuestBody.lastForceCount");

/* graphtask/graphtasktypes.h BodyForce guest layout (0x18). */
typedef struct GuestBodyForce {
    float force[3];                 /* 0x00 */
    float point[3];                 /* 0x0C */
} GuestBodyForce;
_Static_assert(sizeof(GuestBodyForce) == 0x18, "GuestBodyForce");
_Static_assert(offsetof(GuestBodyForce, point) == 0x0C, "GuestBodyForce.point");


/* task/types.h Node and List guest layouts: the intrusive list used by the AI. */
typedef struct GuestNode {
    uint32_t next;                  /* 0x00 */
    uint32_t prev;                  /* 0x04 */
} GuestNode;
_Static_assert(sizeof(GuestNode) == 0x08, "GuestNode");
typedef struct GuestList {
    uint32_t head;                  /* 0x00 */
    uint32_t tail;                  /* 0x04 */
    uint32_t tailpred;              /* 0x08 */
} GuestList;
_Static_assert(sizeof(GuestList) == 0x0C, "GuestList");

/* humanai/humanaitypes.h AIView (0xC0): what the AI sees with — position, eye,
 * body and view rotation, and the vision cone sizes. */
typedef struct GuestAIView {
    GuestVec3d pos;                 /* 0x00 */
    GuestVec3d eye;                 /* 0x18 */
    float body[10];                 /* 0x30 */
    float view[10];                 /* 0x58 */
    double alpha;                   /* 0x80 */
    double gamma;                   /* 0x88 */
    double length;                  /* 0x90 */
    double alarmLength;             /* 0x98 */
    double secAlpha;                /* 0xA0 */
    double secGamma;                /* 0xA8 */
    double secLength;               /* 0xB0 */
    double secAlarmLength;          /* 0xB8 */
} GuestAIView;
_Static_assert(sizeof(GuestAIView) == 0xC0, "GuestAIView");
_Static_assert(offsetof(GuestAIView, body) == 0x30, "GuestAIView.body");
_Static_assert(offsetof(GuestAIView, view) == 0x58, "GuestAIView.view");
_Static_assert(offsetof(GuestAIView, alpha) == 0x80, "GuestAIView.alpha");

/* humanai/humanaitypes.h AIMessage (0x1C): a noise, a shot or a call. */
typedef struct GuestAIMessage {
    int32_t type;                   /* 0x00 */
    int32_t team;                   /* 0x04 */
    uint32_t flags;                 /* 0x08 */
    float radius;                   /* 0x0C */
    uint32_t pos;                   /* 0x10: guest pointer (Vec3d *) */
    uint32_t from;                  /* 0x14: guest pointer (Task *) */
    uint32_t about;                 /* 0x18: guest pointer (Task *) */
} GuestAIMessage;
_Static_assert(sizeof(GuestAIMessage) == 0x1C, "GuestAIMessage");
_Static_assert(offsetof(GuestAIMessage, radius) == 0x0C, "GuestAIMessage.radius");
_Static_assert(offsetof(GuestAIMessage, about) == 0x18, "GuestAIMessage.about");

/* humanai/humanaitypes.h AIEvent (0x30): one pooled message for the AI. */
typedef struct GuestAIEvent {
    GuestNode node;                 /* 0x00 */
    int32_t type;                   /* 0x08 */
    int32_t team;                   /* 0x0C */
    GuestVec3d pos;                 /* 0x10 */
    uint32_t from;                  /* 0x28: guest pointer (Task **) */
    uint32_t about;                 /* 0x2C: guest pointer (Task **) */
} GuestAIEvent;
_Static_assert(sizeof(GuestAIEvent) == 0x30, "GuestAIEvent");
_Static_assert(offsetof(GuestAIEvent, type) == 0x08, "GuestAIEvent.type");
_Static_assert(offsetof(GuestAIEvent, pos) == 0x10, "GuestAIEvent.pos");

/* humanai/humanaitypes.h CombatData: the AIAction_Combat parameter block. */
typedef struct GuestCombatData {
    uint32_t events;                /* 0x00: guest pointer (List *) */
    int32_t unk04;                  /* 0x04 */
    double dist;                    /* 0x08 */
    int32_t unk10;                  /* 0x10 */
    int32_t timer;                  /* 0x14 */
    int32_t count;                  /* 0x18 */
    int32_t frame;                  /* 0x1C */
    uint8_t first;                  /* 0x20 */
    uint8_t spoke;                  /* 0x21 */
    uint8_t unk22[6];               /* 0x22 */
} GuestCombatData;
_Static_assert(sizeof(GuestCombatData) == 0x28, "GuestCombatData");
_Static_assert(offsetof(GuestCombatData, dist) == 0x08, "GuestCombatData.dist");
_Static_assert(offsetof(GuestCombatData, count) == 0x18, "GuestCombatData.count");
_Static_assert(offsetof(GuestCombatData, spoke) == 0x21, "GuestCombatData.spoke");

/* humanai/humanaitypes.h AIParam (0x30): a list node plus the combat block. */
typedef struct GuestAIParam {
    GuestNode node;                 /* 0x00 */
    GuestCombatData combat;         /* 0x08 */
} GuestAIParam;
_Static_assert(sizeof(GuestAIParam) == 0x30, "GuestAIParam");
_Static_assert(offsetof(GuestAIParam, combat) == 0x08, "GuestAIParam.combat");

/* humanai/humanaitypes.h AIAction (0x30): a queued action of a HumanAI. */
typedef struct GuestAIAction {
    GuestNode node;                 /* 0x00 */
    int32_t event;                  /* 0x08 */
    int32_t delay;                  /* 0x0C */
    uint32_t flags;                 /* 0x10 */
    uint32_t start;                 /* 0x14: start callback */
    uint32_t update;                /* 0x18: update callback */
    uint32_t resume;                /* 0x1C: resume callback */
    uint32_t end;                   /* 0x20: end callback */
    uint32_t step;                  /* 0x24: step callback */
    uint32_t param;                 /* 0x28: parameter block (AIParam *) */
    uint8_t used;                   /* 0x2C */
    uint8_t unk2D[3];               /* 0x2D */
} GuestAIAction;
_Static_assert(sizeof(GuestAIAction) == 0x30, "GuestAIAction");
_Static_assert(offsetof(GuestAIAction, start) == 0x14, "GuestAIAction.start");
_Static_assert(offsetof(GuestAIAction, resume) == 0x1C, "GuestAIAction.resume");
_Static_assert(offsetof(GuestAIAction, param) == 0x28, "GuestAIAction.param");

/* humanai/humanaitypes.h AISeen (0x30): a task the detection knows of. */
typedef struct GuestAISeen {
    GuestNode node;                 /* 0x00 */
    uint32_t ref;                   /* 0x08: guest pointer (Task **) */
    uint8_t unk0C[0x1C];            /* 0x0C */
    uint8_t unk28;                  /* 0x28 */
    uint8_t visible;                /* 0x29 */
    uint8_t valid;                  /* 0x2A */
    uint8_t unk2B[5];               /* 0x2B */
} GuestAISeen;
_Static_assert(sizeof(GuestAISeen) == 0x30, "GuestAISeen");

/* humanai/humanaitypes.h AIDetection (0x2430): the enemies and friends the
 * detection lists; the per-task state is the large tail. */
typedef struct GuestAIDetection {
    uint8_t unk0[0x18];             /* 0x00 */
    GuestList enemies;              /* 0x18: AISeen list */
    GuestList friends;              /* 0x24 */
    uint8_t unk30[0x2400];          /* 0x30 */
} GuestAIDetection;
_Static_assert(sizeof(GuestAIDetection) == 0x2430, "GuestAIDetection");

/* humanai/humanaitypes.h AIDetectView (0x78): the view handed to the
 * detection code each frame. */
typedef struct GuestAIDetectView {
    GuestVec3d eye;                 /* 0x00 */
    float body[10];                 /* 0x18 */
    double alpha;                   /* 0x40 */
    double gamma;                   /* 0x48 */
    double length;                  /* 0x50 */
    double secAlpha;                /* 0x58 */
    double secGamma;                /* 0x60 */
    double secLength;               /* 0x68 */
    uint8_t active;                 /* 0x70 */
    uint8_t unk71[7];               /* 0x71 */
} GuestAIDetectView;
_Static_assert(sizeof(GuestAIDetectView) == 0x78, "GuestAIDetectView");
_Static_assert(offsetof(GuestAIDetectView, body) == 0x18, "GuestAIDetectView.body");
_Static_assert(offsetof(GuestAIDetectView, alpha) == 0x40, "GuestAIDetectView.alpha");
_Static_assert(offsetof(GuestAIDetectView, active) == 0x70, "GuestAIDetectView.active");

/* humanai/humanaitypes.h AnimEntry (0x10). */
typedef struct GuestAnimEntry {
    int32_t anim;                   /* 0x00 */
    int32_t unk04;                  /* 0x04 */
    double weight;                  /* 0x08 */
} GuestAnimEntry;
_Static_assert(sizeof(GuestAnimEntry) == 0x10, "GuestAnimEntry");
_Static_assert(offsetof(GuestAnimEntry, weight) == 0x08, "GuestAnimEntry.weight");

/* patrol/patroltypes.h PatrolRoute (0x1C). */
typedef struct GuestPatrolRoute {
    uint32_t path;                  /* 0x00: guest pointer (PatrolPath *) */
    uint32_t cur;                   /* 0x04: guest pointer (PatrolCommand *) */
    uint32_t end;                   /* 0x08 */
    uint32_t move;                  /* 0x0C */
    uint32_t prevMove;              /* 0x10 */
    uint8_t crouch;                 /* 0x14 */
    uint8_t walk;                   /* 0x15 */
    uint8_t unk16[2];               /* 0x16 */
    int32_t timer;                  /* 0x18 */
} GuestPatrolRoute;
_Static_assert(sizeof(GuestPatrolRoute) == 0x1C, "GuestPatrolRoute");
_Static_assert(offsetof(GuestPatrolRoute, timer) == 0x18, "GuestPatrolRoute.timer");

/* humanai/humanaitypes.h HumanAI (0x3ED0): the brain of an enemy, child task
 * of its human. Offsets follow the retail layout; the anchors are dview
 * 0x3A30, deathAnim 0x3AD0, ctrl 0x3C74, aiType 0x3D38, node 0x3E2C and cover
 * 0x3EB0 (the stock pools place dview exactly there). */
typedef struct GuestHumanAI {
    GuestTask task;                 /* 0x000 */
    GuestAIView view;               /* 0x020 */
    GuestList moves;                /* 0x0E0 */
    int32_t unkEC;                  /* 0x0EC */
    GuestAIEvent eventPool[32];     /* 0x0F0 */
    GuestList events[24];           /* 0x6F0 */
    GuestList freeEvents;           /* 0x810 */
    int32_t eventOrder[24];         /* 0x81C */
    int32_t eventCounts[24];        /* 0x87C */
    int32_t eventOrderCount;        /* 0x8DC */
    int32_t eventCount;             /* 0x8E0 */
    uint8_t eventEnabled[24];       /* 0x8E4 */
    GuestList actions;              /* 0x8FC */
    GuestAIAction actionPool[32];   /* 0x908 */
    GuestAIParam paramPool[32];     /* 0xF08 */
    GuestList freeParams;           /* 0x1508 */
    int32_t routeCount;             /* 0x1514 */
    GuestPatrolRoute routes[8];     /* 0x1518 */
    GuestAIDetection detection;     /* 0x15F8 */
    uint8_t detectionActive;        /* 0x3A28 */
    uint8_t unk3A29[7];             /* 0x3A29 */
    GuestAIDetectView dview;        /* 0x3A30 */
    uint32_t target;                /* 0x3AA8: guest pointer (AITarget *) */
    uint32_t targetSeen;            /* 0x3AAC */
    uint32_t claim;                 /* 0x3AB0: guest pointer (Claim *) */
    uint32_t alarmClaim;            /* 0x3AB4: guest pointer (Claim *) */
    uint8_t symbolsAdded;           /* 0x3AB8 */
    uint8_t isDetection;            /* 0x3AB9 */
    uint8_t deadDone;               /* 0x3ABA */
    uint8_t alarmed;                /* 0x3ABB */
    uint8_t invulnerable;           /* 0x3ABC */
    uint8_t noInstantDeath;         /* 0x3ABD */
    uint8_t unk3ABE[2];             /* 0x3ABE */
    int32_t alarmTriggerId;         /* 0x3AC0 */
    int32_t alarmControlId;         /* 0x3AC4 */
    int32_t statGunId;              /* 0x3AC8 */
    int32_t alarmAccess;            /* 0x3ACC */
    int32_t deathAnim;              /* 0x3AD0 */
    int32_t scriptInts[5];          /* 0x3AD4 */
    double scriptReals[2];          /* 0x3AE8 */
    GuestAnimEntry anims[6];        /* 0x3AF8 */
    int32_t animBase;               /* 0x3B58 */
    int32_t animRandom;             /* 0x3B5C */
    int32_t animTimer;              /* 0x3B60 */
    int32_t animEnabled;            /* 0x3B64 */
    int32_t graphId;                /* 0x3B68 */
    uint32_t graph;                 /* 0x3B6C: guest pointer (Graph *) */
    uint8_t scriptPath[0x100];      /* 0x3B70 */
    uint32_t script;                /* 0x3C70: guest pointer */
    float ctrl[0x28];               /* 0x3C74 */
    uint8_t started;                /* 0x3D14 */
    uint8_t aiTypeExpr[0x23];       /* 0x3D15 */
    int32_t aiType;                 /* 0x3D38 */
    int32_t unk3D3C;                /* 0x3D3C */
    int32_t unk3D40;                /* 0x3D40 */
    int32_t unk3D44;                /* 0x3D44 */
    int32_t unk3D48;                /* 0x3D48 */
    int32_t maxBurst;               /* 0x3D4C */
    int32_t maxTurns;               /* 0x3D50 */
    float evadeChance;              /* 0x3D54 */
    float lieChance;                /* 0x3D58 */
    float unk3D5C;                  /* 0x3D5C */
    float rollChance;               /* 0x3D60 */
    float unk3D64;                  /* 0x3D64 */
    float errorNear;                /* 0x3D68 */
    float errorFar;                 /* 0x3D6C */
    float burstMin;                 /* 0x3D70 */
    float burstRandom;              /* 0x3D74 */
    float guardMin;                 /* 0x3D78 */
    float guardRandom;              /* 0x3D7C */
    float shotDelayMin;             /* 0x3D80 */
    float shotDelayRandom;          /* 0x3D84 */
    float grenadeChance;            /* 0x3D88 */
    float grenadeChance2;           /* 0x3D8C */
    float grenadeMin;               /* 0x3D90 */
    float grenadeMax;               /* 0x3D94 */
    float throwSpeedMin;            /* 0x3D98 */
    float throwSpeedRange;          /* 0x3D9C */
    float throwCountMin;            /* 0x3DA0 */
    float throwCountRange;          /* 0x3DA4 */
    float meleeChance;              /* 0x3DA8 */
    float meleeDamage;              /* 0x3DAC */
    double closeRange;              /* 0x3DB0 */
    double fallFlatRange;           /* 0x3DB8 */
    double coverRange;              /* 0x3DC0 */
    double aimSpeed;                /* 0x3DC8 */
    int32_t unk3DD0;                /* 0x3DD0 */
    int32_t unk3DD4;                /* 0x3DD4 */
    int32_t unk3DD8;                /* 0x3DD8 */
    int32_t unk3DDC;                /* 0x3DDC */
    int32_t unk3DE0;                /* 0x3DE0 */
    uint32_t seen;                  /* 0x3DE4: guest pointer (AISeen *) */
    int32_t followNode;             /* 0x3DE8 */
    int32_t targetNode;             /* 0x3DEC */
    uint8_t targetMoved;            /* 0x3DF0 */
    uint8_t reloadToggle;           /* 0x3DF1 */
    uint8_t unk3DF2[2];             /* 0x3DF2 */
    int32_t rollDir;                /* 0x3DF4 */
    int32_t nextEvade;              /* 0x3DF8 */
    uint8_t hasGun;                 /* 0x3DFC */
    uint8_t hasGrenade;             /* 0x3DFD */
    uint8_t unk3DFE[2];             /* 0x3DFE */
    int32_t gunId;                  /* 0x3E00 */
    int32_t grenadeId;              /* 0x3E04 */
    int32_t grenadeTime;            /* 0x3E08 */
    int32_t unk3E0C;                /* 0x3E0C */
    int32_t unk3E10;                /* 0x3E10 */
    uint8_t unk3E14[0x14];          /* 0x3E14 */
    int32_t unk3E28;                /* 0x3E28 */
    int32_t node;                   /* 0x3E2C */
    int32_t destNode;               /* 0x3E30 */
    uint8_t unk3E34[8];             /* 0x3E34 */
    int32_t unk3E3C;                /* 0x3E3C */
    int32_t unk3E40;                /* 0x3E40 */
    int32_t unk3E44;                /* 0x3E44 */
    uint8_t unk3E48;                /* 0x3E48 */
    uint8_t unk3E49;                /* 0x3E49 */
    uint8_t doorWait;               /* 0x3E4A */
    uint8_t unk3E4B;                /* 0x3E4B */
    uint32_t door;                  /* 0x3E4C: guest pointer (Task **) */
    int32_t unk3E50;                /* 0x3E50 */
    int32_t shotsLeft;              /* 0x3E54 */
    int32_t lastAmmo;               /* 0x3E58 */
    int32_t unk3E5C;                /* 0x3E5C */
    int32_t shotDelay;              /* 0x3E60 */
    int32_t unk3E64;                /* 0x3E64 */
    uint8_t unk3E68;                /* 0x3E68 */
    uint8_t unk3E69;                /* 0x3E69 */
    uint8_t unk3E6A;                /* 0x3E6A */
    uint8_t unk3E6B;                /* 0x3E6B */
    int32_t unk3E6C;                /* 0x3E6C */
    GuestVec3d aim;                 /* 0x3E70 */
    GuestVec3d aimTarget;           /* 0x3E88 */
    uint32_t grid;                  /* 0x3EA0: guest pointer (NodeGrid *) */
    int32_t gridX;                  /* 0x3EA4 */
    int32_t gridY;                  /* 0x3EA8 */
    uint8_t unk3EAC[4];             /* 0x3EAC */
    GuestVec3d cover;               /* 0x3EB0 */
    float maxAlpha;                 /* 0x3EC8 */
    float maxGamma;                 /* 0x3ECC */
} GuestHumanAI;
_Static_assert(sizeof(GuestHumanAI) == 0x3ED0, "GuestHumanAI");
_Static_assert(offsetof(GuestHumanAI, view) == 0x020, "GuestHumanAI.view");
_Static_assert(offsetof(GuestHumanAI, moves) == 0x0E0, "GuestHumanAI.moves");
_Static_assert(offsetof(GuestHumanAI, eventPool) == 0x0F0, "GuestHumanAI.eventPool");
_Static_assert(offsetof(GuestHumanAI, events) == 0x6F0, "GuestHumanAI.events");
_Static_assert(offsetof(GuestHumanAI, eventEnabled) == 0x8E4, "GuestHumanAI.eventEnabled");
_Static_assert(offsetof(GuestHumanAI, actionPool) == 0x908, "GuestHumanAI.actionPool");
_Static_assert(offsetof(GuestHumanAI, paramPool) == 0xF08, "GuestHumanAI.paramPool");
_Static_assert(offsetof(GuestHumanAI, routeCount) == 0x1514, "GuestHumanAI.routeCount");
_Static_assert(offsetof(GuestHumanAI, routes) == 0x1518, "GuestHumanAI.routes");
_Static_assert(offsetof(GuestHumanAI, detection) == 0x15F8, "GuestHumanAI.detection");
_Static_assert(offsetof(GuestHumanAI, dview) == 0x3A30, "GuestHumanAI.dview");
_Static_assert(offsetof(GuestHumanAI, target) == 0x3AA8, "GuestHumanAI.target");
_Static_assert(offsetof(GuestHumanAI, claim) == 0x3AB0, "GuestHumanAI.claim");
_Static_assert(offsetof(GuestHumanAI, alarmClaim) == 0x3AB4, "GuestHumanAI.alarmClaim");
_Static_assert(offsetof(GuestHumanAI, deathAnim) == 0x3AD0, "GuestHumanAI.deathAnim");
_Static_assert(offsetof(GuestHumanAI, anims) == 0x3AF8, "GuestHumanAI.anims");
_Static_assert(offsetof(GuestHumanAI, graph) == 0x3B6C, "GuestHumanAI.graph");
_Static_assert(offsetof(GuestHumanAI, ctrl) == 0x3C74, "GuestHumanAI.ctrl");
_Static_assert(offsetof(GuestHumanAI, aiType) == 0x3D38, "GuestHumanAI.aiType");
_Static_assert(offsetof(GuestHumanAI, node) == 0x3E2C, "GuestHumanAI.node");
_Static_assert(offsetof(GuestHumanAI, aim) == 0x3E70, "GuestHumanAI.aim");
_Static_assert(offsetof(GuestHumanAI, cover) == 0x3EB0, "GuestHumanAI.cover");
_Static_assert(offsetof(GuestHumanAI, maxGamma) == 0x3ECC, "GuestHumanAI.maxGamma");

#endif
