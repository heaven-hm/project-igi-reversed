/* Reversed Mods - guest-memory accessors for the runtime toolkit. */
#include "toolkit_guest.h"

#include "core/core.h"
#include "menu/menu.h"
#include "globals.h"

#include <string.h>

#define GUEST_TOOLKIT_NULL_GUARD 0x00010000u

extern uint32_t g_guest_mem_size;

int Guest_MemoryAvailable(void)
{
    return g_mem != NULL;
}

int Guest_MemoryRangeValid(uint32_t address, uint32_t length)
{
    return g_mem && address >= GUEST_TOOLKIT_NULL_GUARD &&
           address <= g_guest_mem_size && length <= g_guest_mem_size - address;
}

int Guest_MemoryReadBytes(uint32_t address, void *out, uint32_t length)
{
    if (!out || !Guest_MemoryRangeValid(address, length))
        return 0;
    memcpy(out, g_mem + address, length);
    return 1;
}

int Guest_MemoryWriteBytes(uint32_t address, const void *in, uint32_t length)
{
    if (!in || !Guest_MemoryRangeValid(address, length))
        return 0;
    memcpy(g_mem + address, in, length);
    return 1;
}

int Guest_MemoryFill(uint32_t address, uint32_t length, uint8_t value)
{
    if (!Guest_MemoryRangeValid(address, length))
        return 0;
    memset(g_mem + address, value, length);
    return 1;
}

int Guest_MemoryCopy(uint32_t destination, uint32_t source, uint32_t length)
{
    if (!Guest_MemoryRangeValid(destination, length) ||
        !Guest_MemoryRangeValid(source, length))
        return 0;
    memmove(g_mem + destination, g_mem + source, length);
    return 1;
}

int Guest_MemoryCopyString(uint32_t destination, uint32_t destination_size, uint32_t source)
{
    if (!destination_size || !Guest_MemoryRangeValid(destination, destination_size) ||
        !Guest_MemoryRangeValid(source, 1u))
        return 0;
    char text[256];
    uint32_t used = 0;
    while (used + 1u < sizeof text && used + 1u < destination_size) {
        uint8_t character = g_mem[source + used];
        text[used++] = (char)character;
        if (character == '\0')
            break;
    }
    text[used] = '\0';
    memcpy(g_mem + destination, text, used + 1u);
    return 1;
}

int Guest_MemoryReadU8(uint32_t address, uint8_t *out)
{
    if (!out || !Guest_MemoryRangeValid(address, 1u))
        return 0;
    *out = g_mem[address];
    return 1;
}

int Guest_MemoryReadU16(uint32_t address, uint16_t *out)
{
    return Guest_MemoryReadBytes(address, out, 2u);
}

int Guest_MemoryReadU32(uint32_t address, uint32_t *out)
{
    return Guest_MemoryReadBytes(address, out, 4u);
}

int Guest_MemoryReadU64(uint32_t address, uint64_t *out)
{
    return Guest_MemoryReadBytes(address, out, 8u);
}

int Guest_MemoryReadF32(uint32_t address, float *out)
{
    return Guest_MemoryReadBytes(address, out, 4u);
}

int Guest_MemoryReadF64(uint32_t address, double *out)
{
    return Guest_MemoryReadBytes(address, out, 8u);
}

int Guest_MemoryWriteU8(uint32_t address, uint8_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 1u);
}

int Guest_MemoryWriteU16(uint32_t address, uint16_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 2u);
}

int Guest_MemoryWriteU32(uint32_t address, uint32_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 4u);
}

int Guest_MemoryWriteU64(uint32_t address, uint64_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 8u);
}

int Guest_MemoryReadString(uint32_t address, char *out, size_t size)
{
    if (!out || !size || !Guest_MemoryRangeValid(address, 1u))
        return 0;
    size_t used = 0;
    while (used + 1u < size && Guest_MemoryRangeValid(address + (uint32_t)used, 1u)) {
        char character = (char)g_mem[address + (uint32_t)used];
        out[used++] = character;
        if (character == '\0')
            return 1;
    }
    out[used < size ? used : size - 1u] = '\0';
    return 1;
}

int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text)
{
    if (!text || !size || !Guest_MemoryRangeValid(address, size))
        return 0;
    size_t length = strlen(text);
    if (length + 1u > size)
        length = size - 1u;
    memcpy(g_mem + address, text, length);
    g_mem[address + (uint32_t)length] = '\0';
    return 1;
}

