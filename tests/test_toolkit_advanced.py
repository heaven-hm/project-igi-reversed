"""Reversed Mods advanced edition (IGI_MODS_ADVANCED): Camera, Vehicles, AI.

The harness compiles the menu model with ``-DIGI_MODS_ADVANCED=1`` and a
fake guest dispatcher that records the recovered-native calls made by
runtime/src/toolkit_advanced.c.  Each page row must route to the retail
native it names:

* Camera  -> HumanViewCam(player, 2/1) for third / first person
* Vehicles -> Car_Explode / Vehicle_ResetControls over the vehicle tasks
* AI      -> Human_DisableCollision / Human_EnableCollision / Human_ResetDamage
             over every Human task except the player

The basic edition (no macro) is covered by tests/test_toolkit_mods.py, which
asserts the root page keeps its 17 rows and none of the advanced pages exists.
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
#include "igi.h"
#include "toolkit.h"
#include "toolkit_advanced.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_menu.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;
char g_game_dir[1024];

int Human_GetState(Human *human) { (void)human; return 0; }
uint8_t Human_IsDead(int32_t human) { (void)human; return 0; }
void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...) { (void)cat; (void)sev; (void)fmt; }
void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...) { (void)cat; (void)sev; (void)fmt; }
void toolkit_status_message(const char *text) { (void)text; }
int toolkit_state_enabled(void) { return 1; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}
int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{ (void)fps; (void)lines; return 0; }
static Ctx fake_context;
Ctx *rt_current_ctx(void) { return &fake_context; }
void AmmoList_Add(AmmoList *ammo_list, int weapon_id, int amount)
{ (void)ammo_list; (void)weapon_id; (void)amount; }
Game *Game_Get(void) { return NULL; }
uint32_t scratch_strdup_permanent(const char *s) { (void)s; return 0x100000u; }

const SrcFuncMeta g_src_active_meta[] = {
    { 0x00401A60u, "qtask", "Task_GetCount", 0xFFFFFFFFu, 0u, 0u },
};
const uint32_t g_src_active_meta_count = 1u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    for (uint32_t index = 0; index < g_src_active_meta_count; index++)
        if (g_src_active_meta[index].addr == address)
            return &g_src_active_meta[index];
    return NULL;
}


enum {
    SYM_Game_GetPlayer = 0x5001,
    SYM_HumanViewCam,
    SYM_TaskType_Find,
    SYM_Task_FindById,
    SYM_TaskType_IsA,
    SYM_Human_IsPlayer,
    SYM_Car_Explode,
    SYM_Vehicle_ResetControls,
    SYM_Human_GetType,
    SYM_Human_DisableCollision,
    SYM_Human_EnableCollision,
    SYM_Human_ResetDamage
};

uint32_t src_symbol_address(const char *name)
{
    if (strcmp(name, "Game_GetPlayer") == 0) return SYM_Game_GetPlayer;
    if (strcmp(name, "HumanViewCam") == 0) return SYM_HumanViewCam;
    if (strcmp(name, "TaskType_Find") == 0) return SYM_TaskType_Find;
    if (strcmp(name, "Task_FindById") == 0) return SYM_Task_FindById;
    if (strcmp(name, "TaskType_IsA") == 0) return SYM_TaskType_IsA;
    if (strcmp(name, "Human_IsPlayer") == 0) return SYM_Human_IsPlayer;
    if (strcmp(name, "Car_Explode") == 0) return SYM_Car_Explode;
    if (strcmp(name, "Vehicle_ResetControls") == 0) return SYM_Vehicle_ResetControls;
    if (strcmp(name, "Human_GetType") == 0) return SYM_Human_GetType;
    if (strcmp(name, "Human_DisableCollision") == 0) return SYM_Human_DisableCollision;
    if (strcmp(name, "Human_EnableCollision") == 0) return SYM_Human_EnableCollision;
    if (strcmp(name, "Human_ResetDamage") == 0) return SYM_Human_ResetDamage;
    return 0;
}

#define VEHICLE_TYPE 0x11u
#define HUMAN_TYPE 0x22u
#define PLAYER_ADDRESS 0x40000u
#define PLAYER_POINTER 0x7777u

static const struct { uint32_t id; uint32_t address; uint16_t type; } tasks[] = {
    { 1, 0x20000u, VEHICLE_TYPE },  /* the level's car */
    { 2, 0x30000u, HUMAN_TYPE },    /* an NPC */
    { 3, PLAYER_ADDRESS, HUMAN_TYPE },  /* the player: must be skipped */
    { 4, 0x50000u, HUMAN_TYPE },    /* another NPC */
};

static int viewcam_calls;
static uint32_t viewcam_player;
static uint32_t viewcam_mode;
static int car_explode_calls;
static int vehicle_reset_calls;
static int disable_collision_calls;
static int enable_collision_calls;
static int reset_damage_calls;
static uint32_t last_vehicle;

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context;
    switch (address) {
    case SYM_Game_GetPlayer:
        (void)argument_count; (void)arguments;
        return PLAYER_POINTER;
    case SYM_HumanViewCam:
        viewcam_calls++;
        viewcam_player = arguments[0];
        viewcam_mode = arguments[1];
        return 0;
    case SYM_TaskType_Find:
        return VEHICLE_TYPE;
    case SYM_Task_FindById:
        for (size_t index = 0; index < sizeof(tasks) / sizeof(tasks[0]); index++)
            if (tasks[index].id == arguments[0])
                return tasks[index].address;
        return 0;
    case SYM_TaskType_IsA:
        return arguments[0] == arguments[1];
    case SYM_Human_IsPlayer:
        return arguments[0] == PLAYER_ADDRESS;
    case SYM_Human_GetType:
        return HUMAN_TYPE;
    case SYM_Car_Explode:
        car_explode_calls++;
        last_vehicle = arguments[0];
        return 0;
    case SYM_Vehicle_ResetControls:
        vehicle_reset_calls++;
        last_vehicle = arguments[0];
        return 0;
    case SYM_Human_DisableCollision:
        if (arguments[0] != PLAYER_ADDRESS)
            disable_collision_calls++;
        return 0;
    case SYM_Human_EnableCollision:
        if (arguments[0] != PLAYER_ADDRESS)
            enable_collision_calls++;
        return 0;
    case SYM_Human_ResetDamage:
        if (arguments[0] != PLAYER_ADDRESS)
            reset_damage_calls++;
        return 0;
    default:
        return 0;
    }
}

static int failures;
static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static const ToolkitMenuRow *row_named(ToolkitMenuScreen *screen, const char *label)
{
    for (int index = 0; index < screen->row_count; index++)
        if (strcmp(screen->rows[index].label, label) == 0)
            return &screen->rows[index];
    return NULL;
}

static int click_named(ToolkitMenuScreen *screen, const char *label)
{
    const ToolkitMenuRow *row = row_named(screen, label);
    if (!row)
        return -1;
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE)
        return toolkit_menu_set_toggle(row->identifier, !toolkit_menu_toggle_value(row->identifier));
    return toolkit_menu_run_action(row->identifier);
}

static int requested_screen;
static void capture_request(int screen_id) { requested_screen = screen_id; }
static void capture_leave(void) {}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    for (size_t index = 0; index < sizeof(tasks) / sizeof(tasks[0]); index++) {
        uint16_t type = tasks[index].type;
        memcpy(g_mem + tasks[index].address + 0x1c, &type, sizeof type);
    }
    toolkit_cheats_reset();
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(capture_request);
    toolkit_menu_set_leave_handler(capture_leave);

    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root != NULL, "root page exists");
    static const char *const root_labels[] = {
        "Health", "Ammo", "Magz", "Anaconda Ammo", "Slow Motion", "FPS Limit",
        "Teleport", "Teleport X", "Teleport Y", "Teleport Z", "Weapon",
        "Ammo Amount", "Add Weapon", "Reset All", "Debug Overlay",
        "Console", "Experimental", "Camera", "Vehicles", "AI Controls", "Resume"
    };
    check(root && root->row_count == 21, "advanced root page has twenty-one rows");
    for (int index = 0; index < 21 && root; index++)
        check(index < root->row_count && strcmp(root->rows[index].label, root_labels[index]) == 0,
              root_labels[index]);

    ToolkitMenuScreen *camera = toolkit_menu_find_screen(toolkit_menu_camera_screen_id());
    ToolkitMenuScreen *vehicles = toolkit_menu_find_screen(toolkit_menu_vehicles_screen_id());
    ToolkitMenuScreen *ai = toolkit_menu_find_screen(toolkit_menu_ai_screen_id());
    check(camera != NULL && camera->row_count == 3, "Camera page has three rows");
    check(vehicles != NULL && vehicles->row_count == 4, "Vehicles page has four rows");
    check(ai != NULL && ai->row_count == 4, "AI page has four rows");

    requested_screen = 0;
    click_named(root, "Camera");
    check(requested_screen == toolkit_menu_camera_screen_id(), "Camera row opens the Camera page");
    click_named(root, "Vehicles");
    check(requested_screen == toolkit_menu_vehicles_screen_id(),
          "Vehicles row opens the Vehicles page");
    click_named(root, "AI Controls");
    check(requested_screen == toolkit_menu_ai_screen_id(), "AI Controls row opens the AI page");
    click_named(camera, "Back");
    check(requested_screen == toolkit_menu_root_screen_id(), "Back returns to the root page");

    /* Camera: HumanViewCam(player, 2) for third person, (player, 1) for first. */
    click_named(camera, "Third Person");
    check(viewcam_calls == 1 && viewcam_player == PLAYER_POINTER && viewcam_mode == 2,
          "Third Person calls HumanViewCam(player, 2)");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON) == 1,
          "Third Person toggle shows on");
    click_named(camera, "Third Person");
    check(viewcam_calls == 2 && viewcam_mode == 1, "Third Person off calls HumanViewCam(player, 1)");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ADV_THIRD_PERSON) == 0,
          "Third Person toggle shows off");

    /* Vehicles: both actions hit the car task only. */
    check(click_named(vehicles, "Explode All Vehicles") == 1 && car_explode_calls == 1 &&
              last_vehicle == 0x20000u,
          "Explode All Vehicles calls Car_Explode on the car task");
    check(click_named(vehicles, "Reset Vehicle Controls") == 1 && vehicle_reset_calls == 1 &&
              last_vehicle == 0x20000u,
          "Reset Vehicle Controls calls Vehicle_ResetControls on the car task");

    /* AI: both NPCs, never the player. */
    click_named(ai, "Disable NPC Collision");
    check(disable_collision_calls == 2 && toolkit_menu_toggle_value(
              TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION) == 1,
          "Disable NPC Collision disables both NPCs (player skipped)");
    click_named(ai, "Disable NPC Collision");
    check(enable_collision_calls == 2 && toolkit_menu_toggle_value(
              TOOLKIT_MENU_TOGGLE_ADV_AI_COLLISION) == 0,
          "Disable NPC Collision off re-enables both NPCs");
    check(click_named(ai, "Reset NPC Damage") == 1 && reset_damage_calls == 2,
          "Reset NPC Damage resets both NPCs");

    /* Console commands route through the same actions. */
    int before = viewcam_calls;
    check(toolkit_console_execute("camera third") == 0 && viewcam_calls == before + 1 &&
              viewcam_mode == 2,
          "console camera third sets third person");
    before = car_explode_calls;
    check(toolkit_console_execute("vehicles explode") == 0 && car_explode_calls == before + 1,
          "console vehicles explode explodes the car");
    before = disable_collision_calls;
    check(toolkit_console_execute("ai collide on") == 0 &&
              disable_collision_calls == before + 2,
          "console ai collide on disables the NPCs");
    before = reset_damage_calls;
    check(toolkit_console_execute("ai resetdamage") == 0 && reset_damage_calls == before + 2,
          "console ai resetdamage resets the NPCs");
    check(toolkit_console_execute("ai nope") == -1, "console rejects a bad advanced command");

    /* Reset All sends the camera back to first person. */
    toolkit_console_execute("camera first");
    before = viewcam_calls;
    click_named(camera, "Third Person");
    check(viewcam_mode == 2, "camera is third person before reset");
    click_named(root, "Reset All");
    check(viewcam_calls == before + 2 && viewcam_mode == 1,
          "Reset All restores first person");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit advanced checks passed\n");
    return 0;
}
"""


