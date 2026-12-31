"""Reversed Mods - experimental save/load snapshot tests.

The save file carries the player position, view angles, health accumulator,
ammo pool, weapon slots, mission id, task map and vehicle/animcam state blocks.
The harness compiles the state and cheat modules with the real config parser,
seeds a fake player entity in guest memory behind the src accessors, and checks
the save file content, the restored fields, the weapon restore queue that the
active weapon-input body services, the mission-switch path, the StatusMessage
confirmations and the F5/F6 hotkey codes.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit_state.h"
#include "toolkit_cheats.h"
#include "toolkit_guest.h"
#include "human_weapon_state.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

int toolkit_enabled(void)
{
    return g_rt_config.toolkit_enabled;
}

static Ctx fake_context;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

static int player_available = 1;
static int fake_mission_id = 9;
static uint32_t fake_now = 1000u;
static int flow_request = -1;
static int task_deleted;
static int parse_level_calls;
static unsigned fake_loading_serial;

uint32_t win32_tick_count(void)
{
    return fake_now;
}

unsigned rt_loading_screen_serial(void)
{
    return fake_loading_serial;
}

int toolkit_console_request_restart(void)
{
    flow_request = 5;
    return 0;
}

static char last_status[128];

void toolkit_status_message(const char *text)
{
    snprintf(last_status, sizeof(last_status), "%s", text ? text : "");
}

static const struct { const char *name; uint32_t address; } symbols[] = {
    { "Game_GetPlayer", 0x00416A70u },
    { "Task_FindById", 0x004F1030u },
    { "Task_GetId", 0x004F1050u },
    { "TaskType_Find", 0x00401A70u },
    { "TaskType_IsA", 0x00401CF0u },
    { "Vehicle_SaveState", 0x004F46E0u },
    { "Vehicle_LoadState", 0x004F4780u },
    { "AnimCam_SaveState", 0x0052A1D0u },
    { "AnimCam_LoadState", 0x0052A1F0u },
    { "WeaponType_Find", 0x00413BD0u },
    { "Gun_New", 0x00477C50u },
    { "Game_ParseLevelArg", 0x00415B10u },
    { "Game_Get", 0x00416910u },
    { "Task_Delete", 0x004F1100u },
    { "Flow_SetRequest", 0x004028A0u },
    { "Human_SetYaw", 0x00463220u },
    { "Vehicle_GetSaveEvent", 0x004F4120u },
    { "Vehicle_GetLoadEvent", 0x004F4130u },
};

uint32_t src_symbol_address(const char *name)
{
    for (unsigned index = 0; name && index < sizeof(symbols) / sizeof(symbols[0]); index++)
        if (strcmp(symbols[index].name, name) == 0)
            return symbols[index].address;
    return 0u;
}

#define FAKE_PLAYER 0x00100000u
#define FAKE_VEHICLE 0x00120000u
#define FAKE_VIEW 0x00110000u
#define FAKE_VEHICLE_TYPE 5u
#define FAKE_VEHICLE_TASK_ID 7
#define FAKE_ENEMY 0x00170000u
#define FAKE_ENEMY_TYPE 11u
#define FAKE_ENEMY_TASK_ID 8
#define FAKE_ENEMY_STATE_TABLE 0x001A0000u
#define FAKE_ENEMY_STATE_ENTER 0x001B0000u
#define FAKE_HUMAN_TYPE 9u
#define FAKE_PLAYER_TYPE 10u
#define FAKE_GAME 0x00150000u

static uint32_t heap_top = 0x00200000u;
static int vehicle_load_calls;
static uint8_t vehicle_load_state[0x78];
static int status_messages;
static int yaw_set_calls;

uint32_t scratch_strdup_permanent(const char *text)
{
    size_t length = strlen(text) + 1;
    uint32_t address = heap_alloc((uint32_t)length);
    memcpy(g_mem + address, text, length);
    return address;
}

uint32_t heap_alloc(uint32_t size)
{
    uint32_t address = heap_top;
    heap_top = (heap_top + size + 15u) & ~15u;
    return address;
}

void heap_free(uint32_t pointer)
{
    (void)pointer;
}

int Guest_MemoryAvailable(void)
{
    return 1;
}

int Guest_MemoryReadString(uint32_t address, char *out, size_t size)
{
    if (!out || size == 0u || address >= g_guest_mem_size)
        return 0;
    size_t used = 0;
    while (used + 1u < size && address + used < g_guest_mem_size) {
        out[used] = (char)g_mem[address + used];
        if (out[used] == '\0')
            break;
        used++;
    }
    out[used] = '\0';
    return 1;
}

int Guest_MemoryReadBytes(uint32_t address, void *out, uint32_t length)
{
    if (!out || address + length > g_guest_mem_size)
        return 0;
    memcpy(out, g_mem + address, length);
    return 1;
}

int Guest_MemoryWriteBytes(uint32_t address, const void *in, uint32_t length)
{
    if (!in || address + length > g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, in, length);
    return 1;
}

int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text)
{
    if (!text || !size || address + size > g_guest_mem_size)
        return 0;
    size_t length = strlen(text);
    if (length + 1u > size)
        length = size - 1u;
    memcpy(g_mem + address, text, length);
    g_mem[address + length] = '\0';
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

int Guest_MemoryReadF64(uint32_t address, double *out)
{
    return Guest_MemoryReadBytes(address, out, 8u);
}

int Guest_MemoryWriteU32(uint32_t address, uint32_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 4u);
}

int Guest_MemoryWriteU8(uint32_t address, uint8_t value)
{
    return Guest_MemoryWriteBytes(address, &value, 1u);
}

int Guest_MemoryFill(uint32_t address, uint32_t length, uint8_t value)
{
    if (address + length > g_guest_mem_size)
        return 0;
    memset(g_mem + address, value, length);
    return 1;
}

int Guest_TaskType(uint32_t task, uint16_t *type)
{
    if (task == FAKE_VEHICLE) {
        *type = FAKE_VEHICLE_TYPE;
        return 1;
    }
    if (task == FAKE_ENEMY) {
        *type = FAKE_ENEMY_TYPE;
        return 1;
    }
    return 0;
}

int Guest_HumanPosition(uint32_t human, double *x, double *y, double *z)
{
    return Guest_MemoryReadBytes(human + 0x20u, x, 8u) &&
           Guest_MemoryReadBytes(human + 0x28u, y, 8u) &&
           Guest_MemoryReadBytes(human + 0x30u, z, 8u);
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
    return Guest_MemoryReadBytes(view + 0x120u, pitch, 4u) &&
           Guest_MemoryReadBytes(view + 0x12cu, yaw, 4u);
}

int Guest_HumanSetAngles(uint32_t human, float pitch, float yaw)
{
    uint32_t view = 0u;
    float zero = 0.0f;
    if (!Guest_MemoryReadU32(human + 0x4ecu, &view) || !view)
        return 0;
    return Guest_MemoryWriteBytes(view + 0x120u, &pitch, 4u) &&
           Guest_MemoryWriteBytes(view + 0x124u, &pitch, 4u) &&
           Guest_MemoryWriteBytes(view + 0x128u, &zero, 4u) &&
           Guest_MemoryWriteBytes(view + 0x12cu, &yaw, 4u);
}

int Guest_HumanHealth(uint32_t human, float *damage, float *max_damage)
{
    return Guest_MemoryReadBytes(human + 0x254u, damage, 4u) &&
           Guest_MemoryReadBytes(human + 0x258u, max_damage, 4u);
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
    if (loaded > 0) {
        uint32_t magazine = (uint32_t)loaded;
        memcpy(g_mem + weapon + 0x144u, &magazine, 4u);
    }
    return Guest_MemoryWriteU32(human + 0x4c4u + (uint32_t)slot * 4u, weapon);
}

int Guest_HumanStateRead(uint32_t human, GuestHumanState *out)
{
    uint8_t dead = 0, dead_state = 0, crouching = 0;
    int32_t state = 0, team = 0;
    if (!out || !Guest_HumanPosition(human, &out->x, &out->y, &out->z) ||
        !Guest_HumanHealth(human, &out->damage, &out->max_damage) ||
        !Guest_MemoryReadU32(human + 0x2fcu, (uint32_t *)&state) ||
        !Guest_MemoryReadBytes(human + 0xcf5u, &dead, 1u) ||
        !Guest_MemoryReadBytes(human + 0x33cu, &dead_state, 1u) ||
        !Guest_MemoryReadBytes(human + 0x33du, &crouching, 1u) ||
        !Guest_MemoryReadU32(human + 0xfcu, (uint32_t *)&team) ||
        !Guest_MemoryReadBytes(human + 0x50cu, &out->yaw, 4u))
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
           Guest_MemoryWriteBytes(human + 0xcf5u, &(uint8_t){ (uint8_t)in->dead }, 1u) &&
           Guest_MemoryWriteBytes(human + 0x33cu, &(uint8_t){ (uint8_t)in->dead_state }, 1u) &&
           Guest_MemoryWriteBytes(human + 0x33du, &(uint8_t){ (uint8_t)in->crouching }, 1u) &&
           Guest_MemoryWriteU32(human + 0xfcu, (uint32_t)in->team);
}

int Guest_HumanSetAlive(uint32_t human)
{
    uint8_t alive = 0;
    return Guest_MemoryWriteBytes(human + 0xcf5u, &alive, 1u) &&
           Guest_MemoryWriteBytes(human + 0x33cu, &alive, 1u);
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
    if (!Guest_MemoryReadBytes(weapon + 0x134u, &flag, 1u) ||
        !Guest_MemoryReadBytes(weapon + 0x148u, &out->fire_anim, 4u))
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
           Guest_MemoryWriteBytes(weapon + 0x134u, &(uint8_t){ (uint8_t)in->fire_flag }, 1u) &&
           Guest_MemoryWriteBytes(weapon + 0x148u, &in->fire_anim, 4u);
}

int Guest_MissionId(void)
{
    return fake_mission_id;
}

static uint32_t objective_base;
static int state_enter_calls;

int Guest_ObjectiveCount(void)
{
    return objective_base ? 6 : 0;
}

int Guest_ObjectiveStateRead(int index, GuestObjectiveState *out)
{
    if (!out || index < 0 || index >= 6 || !objective_base)
        return 0;
    uint32_t record = objective_base + 0x70u + (uint32_t)index * 0xCCu;
    memcpy(out->name, g_mem + record, 32u);
    out->name[31] = '\0';
    memcpy(&out->complete, g_mem + record + 0xC4u, 4u);
    memcpy(&out->failed, g_mem + record + 0xC8u, 4u);
    return 1;
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context;
    if (address == 0x00416A70u)
        return player_available ? FAKE_PLAYER : 0u;
    if (address == 0x00401A70u) {
        const char *name = (const char *)(g_mem + arguments[0]);
        if (strcmp(name, "Vehicle") == 0)
            return FAKE_VEHICLE_TYPE;
        if (strcmp(name, "Human") == 0)
            return FAKE_HUMAN_TYPE;
        if (strcmp(name, "HumanPlayer") == 0)
            return FAKE_PLAYER_TYPE;
        return 0u;
    }
    if (address == 0x00401CF0u) {
        if (argument_count < 2)
            return 0u;
        uint32_t child = arguments[0], parent = arguments[1];
        if (child == parent)
            return 1u;
        if (child == FAKE_ENEMY_TYPE && parent == FAKE_HUMAN_TYPE)
            return 1u;
        return 0u;
    }
    if (address == 0x004F1030u) {
        if (argument_count < 1)
            return 0u;
        if (arguments[0] == (uint32_t)FAKE_VEHICLE_TASK_ID)
            return FAKE_VEHICLE;
        if (arguments[0] == (uint32_t)FAKE_ENEMY_TASK_ID)
            return FAKE_ENEMY;
        return 0u;
    }
    if (address == 0x004F1050u) {
        if (arguments[0] == FAKE_ENEMY)
            return (uint32_t)FAKE_ENEMY_TASK_ID;
        return (uint32_t)FAKE_VEHICLE_TASK_ID;
    }
    if (address == 0x004F46E0u) {
        uint32_t message = arguments[1];
        uint32_t primary = 0u;
        memcpy(&primary, g_mem + message, 4u);
        if (primary) {
            for (uint32_t index = 0; index < 0x78u; index++)
                g_mem[primary + index] = (uint8_t)(index ^ 0x5A);
        }
        return 0u;
    }
    if (address == 0x004F4780u) {
        uint32_t message = arguments[1];
        uint32_t primary = 0u;
        memcpy(&primary, g_mem + message, 4u);
        if (primary) {
            memcpy(vehicle_load_state, g_mem + primary, sizeof(vehicle_load_state));
            vehicle_load_calls++;
        }
        return 0u;
    }
    if (address == 0x0052A1D0u || address == 0x0052A1F0u)
        return 0u;
    if (address == 0x00413BD0u)
        return arguments[0] > 0 ? 0x00141000u : 0u;
    if (address == 0x00477C50u) {
        uint32_t type_address = 0x00141000u;
        uint32_t weapon_id = arguments[2];
        int32_t ammo_type = 7;
        memcpy(g_mem + 0x00160000u + 0x128u, &type_address, 4u);
        memcpy(g_mem + 0x00160000u + 0x12cu, &ammo_type, 4u);
        memcpy(g_mem + type_address, &weapon_id, 4u);
        return 0x00160000u;
    }
    if (address == 0x00415B10u) {
        parse_level_calls++;
        fake_mission_id = (int)strtol((const char *)(g_mem + arguments[0]), NULL, 10);
        return 0u;
    }
    if (address == 0x00416910u)
        return FAKE_GAME;
    if (address == 0x004F1100u) {
        task_deleted = 1;
        return 0u;
    }
    if (address == 0x004028A0u) {
        flow_request = (int)arguments[0];
        return 0u;
    }
    if (address == 0x00463220u) {
        uint32_t yaw_bits = arguments[1];
        memcpy(g_mem + arguments[0] + 0x50cu, &yaw_bits, 4u);
        memcpy(g_mem + arguments[0] + 0x508u, &yaw_bits, 4u);
        yaw_set_calls++;
        return 0u;
    }
    if (address == 0x004F4120u)
        return 7u;
    if (address == 0x004F4130u)
        return 8u;
    if (address >= FAKE_ENEMY_STATE_ENTER && address < FAKE_ENEMY_STATE_ENTER + 40u) {
        state_enter_calls++;
        return 0u;
    }
    return 0u;
}

uint32_t Human_GetState(void *human)
{
    (void)human;
    return 0x00000003u;
}

uint32_t Human_IsDead(void *human)
{
    if (!human)
        return 0u;
    uint8_t dead = 0;
    if (!Guest_MemoryReadBytes((uint32_t)(uintptr_t)human + 0xcf5u, &dead, 1u))
        return 0u;
    return dead ? 1u : 0u;
}

uint32_t Human_IsCrouching(void *human)
{
    (void)human;
    return 1u;
}

static uint32_t weapon_machine_word(int offset)
{
    uint32_t value = 0u;
    memcpy(&value, g_mem + FAKE_PLAYER + (uint32_t)offset, 4u);
    return value;
}

static void set_weapon_machine_word(int offset, uint32_t value)
{
    memcpy(g_mem + FAKE_PLAYER + (uint32_t)offset, &value, 4u);
}

int Human_GetWeaponState(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return (int)weapon_machine_word(0xD08);
}

int Human_SetWeaponState(HumanPlayer *humanPlayer, int state)
{
    (void)humanPlayer;
    if (state < 0 || state >= 13)
        return 0;
    set_weapon_machine_word(0xD04, weapon_machine_word(0xD08));
    set_weapon_machine_word(0xD08, (uint32_t)state);
    return 1;
}

uint32_t Human_GetWeaponInput(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return weapon_machine_word(0xD00);
}

int Human_SetWeaponInput(HumanPlayer *humanPlayer, uint32_t input)
{
    (void)humanPlayer;
    set_weapon_machine_word(0xD00, input);
    return 1;
}

int Human_GetWeaponTimer(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return (int)weapon_machine_word(0xD60);
}

int Human_SetWeaponTimer(HumanPlayer *humanPlayer, int frames)
{
    (void)humanPlayer;
    if (frames < 0)
        return 0;
    set_weapon_machine_word(0xD60, (uint32_t)frames);
    return 1;
}

int Human_GetWeaponTimerFrame(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return (int)weapon_machine_word(0xD64);
}

int Human_SetWeaponTimerFrame(HumanPlayer *humanPlayer, int frame)
{
    (void)humanPlayer;
    if (frame < 0)
        return 0;
    set_weapon_machine_word(0xD64, (uint32_t)frame);
    return 1;
}

int Human_GetWeaponAnimFrame(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return (int)weapon_machine_word(0xD58);
}

int Human_SetWeaponAnimFrame(HumanPlayer *humanPlayer, int frame)
{
    (void)humanPlayer;
    if (frame < 0)
        return 0;
    set_weapon_machine_word(0xD58, (uint32_t)frame);
    return 1;
}

int Human_GetWeaponAnimRequest(const HumanPlayer *humanPlayer)
{
    (void)humanPlayer;
    return (int)weapon_machine_word(0xD5C);
}

int Human_SetWeaponAnimRequest(HumanPlayer *humanPlayer, int request)
{
    (void)humanPlayer;
    if (request < 0)
        return 0;
    set_weapon_machine_word(0xD5C, (uint32_t)request);
    return 1;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static void set_player_position(double x, double y, double z)
{
    memcpy(g_mem + FAKE_PLAYER + 0x20u, &x, 8u);
    memcpy(g_mem + FAKE_PLAYER + 0x28u, &y, 8u);
    memcpy(g_mem + FAKE_PLAYER + 0x30u, &z, 8u);
}

static void set_player_health(float damage, float max_damage)
{
    memcpy(g_mem + FAKE_PLAYER + 0x254u, &damage, 4u);
    memcpy(g_mem + FAKE_PLAYER + 0x258u, &max_damage, 4u);
}

static void set_player_angles(float pitch, float yaw)
{
    memcpy(g_mem + FAKE_VIEW + 0x120u, &pitch, 4u);
    memcpy(g_mem + FAKE_VIEW + 0x12cu, &yaw, 4u);
}

static void set_player_ammo(int count, int id, int amount, int limit)
{
    uint32_t list = FAKE_PLAYER + 0x340u;
    uint32_t entry_count = (uint32_t)count;
    memcpy(g_mem + list, &entry_count, 4u);
    if (count > 0) {
        int32_t triple[3] = { id, amount, limit };
        memcpy(g_mem + list + 4u, triple, 12u);
    }
}

static void set_enemy_weapon(int slot, int weapon_id, int loaded, int fire_timer)
{
    uint32_t weapon_address = 0x00190000u + (uint32_t)slot * 0x100u;
    uint32_t type_address = 0x00191000u;
    uint32_t type_id = (uint32_t)weapon_id;
    uint32_t magazine = (uint32_t)loaded;
    int32_t ammo_type = 7;
    int32_t timer = fire_timer;
    int32_t burst = 1;
    uint8_t fire_flag = 1;
    float fire_anim = 0.25f;
    memcpy(g_mem + type_address, &type_id, 4u);
    memcpy(g_mem + weapon_address + 0x128u, &type_address, 4u);
    memcpy(g_mem + weapon_address + 0x144u, &magazine, 4u);
    memcpy(g_mem + weapon_address + 0x12cu, &ammo_type, 4u);
    memcpy(g_mem + weapon_address + 0x13cu, &timer, 4u);
    memcpy(g_mem + weapon_address + 0x140u, &burst, 4u);
    memcpy(g_mem + weapon_address + 0x134u, &fire_flag, 1u);
    memcpy(g_mem + weapon_address + 0x148u, &fire_anim, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0x4c4u + (uint32_t)slot * 4u, &weapon_address, 4u);
}

static void set_enemy_ammo(int count, int id, int amount, int limit)
{
    uint32_t list = FAKE_ENEMY + 0x340u;
    uint32_t entry_count = (uint32_t)count;
    memcpy(g_mem + list, &entry_count, 4u);
    if (count > 0) {
        int32_t triple[3] = { id, amount, limit };
        memcpy(g_mem + list + 4u, triple, 12u);
    }
}

static void seed_enemy_state_table(void)
{
    for (int index = 0; index < 40; index++) {
        uint32_t entry = FAKE_ENEMY_STATE_ENTER + (uint32_t)index;
        memcpy(g_mem + FAKE_ENEMY_STATE_TABLE + (uint32_t)index * 4u, &entry, 4u);
    }
    uint32_t table = FAKE_ENEMY_STATE_TABLE;
    memcpy(g_mem + FAKE_ENEMY + 0x2f0u, &table, 4u);
}

static void set_enemy_state(void)
{
    seed_enemy_state_table();
    double x = 100.0, y = 200.0, z = 300.0;
    float damage = 0.75f, max_damage = 1.0f;
    float facing = 1.25f;
    int32_t state = 3, team = 2;
    uint8_t dead = 0, dead_state = 1, crouching = 0;
    memcpy(g_mem + FAKE_ENEMY + 0x20u, &x, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x28u, &y, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x30u, &z, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x254u, &damage, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0x258u, &max_damage, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0x2fcu, &state, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0xfcu, &team, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0xcf5u, &dead, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x33cu, &dead_state, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x33du, &crouching, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x50cu, &facing, 4u);
    set_enemy_ammo(1, 2, 30, 90);
    set_enemy_weapon(0, 6, 24, 9);
}

static void set_enemy_changed(void)
{
    double x = 1.0, y = 2.0, z = 3.0;
    float damage = 0.0f, max_damage = 1.0f;
    float facing = 2.5f;
    int32_t state = 9, team = 5;
    uint8_t dead = 0, dead_state = 0, crouching = 1;
    memcpy(g_mem + FAKE_ENEMY + 0x20u, &x, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x28u, &y, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x30u, &z, 8u);
    memcpy(g_mem + FAKE_ENEMY + 0x254u, &damage, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0x258u, &max_damage, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0x2fcu, &state, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0xfcu, &team, 4u);
    memcpy(g_mem + FAKE_ENEMY + 0xcf5u, &dead, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x33cu, &dead_state, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x33du, &crouching, 1u);
    memcpy(g_mem + FAKE_ENEMY + 0x50cu, &facing, 4u);
    set_enemy_ammo(1, 2, 5, 90);
    set_enemy_weapon(0, 6, 3, 0);
}

static void set_player_weapon_machine(int state, uint32_t input, int timer, int timer_frame,
                                      int anim_frame, int anim_request)
{
    set_weapon_machine_word(0xD00, input);
    set_weapon_machine_word(0xD08, (uint32_t)state);
    set_weapon_machine_word(0xD58, (uint32_t)anim_frame);
    set_weapon_machine_word(0xD5C, (uint32_t)anim_request);
    set_weapon_machine_word(0xD60, (uint32_t)timer);
    set_weapon_machine_word(0xD64, (uint32_t)timer_frame);
}

static void set_player_weapon(int slot, int weapon_id, int loaded)
{
    uint32_t weapon = 0u;
    if (weapon_id <= 0) {
        memcpy(g_mem + FAKE_PLAYER + 0x4c4u + (uint32_t)slot * 4u, &weapon, 4u);
        return;
    }
    uint32_t weapon_address = 0x00130000u + (uint32_t)slot * 0x100u;
    uint32_t type_address = 0x00140000u;
    uint32_t type_id = (uint32_t)weapon_id;
    uint32_t magazine = (uint32_t)loaded;
    int32_t ammo_type = 7, fire_timer = 12, burst = 2;
    uint8_t fire_flag = 1;
    float fire_anim = 0.5f;
    memcpy(g_mem + type_address, &type_id, 4u);
    memcpy(g_mem + weapon_address + 0x128u, &type_address, 4u);
    memcpy(g_mem + weapon_address + 0x144u, &magazine, 4u);
    memcpy(g_mem + weapon_address + 0x12cu, &ammo_type, 4u);
    memcpy(g_mem + weapon_address + 0x13cu, &fire_timer, 4u);
    memcpy(g_mem + weapon_address + 0x140u, &burst, 4u);
    memcpy(g_mem + weapon_address + 0x134u, &fire_flag, 1u);
    memcpy(g_mem + weapon_address + 0x148u, &fire_anim, 4u);
    memcpy(g_mem + FAKE_PLAYER + 0x4c4u + (uint32_t)slot * 4u, &weapon_address, 4u);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    g_guest_mem_size = 0x01000000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    snprintf(g_rt_config.toolkit_state_file, sizeof(g_rt_config.toolkit_state_file), "%s", argv[1]);
    memcpy(g_mem + FAKE_PLAYER + 0x4ecu, &(uint32_t){ FAKE_VIEW }, 4u);
    objective_base = 0x00300000u;
    uint32_t objective_record = objective_base + 0x70u;
    snprintf((char *)(g_mem + objective_record), 32u, "%s", "Objective Zero");
    int32_t objective_complete = 1, objective_failed = 0;
    memcpy(g_mem + objective_record + 0xC4u, &objective_complete, 4u);
    memcpy(g_mem + objective_record + 0xC8u, &objective_failed, 4u);
    uint32_t vehicle_save_handler = 0x004F46E0u;
    uint32_t vehicle_load_handler = 0x004F4780u;
    memcpy(g_mem + 0x00A96AE0u + (7u * 0x180u + FAKE_VEHICLE_TYPE) * 4u,
           &vehicle_save_handler, 4u);
    memcpy(g_mem + 0x00A96AE0u + (8u * 0x180u + FAKE_VEHICLE_TYPE) * 4u,
           &vehicle_load_handler, 4u);

    check(toolkit_state_enabled() == 0, "the experimental feature is off by default");
    set_player_position(0.0, 0.0, 0.0);
    check(toolkit_state_save_now() == 0 && toolkit_state_load_now() == 0,
          "save and load do nothing while the feature is off");

    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_state = 1;
    check(toolkit_state_enabled() == 1, "the feature turns on with [toolkit] state");

    /* World units are 1/4096 of the stored fixed-point position. */
    set_player_position(12.5 * 4096.0, -3.0 * 4096.0, 7.25 * 4096.0);
    set_player_health(0.25f, 1.0f);
    set_player_angles(0.5f, 1.5f);
    set_player_ammo(1, 11, 42, 200);
    set_player_weapon(0, 3, 17);
    set_player_weapon_machine(4, 0x21u, 12, 5, 6, 2);
    set_enemy_state();
    fake_mission_id = 9;
    toolkit_cheat_health(1);
    toolkit_cheat_ammo(0);
    toolkit_cheat_magz(1);
    toolkit_cheat_anaconda(0);
    toolkit_cheat_slow(50);
    toolkit_state_request_save();
    check(toolkit_state_save_requested() == 1, "the save request is recorded");
    check(toolkit_state_tick() == 1, "the frame boundary runs the save");
    check(toolkit_state_save_requested() == 0 && toolkit_state_saved() == 1,
          "the save request was consumed and the file marked saved");
    check(strcmp(last_status, "State saved") == 0, "the save shows a StatusMessage confirmation");

    FILE *file = fopen(argv[1], "r");
    check(file != NULL, "the save file exists");
    char text[8192];
    size_t used = 0;
    if (file) {
        used = fread(text, 1, sizeof(text) - 1, file);
        text[used] = '\0';
        fclose(file);
    }
    check(strstr(text, "magic=IGISTAT1") != NULL, "the file carries the snapshot magic");
    check(strstr(text, "version=5") != NULL, "the file carries the snapshot version");
    check(strstr(text, "mission_id=9") != NULL, "the mission id is written");
    check(strstr(text, "objective_count=6") != NULL &&
              strstr(text, "objective.0.complete=1") != NULL &&
              strstr(text, "objective.0.failed=0") != NULL,
          "the mission objective state is written");
    check(strstr(text, "x=12.500000") != NULL && strstr(text, "y=-3.000000") != NULL &&
              strstr(text, "z=7.250000") != NULL,
          "the player world position is written");
    check(strstr(text, "pitch=0.500000") != NULL && strstr(text, "yaw=1.500000") != NULL,
          "the view angles are written");
    check(strstr(text, "health_damage=0.250000") != NULL && strstr(text, "health_max=1.000000") != NULL,
          "the health accumulator is written");
    check(strstr(text, "ammo_count=1") != NULL && strstr(text, "ammo.0.id=11") != NULL &&
              strstr(text, "ammo.0.count=42") != NULL && strstr(text, "ammo.0.limit=200") != NULL,
          "the ammo pool is written");
    check(strstr(text, "weapon_count=1") != NULL && strstr(text, "weapon.0.id=3") != NULL &&
              strstr(text, "weapon.0.loaded=17") != NULL &&
              strstr(text, "weapon.0.ammo_type=7") != NULL &&
              strstr(text, "weapon.0.fire_anim=0.500000") != NULL,
          "the equipped weapon slot and its state are written");
    check(strstr(text, "weapon_machine.state=4") != NULL &&
              strstr(text, "weapon_machine.input=33") != NULL &&
              strstr(text, "weapon_machine.timer=12") != NULL &&
              strstr(text, "weapon_machine.timer_frame=5") != NULL &&
              strstr(text, "weapon_machine.anim_frame=6") != NULL &&
              strstr(text, "weapon_machine.anim_request=2") != NULL,
          "the player weapon state machine is written");
    check(strstr(text, "enemy_count=1") != NULL && strstr(text, "enemy.0.id=8") != NULL &&
              strstr(text, "enemy.0.damage=0.750000") != NULL &&
              strstr(text, "enemy.0.team=2") != NULL && strstr(text, "enemy.0.dead_state=1") != NULL &&
              strstr(text, "enemy.0.yaw=1.250000") != NULL &&
              strstr(text, "enemy.0.ammo_count=1") != NULL &&
              strstr(text, "enemy.0.ammo.0.count=30") != NULL &&
              strstr(text, "enemy.0.weapon_count=1") != NULL &&
              strstr(text, "enemy.0.weapon.0.id=6") != NULL &&
              strstr(text, "enemy.0.weapon.0.loaded=24") != NULL,
          "the enemy task state and AI weapon state are written");
    check(strstr(text, "cheat_health=1") != NULL && strstr(text, "cheat_magz=1") != NULL &&
              strstr(text, "slow_percent=50") != NULL,
          "the active cheats are written");
    check(strstr(text, "vehicle_count=1") != NULL, "one vehicle task is captured");
    check(strstr(text, "vehicle.0.id=7") != NULL && strstr(text, "vehicle.0.type=5") != NULL,
          "the vehicle task id and subtype type are recorded");
    check(strstr(text, "vehicle.0.state=5a5b") != NULL,
          "the vehicle SaveState block is hex-encoded in the file");
    check(strstr(text, "task_count=2") != NULL && strstr(text, "task.0.id=7") != NULL &&
              strstr(text, "task.1.id=8") != NULL,
          "the task map records the live task ids");

    /* Change the live state, then load: fields return to the saved values. */
    toolkit_cheat_health(0);
    toolkit_cheat_magz(0);
    toolkit_cheat_slow(100);
    set_player_position(1.0, 2.0, 3.0);
    set_player_health(0.9f, 1.0f);
    set_player_angles(0.1f, 0.2f);
    set_player_ammo(0, 0, 0, 0);
    set_player_weapon(0, 0, 0);
    set_player_weapon_machine(1, 0u, 0, 0, 0, 0);
    set_enemy_changed();
    objective_complete = 0;
    memcpy(g_mem + objective_record + 0xC4u, &objective_complete, 4u);
    toolkit_state_request_load();
    check(toolkit_state_load_requested() == 1, "the load request is recorded");
    check(toolkit_state_tick() == 1, "the frame boundary runs the load");
    double x = 0.0, y = 0.0, z = 0.0;
    check(Guest_HumanPosition(FAKE_PLAYER, &x, &y, &z) && x == 12.5 * 4096.0 &&
              y == -3.0 * 4096.0 && z == 7.25 * 4096.0,
          "the load restores the saved player position");
    float damage = 0.0f, max_damage = 0.0f;
    check(Guest_HumanHealth(FAKE_PLAYER, &damage, &max_damage) && damage == 0.25f &&
              max_damage == 1.0f,
          "the load restores the saved health accumulator");
    float pitch = 0.0f, yaw = 0.0f;
    check(Guest_HumanAngles(FAKE_PLAYER, &pitch, &yaw) && pitch == 0.5f && yaw == 1.5f,
          "the load restores the saved view angles");
    check(toolkit_cheat_health_enabled() == 1 && toolkit_cheat_magz_enabled() == 1 &&
              toolkit_cheat_slow_percent() == 50,
          "the load restores the active cheats");
    check(vehicle_load_calls == 0,
          "the load leaves the live vehicle tasks untouched instead of writing a state block");

    /* The load recreates the saved weapon through Gun_New and installs it. */
    int32_t restored_ids[3] = { 0 }, restored_loaded[3] = { 0 };
    check(Guest_HumanWeaponSlots(FAKE_PLAYER, restored_ids, restored_loaded, 3) == 1 &&
              restored_ids[0] == 3 && restored_loaded[0] == 17,
          "the load recreates and installs the saved weapon slot");
    int32_t ammo_count = -1;
    int32_t triples[3] = { 0 };
    check(Guest_HumanAmmoList(FAKE_PLAYER, triples, 32, &ammo_count) &&
              ammo_count == 1 && triples[0] == 11 && triples[1] == 42 && triples[2] == 200,
          "the load restores the saved ammo pool");
    check(strcmp(last_status, "State loaded") == 0,
          "the load shows a StatusMessage confirmation");

    /* A save from another mission is refused clearly instead of a partial
     * restore: the retail mission-switch flow is not an active native. */
    parse_level_calls = 0;
    flow_request = -1;
    task_deleted = 0;
    fake_mission_id = 8;
    set_player_position(1.0, 2.0, 3.0);
    toolkit_state_request_load();
    check(toolkit_state_tick() == 1, "the frame boundary refuses the other-level load");
    check(parse_level_calls == 0 && flow_request == -1 && task_deleted == 0,
          "the other-level load does not drive the unsafe mission-switch path");
    check(strcmp(last_status, "State load failed: different level") == 0,
          "the other-level load shows a StatusMessage error");
    x = 0.0;
    y = 0.0;
    z = 0.0;
    check(Guest_HumanPosition(FAKE_PLAYER, &x, &y, &z) && x == 1.0,
          "the other-level load leaves the current level untouched");

    GuestWeaponState restored_weapon;
    check(Guest_HumanWeaponStateRead(FAKE_PLAYER, 0, &restored_weapon) &&
              restored_weapon.weapon_id == 3 && restored_weapon.loaded == 17 &&
              restored_weapon.ammo_type == 7 && restored_weapon.fire_timer == 12 &&
              restored_weapon.burst_count == 2 && restored_weapon.fire_flag == 1 &&
              restored_weapon.fire_anim == 0.5f,
          "the load restores the weapon state/animation fields");
    check(Human_GetWeaponState((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 4 &&
              Human_GetWeaponInput((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 0x21u &&
              Human_GetWeaponTimer((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 12 &&
              Human_GetWeaponTimerFrame((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 5 &&
              Human_GetWeaponAnimFrame((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 6 &&
              Human_GetWeaponAnimRequest((const HumanPlayer *)(uintptr_t)FAKE_PLAYER) == 2,
          "the load restores the player weapon state machine");
    GuestHumanState enemy_state;
    GuestObjectiveState objective_after;
    check(Guest_ObjectiveStateRead(0, &objective_after) && objective_after.complete == 0,
          "objective flags are captured as context only and not rewritten by the load");
    check(Guest_HumanStateRead(FAKE_ENEMY, &enemy_state) && enemy_state.x == 100.0 &&
              enemy_state.y == 200.0 && enemy_state.z == 300.0 &&
              enemy_state.damage == 0.75f && enemy_state.team == 2 &&
              enemy_state.dead == 0 && enemy_state.yaw == 1.25f,
          "the load restores the enemy position, health, team, dead flag and facing");
    check(enemy_state.state == 3 && enemy_state.dead_state == 1 && enemy_state.crouching == 0,
          "the load restores the saved enemy AI state through its enter handler");
    check(state_enter_calls == 1,
          "the saved enemy state-machine enter handler is called once");
    check(yaw_set_calls == 1, "the enemy facing is restored through the recovered Human_SetYaw");
    int32_t enemy_ammo_count = -1;
    int32_t enemy_triples[3] = { 0 };
    check(Guest_HumanAmmoList(FAKE_ENEMY, enemy_triples, 32, &enemy_ammo_count) &&
              enemy_ammo_count == 1 && enemy_triples[0] == 2 && enemy_triples[1] == 30 &&
              enemy_triples[2] == 90,
          "the load restores the enemy AI ammo pool");
    GuestWeaponState enemy_weapon;
    check(Guest_HumanWeaponStateRead(FAKE_ENEMY, 0, &enemy_weapon) &&
              enemy_weapon.weapon_id == 6 && enemy_weapon.loaded == 24 &&
              enemy_weapon.fire_timer == 0 && enemy_weapon.burst_count == 1 &&
              enemy_weapon.fire_flag == 1 && enemy_weapon.fire_anim == 0.25f,
          "the load restores the enemy magazine count and keeps the live weapon animation state");

    /* An enemy killed after the save must not be resurrected by a load. */
    fake_mission_id = 9;
    set_enemy_changed();
    uint8_t dead_now = 1;
    memcpy(g_mem + FAKE_ENEMY + 0xcf5u, &dead_now, 1u);
    toolkit_state_request_load();
    check(toolkit_state_tick() == 1, "the frame boundary runs the load over a dead enemy");
    GuestHumanState kept_dead;
    check(Guest_HumanStateRead(FAKE_ENEMY, &kept_dead) && kept_dead.dead == 1,
          "a live dead enemy is kept dead when the save has it alive");

    /* A dead player restarts the level through Flow_SetRequest(5) and the
     * saved state lands only after the loading screen closes. */
    uint8_t dead_player = 1;
    memcpy(g_mem + FAKE_PLAYER + 0xcf5u, &dead_player, 1u);
    flow_request = -1;
    fake_loading_serial = 7u;
    set_player_position(1.0, 2.0, 3.0);
    set_player_health(0.0f, 1.0f);
    toolkit_state_request_load();
    check(toolkit_state_tick() == 1, "the dead-player load request is handled");
    check(flow_request == 5, "a dead player load requests the console restart flow");
    check(strcmp(last_status, "State load: restarting level") == 0,
          "the dead-player load reports the restart");
    x = 0.0;
    y = 0.0;
    z = 0.0;
    check(Guest_HumanPosition(FAKE_PLAYER, &x, &y, &z) && x == 1.0,
          "the save is not applied while the level is still loading");
    check(toolkit_state_tick() == 0, "the load waits for the loading screen serial");
    fake_loading_serial = 8u;
    check(toolkit_state_tick() == 1, "the save applies after the loading screen closes");
    check(Guest_HumanPosition(FAKE_PLAYER, &x, &y, &z) && x == 12.5 * 4096.0 &&
              y == -3.0 * 4096.0 && z == 7.25 * 4096.0,
          "the restarted level restores the saved player position");
    check(Guest_HumanHealth(FAKE_PLAYER, &damage, &max_damage) && damage == 0.25f &&
              max_damage == 1.0f,
          "the restarted level restores the saved health");
    uint8_t alive = 1;
    check(Guest_MemoryReadBytes(FAKE_PLAYER + 0xcf5u, &alive, 1u) && alive == 0,
          "the restarted player is restored alive with the death flag cleared");
    check(strcmp(last_status, "State loaded") == 0,
          "the post-restart load shows the confirmation");

    /* The Load Game row always restarts first, even while alive. */
    uint8_t alive_now = 0;
    memcpy(g_mem + FAKE_PLAYER + 0xcf5u, &alive_now, 1u);
    flow_request = -1;
    fake_loading_serial = 9u;
    set_player_position(1.0, 2.0, 3.0);
    toolkit_state_request_restart_load();
    check(toolkit_state_tick() == 1, "the Load Game request is handled");
    check(flow_request == 5, "the Load Game row restarts even when the player is alive");
    check(strcmp(last_status, "Load Game: restarting level") == 0,
          "the Load Game restart reports its own status");
    fake_loading_serial = 10u;
    check(toolkit_state_tick() == 1, "the Load Game state applies after the level reload");
    check(Guest_HumanPosition(FAKE_PLAYER, &x, &y, &z) && x == 12.5 * 4096.0,
          "the Load Game restart restores the saved player position");

    check(toolkit_state_save_key_dik() == 0x3Fu, "F5 is the save hotkey");
    check(toolkit_state_load_key_dik() == 0x40u, "F6 is the load hotkey");
    snprintf(g_rt_config.toolkit_save_key, sizeof(g_rt_config.toolkit_save_key), "F7");
    snprintf(g_rt_config.toolkit_load_key, sizeof(g_rt_config.toolkit_load_key), "F8");
    check(toolkit_state_save_key_dik() == 0x41u, "a configured save key is honoured");
    check(toolkit_state_load_key_dik() == 0x42u, "a configured load key is honoured");

    (void)status_messages;
    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit state checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_state_save_round_trip(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_state_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_state_harness"
    save_file = tmp_path / "savedstate.txt"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_state.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
        cwd=tmp_path,
    )
    proc = subprocess.run([str(binary), str(save_file)], capture_output=True, text=True,
                          cwd=tmp_path)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert save_file.is_file()