int Guest_HumanPosition(uint32_t human, double *x, double *y, double *z)
{
    return Guest_MemoryReadF64(human + 0x20u, x) &&
           Guest_MemoryReadF64(human + 0x28u, y) &&
           Guest_MemoryReadF64(human + 0x30u, z);
}

int Guest_TaskType(uint32_t task, uint16_t *type)
{
    return Guest_MemoryReadU16(task + 0x1cu, type);
}

int Guest_HumanSetPosition(uint32_t human, double x, double y, double z)
{
    return Guest_MemoryWriteBytes(human + 0x20u, &x, 8u) &&
           Guest_MemoryWriteBytes(human + 0x28u, &y, 8u) &&
           Guest_MemoryWriteBytes(human + 0x30u, &z, 8u);
}

int Guest_HumanAngles(uint32_t human, float *pitch, float *yaw)
{
    uint32_t view = 0u;
    if (!Guest_MemoryReadU32(human + 0x4ecu, &view) || !view)
        return 0;
    return Guest_MemoryReadF32(view + 0x120u, pitch) &&
           Guest_MemoryReadF32(view + 0x12cu, yaw);
}

int Guest_HumanSetAngles(uint32_t human, float pitch, float yaw)
{
    uint32_t view = 0u;
    if (!Guest_MemoryReadU32(human + 0x4ecu, &view) || !view)
        return 0;
    /* The view update recomputes +0x120 from the pitch input at +0x124, so the
     * input carries the restored pitch; yaw is stored at +0x12c. */
    float zero = 0.0f;
    return Guest_MemoryWriteBytes(view + 0x120u, &pitch, 4u) &&
           Guest_MemoryWriteBytes(view + 0x124u, &pitch, 4u) &&
           Guest_MemoryWriteBytes(view + 0x128u, &zero, 4u) &&
           Guest_MemoryWriteBytes(view + 0x12cu, &yaw, 4u);
}

int Guest_HumanHealth(uint32_t human, float *damage, float *max_damage)
{
    return Guest_MemoryReadF32(human + 0x254u, damage) &&
           Guest_MemoryReadF32(human + 0x258u, max_damage);
}

int Guest_HumanSetHealth(uint32_t human, float damage, float max_damage)
{
    if (!Guest_MemoryWriteBytes(human + 0x254u, &damage, 4u))
        return 0;
    if (max_damage > 0.0f)
        return Guest_MemoryWriteBytes(human + 0x258u, &max_damage, 4u);
    return 1;
}

int Guest_HumanAmmoList(uint32_t human, int32_t *triples, int max_entries, int *count)
{
    uint32_t entries = 0u;
    if (!count || max_entries <= 0 || !Guest_MemoryReadU32(human + 0x340u, &entries))
        return 0;
    if (entries > (uint32_t)max_entries)
        entries = (uint32_t)max_entries;
    for (uint32_t index = 0; index < entries; index++) {
        if (!Guest_MemoryReadBytes(human + 0x344u + index * 12u, triples + index * 3, 12u))
            return 0;
    }
    *count = (int)entries;
    return 1;
}

int Guest_HumanSetAmmoList(uint32_t human, const int32_t *triples, int count)
{
    if (count < 0 || count > 32 || !triples)
        return 0;
    for (int index = 0; index < count; index++) {
        if (!Guest_MemoryWriteBytes(human + 0x344u + (uint32_t)index * 12u, triples + index * 3,
                                    12u))
            return 0;
    }
    return Guest_MemoryWriteU32(human + 0x340u, (uint32_t)count);
}

int Guest_HumanWeaponSlots(uint32_t human, int32_t *weapon_ids, int32_t *loaded, int max_slots)
{
    int count = 0;
    for (int slot = 0; slot < max_slots && slot < 3; slot++) {
        uint32_t weapon = 0u;
        weapon_ids[slot] = 0;
        loaded[slot] = 0;
        if (!Guest_MemoryReadU32(human + 0x4c4u + (uint32_t)slot * 4u, &weapon) || !weapon)
            continue;
        uint32_t type = 0u;
        int32_t weapon_id = 0;
        int32_t magazine = 0;
        if (Guest_MemoryReadU32(weapon + 0x128u, &type) && type &&
            Guest_MemoryReadU32(type, (uint32_t *)&weapon_id) &&
            Guest_MemoryReadU32(weapon + 0x144u, (uint32_t *)&magazine)) {
            weapon_ids[slot] = weapon_id;
            loaded[slot] = magazine;
            count++;
        }
    }
    return count;
}