def _build_harness(tmp_path: Path, extra_flags: list[str]) -> subprocess.CompletedProcess:
    source = tmp_path / "toolkit_advanced_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_advanced_harness"
    compile_proc = subprocess.run(
        [
            "cc", "-std=c11", "-O1", *extra_flags, "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
            str(ROOT / "runtime" / "src" / "toolkit_advanced.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        capture_output=True, text=True,
    )
    assert compile_proc.returncode == 0, compile_proc.stdout + compile_proc.stderr
    return subprocess.run([str(binary)], capture_output=True, text=True)


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_advanced_edition_pages_and_actions(tmp_path: Path) -> None:
    proc = _build_harness(tmp_path, ["-DIGI_MODS_ADVANCED=1"])
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit advanced checks passed" in proc.stdout


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_basic_edition_excludes_advanced_pages(tmp_path: Path) -> None:
    """Without IGI_MODS_ADVANCED none of the advanced pages or rows exists."""
    harness = r"""
#include "runtime.h"
#include "igi.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint8_t *g_mem;
uint32_t g_guest_mem_size;
char g_game_dir[1024];
int Human_GetState(Human *human) { (void)human; return 0; }
uint8_t Human_IsDead(int32_t human) { (void)human; return 0; }
void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...) { (void)cat; (void)sev; (void)fmt; }
void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...) { (void)cat; (void)sev; (void)fmt; }
void toolkit_status_message(const char *text) { (void)text; }
int toolkit_state_enabled(void) { return 1; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}
int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{ (void)fps; (void)lines; return 0; }
static Ctx fake_context;
Ctx *rt_current_ctx(void) { return &fake_context; }
uint32_t src_symbol_address(const char *name) { (void)name; return 0; }
const SrcFuncMeta g_src_active_meta[] = {
    { 0x00401A60u, "qtask", "Task_GetCount", 0xFFFFFFFFu, 0u, 0u },
};
const uint32_t g_src_active_meta_count = 1u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    for (uint32_t index = 0; index < g_src_active_meta_count; index++)
        if (g_src_active_meta[index].addr == address)
            return &g_src_active_meta[index];
    return NULL;
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{ (void)context; (void)address; (void)argument_count; (void)arguments; return 0; }
void AmmoList_Add(AmmoList *ammo_list, int weapon_id, int amount)
{ (void)ammo_list; (void)weapon_id; (void)amount; }
Game *Game_Get(void) { return NULL; }
uint32_t scratch_strdup_permanent(const char *s) { (void)s; return 0x100000u; }
int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    toolkit_cheats_reset();
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    if (!root) {
        printf("FAIL: no root page\n");
        return 1;
    }
    for (int index = 0; index < root->row_count; index++) {
        if (strcmp(root->rows[index].label, "Camera") == 0 ||
            strcmp(root->rows[index].label, "Vehicles") == 0 ||
            strcmp(root->rows[index].label, "AI Controls") == 0) {
            printf("FAIL: basic build exposes the advanced row '%s'\n",
                   root->rows[index].label);
            return 1;
        }
    }
    if (toolkit_menu_find_screen(toolkit_menu_camera_screen_id()) != NULL ||
        toolkit_menu_find_screen(toolkit_menu_vehicles_screen_id()) != NULL ||
        toolkit_menu_find_screen(toolkit_menu_ai_screen_id()) != NULL) {
        printf("FAIL: basic build has an advanced page\n");
        return 1;
    }
    if (toolkit_console_execute("camera third") != -1) {
        printf("FAIL: basic build accepts the advanced camera command\n");
        return 1;
    }
    printf("toolkit basic checks passed\n");
    return 0;
}
"""
    source = tmp_path / "toolkit_basic_harness.c"
    source.write_text(harness)
    binary = tmp_path / "toolkit_basic_harness"
    compile_proc = subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
            str(ROOT / "runtime" / "src" / "toolkit_advanced.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        capture_output=True, text=True,
    )
    assert compile_proc.returncode == 0, compile_proc.stdout + compile_proc.stderr
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit basic checks passed" in proc.stdout
