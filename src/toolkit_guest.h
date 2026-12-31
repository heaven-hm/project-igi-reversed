/* Reversed Mods - guest-memory accessors for the runtime toolkit.
 *
 * The toolkit, overlay and console live in runtime/ and must never touch the
 * guest image directly.  Every guest read or write they need goes through one
 * of these symbols in src/, which bounds-check against the mapped image and
 * own the recovered field offsets. */
#ifndef IGI_TOOLKIT_GUEST_H
#define IGI_TOOLKIT_GUEST_H

#include <stddef.h>
#include <stdint.h>

int Guest_MemoryAvailable(void);
int Guest_MemoryRangeValid(uint32_t address, uint32_t length);

int Guest_MemoryReadBytes(uint32_t address, void *out, uint32_t length);
int Guest_MemoryWriteBytes(uint32_t address, const void *in, uint32_t length);
int Guest_MemoryFill(uint32_t address, uint32_t length, uint8_t value);
int Guest_MemoryCopy(uint32_t destination, uint32_t source, uint32_t length);
int Guest_MemoryCopyString(uint32_t destination, uint32_t destination_size, uint32_t source);

int Guest_MemoryReadU8(uint32_t address, uint8_t *out);
int Guest_MemoryReadU16(uint32_t address, uint16_t *out);
int Guest_MemoryReadU32(uint32_t address, uint32_t *out);
int Guest_MemoryReadU64(uint32_t address, uint64_t *out);
int Guest_MemoryReadF32(uint32_t address, float *out);
int Guest_MemoryReadF64(uint32_t address, double *out);
int Guest_MemoryWriteU8(uint32_t address, uint8_t value);
int Guest_MemoryWriteU16(uint32_t address, uint16_t value);
int Guest_MemoryWriteU32(uint32_t address, uint32_t value);
int Guest_MemoryWriteU64(uint32_t address, uint64_t value);

int Guest_MemoryReadString(uint32_t address, char *out, size_t size);
int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text);

int Guest_HumanPosition(uint32_t human, double *x, double *y, double *z);
/* Experimental save/load: the position fields Human_GetEyePos reads, written
 * back in the game's 1/4096 fixed-point units. */
int Guest_HumanSetPosition(uint32_t human, double x, double y, double z);
/* The task's type id (the low 16 bits of the word at task+0x1c the engine
 * dispatches on). */
int Guest_TaskType(uint32_t task, uint16_t *type);

/* Experimental save/load: the Human view angles (human+0x4ec is the HumanView;
 * pitch at +0x120 and yaw at +0x12c, with the pitch input at +0x124 the view
 * update recomputes pitch from), the damage accumulator (+0x254) and its
 * scale (+0x258) that HumanPlayer_CheckDeath and Human_RenderHandler read, the
 * AmmoList at human+0x340 (count then 12-byte {id, count, limit} triples), the
 * three weapon handler slots at human+0x4c4 (weapon task -> +0x128 type, +
 * 0x144 loaded magazine), and the current mission id (global 0x00539560 that
 * Game_ParseLevelArg sets and LevelStart looks up). */
int Guest_HumanAngles(uint32_t human, float *pitch, float *yaw);
int Guest_HumanSetAngles(uint32_t human, float pitch, float yaw);
int Guest_HumanHealth(uint32_t human, float *damage, float *max_damage);
int Guest_HumanSetHealth(uint32_t human, float damage, float max_damage);
int Guest_HumanAmmoList(uint32_t human, int32_t *triples, int max_entries, int *count);
int Guest_HumanSetAmmoList(uint32_t human, const int32_t *triples, int count);
int Guest_HumanWeaponSlots(uint32_t human, int32_t *weapon_ids, int32_t *loaded, int max_slots);
int Guest_HumanInstallWeapon(uint32_t human, int slot, uint32_t weapon, int32_t loaded);
int Guest_MissionId(void);

/* Per-human state block for enemies (the same Human fields the player uses):
 * position +0x20..+0x30, damage/max +0x254/+0x258, state +0x2fc, dead state
 * +0x33c, crouch +0x33d, team +0xfc, facing yaw +0x50c and the dead flag
 * +0xcf5.  The facing yaw is restored through the recovered Human_SetYaw so
 * the rotation matrix and bone object follow the restored direction. */
typedef struct GuestHumanState {
    double x, y, z;
    float damage, max_damage;
    int32_t state, dead, dead_state, crouching, team;
    float yaw;
} GuestHumanState;

typedef struct GuestWeaponState {
    int32_t present;
    int32_t weapon_id;
    int32_t ammo_type;
    int32_t loaded;
    int32_t fire_timer;
    int32_t burst_count;
    int32_t fire_flag;
    float fire_anim;
} GuestWeaponState;

int Guest_HumanStateRead(uint32_t human, GuestHumanState *out);
int Guest_HumanStateWrite(uint32_t human, const GuestHumanState *in);
/* Clear the Human dead flag (+0xcf5) and dead-state byte (+0x33c), the same
 * two fields Human_Reset zeroes, so a restored player stands up alive. */
int Guest_HumanSetAlive(uint32_t human);
/* Put the Human AI state machine (human+0x2ec) on the saved state index and
 * its state-table enter handler, keeping the previous state.  Returns the
 * enter-handler address to call, or 0 when the table/entry is unavailable. */
uint32_t Guest_HumanStatePrepare(uint32_t human, int32_t state);
/* Drop queued scene/render-queue state before a level restart so a render node
 * from the old level cannot be dispatched after its primitive handler was
 * unregistered. */
void Guest_RenderQueueReset(void);
int Guest_HumanWeaponStateRead(uint32_t human, int slot, GuestWeaponState *out);
int Guest_HumanWeaponStateWrite(uint32_t human, int slot, const GuestWeaponState *in);

/* Mission objective table (the ComputerObjective task's six 0xCC-byte records:
 * name[32], ..., complete at +0xC4, failed at +0xC8).  The task pointer is the
 * global at 0x005BDC78 the recovered ComputerObjective_Run stores. */
#define GUEST_OBJECTIVE_MAX 6
typedef struct GuestObjectiveState {
    char name[32];
    int32_t complete;
    int32_t failed;
} GuestObjectiveState;

int Guest_ObjectiveCount(void);
int Guest_ObjectiveStateRead(int index, GuestObjectiveState *out);

/* Menu manager state and screen fields the bridge switches between pages. */
int Guest_MenuManagerScreenState(uint32_t manager, uint32_t *screen, uint32_t *state);
int Guest_MenuManagerSetScreenState(uint32_t manager, uint32_t screen, uint32_t state);

/* Game root, the game's own menu font names, and the config script path. */
uint32_t Guest_GameRoot(void);
const char *Guest_MenuFontName(int list_font);

/* Task name at the common Task header's +0x54 text slot. */
int Guest_TaskNameRead(uint32_t task, char *out, size_t size);
void Guest_ListBoxTarget(uint32_t list_box);
int Guest_TaskNameWrite(uint32_t task, const char *text);
int Guest_TaskNameClear(uint32_t task);

#endif