int Guest_HumanInstallWeapon(uint32_t human, int slot, uint32_t weapon, int32_t loaded)
{
    if (slot < 0 || slot >= 3 || !weapon)
        return 0;
    if (loaded > 0 && !Guest_MemoryWriteU32(weapon + 0x144u, (uint32_t)loaded))
        return 0;
    return Guest_MemoryWriteU32(human + 0x4c4u + (uint32_t)slot * 4u, weapon);
}

int Guest_HumanStateRead(uint32_t human, GuestHumanState *out)
{
    uint8_t dead = 0, dead_state = 0, crouching = 0;
    int32_t state = 0, team = 0;
    if (!out || !Guest_HumanPosition(human, &out->x, &out->y, &out->z) ||
        !Guest_HumanHealth(human, &out->damage, &out->max_damage) ||
        !Guest_MemoryReadU32(human + 0x2fcu, (uint32_t *)&state) ||
        !Guest_MemoryReadU8(human + 0xcf5u, &dead) ||
        !Guest_MemoryReadU8(human + 0x33cu, &dead_state) ||
        !Guest_MemoryReadU8(human + 0x33du, &crouching) ||
        !Guest_MemoryReadU32(human + 0xfcu, (uint32_t *)&team) ||
        !Guest_MemoryReadF32(human + 0x50cu, &out->yaw))
        return 0;
    out->state = state;
    out->dead = dead;
    out->dead_state = dead_state;
    out->crouching = crouching;
    out->team = team;
    return 1;
}

int Guest_HumanStateWrite(uint32_t human, const GuestHumanState *in)
{
    if (!in || !Guest_HumanSetPosition(human, in->x, in->y, in->z) ||
        !Guest_HumanSetHealth(human, in->damage, in->max_damage))
        return 0;
    return Guest_MemoryWriteU32(human + 0x2fcu, (uint32_t)in->state) &&
           Guest_MemoryWriteU8(human + 0xcf5u, (uint8_t)in->dead) &&
           Guest_MemoryWriteU8(human + 0x33cu, (uint8_t)in->dead_state) &&
           Guest_MemoryWriteU8(human + 0x33du, (uint8_t)in->crouching) &&
           Guest_MemoryWriteU32(human + 0xfcu, (uint32_t)in->team);
}

int Guest_HumanSetAlive(uint32_t human)
{
    return Guest_MemoryWriteU8(human + 0xcf5u, 0u) &&
           Guest_MemoryWriteU8(human + 0x33cu, 0u);
}

void Guest_RenderQueueReset(void)
{
    /* Same empty-list state Scene_DrawAll leaves behind after a frame. */
    Guest_MemoryWriteU32(0x00684100u, 0x00684104u);
    Guest_MemoryWriteU32(0x00684108u, 0x00684100u);
    Guest_MemoryWriteU32(0x00684104u, 0u);
    uint32_t count = 0u, base = 0u;
    if (Guest_MemoryReadU32(0x00bcabe0u, &count) && count > 0u && count <= 64u &&
        Guest_MemoryReadU32(0x00bcabe4u, &base) && base) {
        for (uint32_t index = 0; index < count; index++)
            Guest_MemoryWriteU32(base + index * 0xcu, 0u);
    }
}

uint32_t Guest_HumanStatePrepare(uint32_t human, int32_t state)
{
    uint32_t table = 0u, enter = 0u, previous = 0u;
    if (!human || state < 0)
        return 0u;
    if (!Guest_MemoryReadU32(human + 0x2f0u, &table) || !table)
        return 0u;
    if (!Guest_MemoryReadU32(table + (uint32_t)state * 4u, &enter) || !enter)
        return 0u;
    if (!Guest_MemoryReadU32(human + 0x2fcu, &previous))
        return 0u;
    if (!Guest_MemoryWriteU32(human + 0x2f8u, previous) ||
        !Guest_MemoryWriteU32(human + 0x2fcu, (uint32_t)state) ||
        !Guest_MemoryWriteU32(human + 0x300u, enter))
        return 0u;
    return enter;
}

int Guest_HumanWeaponStateRead(uint32_t human, int slot, GuestWeaponState *out)
{
    if (!out)
        return 0;
    memset(out, 0, sizeof(*out));
    if (slot < 0 || slot >= 3)
        return 0;
    uint32_t weapon = 0u;
    if (!Guest_MemoryReadU32(human + 0x4c4u + (uint32_t)slot * 4u, &weapon) || !weapon)
        return 0;
    uint32_t type = 0u;
    int32_t weapon_id = 0, ammo_type = 0, loaded = 0, fire_timer = 0, burst = 0, fire_flag = 0;
    if (!Guest_MemoryReadU32(weapon + 0x128u, &type) || !type ||
        !Guest_MemoryReadU32(type, (uint32_t *)&weapon_id) ||
        !Guest_MemoryReadU32(weapon + 0x12cu, (uint32_t *)&ammo_type) ||
        !Guest_MemoryReadU32(weapon + 0x144u, (uint32_t *)&loaded) ||
        !Guest_MemoryReadU32(weapon + 0x13cu, (uint32_t *)&fire_timer) ||
        !Guest_MemoryReadU32(weapon + 0x140u, (uint32_t *)&burst))
        return 0;
    uint8_t flag = 0;
    if (!Guest_MemoryReadU8(weapon + 0x134u, &flag) ||
        !Guest_MemoryReadF32(weapon + 0x148u, &out->fire_anim))
        return 0;
    fire_flag = flag;
    out->present = 1;
    out->weapon_id = weapon_id;
    out->ammo_type = ammo_type;
    out->loaded = loaded;
    out->fire_timer = fire_timer;
    out->burst_count = burst;
    out->fire_flag = fire_flag;
    return 1;
}

int Guest_HumanWeaponStateWrite(uint32_t human, int slot, const GuestWeaponState *in)
{
    if (!in || slot < 0 || slot >= 3 || !in->present)
        return 0;
    uint32_t weapon = 0u;
    if (!Guest_MemoryReadU32(human + 0x4c4u + (uint32_t)slot * 4u, &weapon) || !weapon)
        return 0;
    return Guest_MemoryWriteU32(weapon + 0x144u, (uint32_t)in->loaded) &&
           Guest_MemoryWriteU32(weapon + 0x13cu, (uint32_t)in->fire_timer) &&
           Guest_MemoryWriteU32(weapon + 0x140u, (uint32_t)in->burst_count) &&
           Guest_MemoryWriteU8(weapon + 0x134u, (uint8_t)in->fire_flag) &&
           Guest_MemoryWriteBytes(weapon + 0x148u, &in->fire_anim, 4u);
}

int Guest_MissionId(void)
{
    return (int)globalData_00539560;
}

static uint32_t guest_objective_table(void)
{
    uint32_t base = 0u;
    if (!Guest_MemoryReadU32(0x005BDC78u, &base) || base == 0u)
        return 0u;
    return base;
}

int Guest_ObjectiveCount(void)
{
    return guest_objective_table() ? GUEST_OBJECTIVE_MAX : 0;
}

int Guest_ObjectiveStateRead(int index, GuestObjectiveState *out)
{
    if (!out || index < 0 || index >= GUEST_OBJECTIVE_MAX)
        return 0;
    uint32_t base = guest_objective_table();
    if (!base)
        return 0;
    uint32_t record = base + 0x70u + (uint32_t)index * 0xCCu;
    if (!Guest_MemoryReadBytes(record, out->name, sizeof(out->name)))
        return 0;
    out->name[sizeof(out->name) - 1] = '\0';
    return Guest_MemoryReadU32(record + 0xC4u, (uint32_t *)&out->complete) &&
           Guest_MemoryReadU32(record + 0xC8u, (uint32_t *)&out->failed);
}


int Guest_MenuManagerScreenState(uint32_t manager, uint32_t *screen, uint32_t *state)
{
    return Guest_MemoryReadU32(manager + 0x20u, screen) &&
           Guest_MemoryReadU32(manager + 0x28u, state);
}

int Guest_MenuManagerSetScreenState(uint32_t manager, uint32_t screen, uint32_t state)
{
    return Guest_MemoryWriteU32(manager + 0x20u, screen) &&
           Guest_MemoryWriteU32(manager + 0x28u, state);
}

uint32_t Guest_GameRoot(void)
{
    Game *game = Game_Get();
    if (!game)
        return 0u;
    uint32_t root = 0u;
    if (!Guest_MemoryReadU32(igi_guest_addr(game) + 0x44u, &root))
        return 0u;
    return root;
}

const char *Guest_MenuFontName(int list_font)
{
    return list_font ? string_font1_fnt_0053b574 : string_font3_fnt_0053b55c;
}

int Guest_TaskNameRead(uint32_t task, char *out, size_t size)
{
    return Guest_MemoryReadString(task + 0x54u, out, size);
}

void Guest_ListBoxTarget(uint32_t list_box)
{
    globalData_0057bbd8 = list_box;
}

int Guest_TaskNameWrite(uint32_t task, const char *text)
{
    return Guest_MemoryWriteString(task + 0x54u, 0x100u, text ? text : "");
}

int Guest_TaskNameClear(uint32_t task)
{
    return Guest_MemoryWriteU8(task + 0x54u, 0u);
}
