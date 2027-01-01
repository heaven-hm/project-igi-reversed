"""Reversed Mods editions - basic vs advanced (IGI_MODS_ADVANCED) build switch.

The basic build ships the current Reversed Mods page set; the advanced build
adds the Weapons and Player Controls pages and their console commands behind
-DIGI_MODS_ADVANCED=1.  This harness compiles the menu model, console and the
weapons/player page module twice (without and with the macro) and asserts that
the basic edition has neither page nor command while the advanced edition
registers all of them and drives the player parameter globals and weapon
native calls.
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
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_menu.h"
#if defined(IGI_MODS_ADVANCED)
#include "toolkit_menu_weapons.h"
#endif

uint8_t *g_mem;
uint32_t g_guest_mem_size;
char g_game_dir[1024];

static char log_output[16384];
static size_t log_used;

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev;
    va_list arguments;
    va_start(arguments, fmt);
    int written = vsnprintf(log_output + log_used, sizeof(log_output) - log_used, fmt, arguments);
    va_end(arguments);
    if (written > 0) {
        size_t room = sizeof(log_output) - log_used;
        log_used += (size_t)written < room ? (size_t)written : room - 1u;
        if (log_used + 1u < sizeof(log_output))
            log_output[log_used++] = '\n';
    }
}

const SrcFuncMeta g_src_active_meta[] = { { 0, "", "", 0, 0, 0 } };
const uint32_t g_src_active_meta_count = 0u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    (void)address;
    return NULL;
}

static Ctx fake_context;
static uint32_t last_call_address;
static int last_call_argument_count;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

uint32_t src_symbol_address(const char *name)
{
    static const struct {
        const char *name;
        uint32_t address;
    } symbols[] = {
        { "Game_GetPlayer", 0x00401000u },
        { "HumanPlayer_LoadParameters", 0x004137A0u },
        { "Human_StopWeaponAnim", 0x00489F00u },
        { "HumanPlayer_CycleWeapon", 0x0040F760u },
        { "HumanPlayer_RequestWeaponAnim", 0x00413A60u },
        { "Human_ResetDamage", 0x00489E30u },
        { "Human_SnapToGround", 0x00463260u },
        { "Human_EnableCollision", 0x0048A100u },
        { "Human_DisableCollision", 0x0048A200u },
        { "Human_GetTeam", 0x0048A300u },
        { "Human_GetState", 0x0048A400u },
        { "Human_GetIndex", 0x0048A500u },
        { "Human_IsDead", 0x0048A600u },
        { "Human_IsCrouching", 0x0048A700u },
        { "WeaponSlots_Get", 0x004F2100u },
        { "Task_GetId", 0x00401010u },
        { "Weapon_GetFireEvent", 0x004B0010u },
        { "Weapon_GetTypeEvent", 0x004B0020u },
        { "Weapon_GetTriggerEvent", 0x004B0030u },
        { "Weapon_GetStateEvent", 0x004B0040u },
        { "Weapon_GetMoveEvent", 0x004B0050u },
        { "WeaponType_GetCount", 0x004B0060u },
        { "WeaponType_Get", 0x004B0070u }
    };
    for (size_t index = 0; index < sizeof(symbols) / sizeof(symbols[0]); index++)
        if (name && strcmp(name, symbols[index].name) == 0)
            return symbols[index].address;
    return 0;
}

static uint32_t harness_tick_ms;
uint32_t win32_tick_count(void)
{
    harness_tick_ms += 50u;
    return harness_tick_ms;
}

uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context; (void)arguments;
    last_call_address = function_address;
    last_call_argument_count = argument_count;
    return 0x1234u;
}

void toolkit_status_message(const char *text) { (void)text; }
int toolkit_state_enabled(void) { return 1; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}
void toolkit_state_request_restart_load(void) {}

int Human_GetState(Human *human) { (void)human; return 0; }
uint8_t Human_IsDead(int32_t human) { (void)human; return 0; }
Game *Game_Get(void) { return NULL; }

int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{
    (void)fps; (void)lines;
    return 0;
}

static uint32_t harness_scratch_next = 0x00400000u;

uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    static uint32_t scratch = 0x00480000u;
    uint32_t address = (scratch + align - 1u) & ~(align - 1u);
    scratch = address + size;
    if (scratch >= g_guest_mem_size)
        return 0;
    memset(g_mem + address, 0, size);
    return address;
}

uint32_t scratch_strdup_permanent(const char *text)
{
    uint32_t length = (uint32_t)strlen(text) + 1u;
    uint32_t address = harness_scratch_next;
    harness_scratch_next += (length + 15u) & ~15u;
    if (harness_scratch_next >= g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, text, length);
    return address;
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
    if (!screen)
        return NULL;
    for (int index = 0; index < screen->row_count; index++)
        if (strcmp(screen->rows[index].label, label) == 0)
            return &screen->rows[index];
    return NULL;
}

static float raw_float(uint32_t address)
{
    float value;
    memcpy(&value, g_mem + address, sizeof(value));
    return value;
}

static void seed_human_parameters(void)
{
    /* The two conversion constants sit next to the human parameter globals;
     * seed them so the km/h x10 display has a real scale. */
    float one = 1.0f;
    memcpy(g_mem + 0x005334A0u, &one, sizeof(one));
    memcpy(g_mem + 0x005334A4u, &one, sizeof(one));
    float move_scale = 1.0f;
    float jump_speed = 6.5f;
    float jump_height = 5.0f;
    float air_speed = 6.5f;
    float max_damage = 3.0f;
    float fence_damage = 1.0f;
    memcpy(g_mem + 0x0056E1E8u, &move_scale, sizeof(move_scale));
    memcpy(g_mem + 0x0056E1ECu, &jump_speed, sizeof(jump_speed));
    memcpy(g_mem + 0x0056E1F0u, &jump_height, sizeof(jump_height));
    memcpy(g_mem + 0x0056E1F4u, &air_speed, sizeof(air_speed));
    memcpy(g_mem + 0x0056E204u, &max_damage, sizeof(max_damage));
    memcpy(g_mem + 0x0056E208u, &fence_damage, sizeof(fence_damage));
}

static int requested_screen;

static void capture_request(int screen_id)
{
    requested_screen = screen_id;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    const char *mode = argv[1];
    if (argc >= 3)
        snprintf(g_game_dir, sizeof(g_game_dir), "%s", argv[2]);
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    seed_human_parameters();
    toolkit_cheats_reset();
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root != NULL, "root page exists");

    if (strcmp(mode, "basic") == 0) {
#if defined(IGI_MODS_ADVANCED)
        check(root != NULL && root->row_count == 25, "advanced root has twenty-five rows");
        check(strcmp(root->rows[root->row_count - 1].label, "Resume") == 0,
              "Resume stays the last row on the advanced root");
        const ToolkitMenuRow *weapons_row = row_named(root, "Weapons");
        const ToolkitMenuRow *player_row = row_named(root, "Player Controls");
        check(weapons_row != NULL && weapons_row->kind == TOOLKIT_MENU_ROW_ACTION &&
                  weapons_row->identifier == TOOLKIT_MENU_ACTION_OPEN_WEAPONS,
              "advanced root opens the Weapons page");
        check(player_row != NULL && player_row->kind == TOOLKIT_MENU_ROW_ACTION &&
                  player_row->identifier == TOOLKIT_MENU_ACTION_OPEN_PLAYER,
              "advanced root opens the Player Controls page");
        ToolkitMenuScreen *weapons =
            toolkit_menu_find_screen(toolkit_menu_weapons_screen_id());
        ToolkitMenuScreen *player = toolkit_menu_find_screen(toolkit_menu_player_screen_id());
        check(weapons != NULL && weapons->row_count == 12 && weapons->title[0] != '\0',
              "Weapons page exists with twelve rows");
        check(player != NULL && player->row_count == 17,
              "Player Controls page exists with seventeen rows");
        const ToolkitMenuRow *move_row = row_named(player, "Move Speed (x100)");
        check(move_row != NULL && move_row->kind == TOOLKIT_MENU_ROW_INPUT &&
                  move_row->identifier == TOOLKIT_MENU_INPUT_MOVE_SPEED,
              "Player Controls has the Move Speed input");
        check(row_named(player, "Apply Player Controls") != NULL &&
                  row_named(player, "Save Player Physics") != NULL &&
                  row_named(player, "Read Humanplayer") != NULL &&
                  row_named(player, "Reset Player Controls") != NULL,
              "Player Controls has the apply / save / read / reset rows");
        check(row_named(player, "Reset Player Damage") != NULL &&
                  row_named(player, "Snap Player To Ground") != NULL &&
                  row_named(player, "Player Status") != NULL &&
                  row_named(player, "Player Collision On") != NULL &&
                  row_named(player, "Player Collision Off") != NULL,
              "Player Controls has the player action rows");
        check(row_named(weapons, "Selected Weapon Info") != NULL &&
                  row_named(weapons, "Reset Weapon Animation") != NULL &&
                  row_named(weapons, "Cycle Weapon") != NULL &&
                  row_named(weapons, "Draw Weapon Animation") != NULL &&
                  row_named(weapons, "Equip All Weapons") != NULL &&
                  row_named(weapons, "Weapon Events") != NULL,
              "Weapons page has the weapon action rows");

        toolkit_menu_set_request_handler(capture_request);
        requested_screen = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_OPEN_WEAPONS);
        check(requested_screen == toolkit_menu_weapons_screen_id(),
              "Weapons row requests the Weapons page");
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_OPEN_PLAYER);
        check(requested_screen == toolkit_menu_player_screen_id(),
              "Player Controls row requests the Player Controls page");

        check(toolkit_menu_set_player_param_text(TOOLKIT_WEAPONS_PARAM_MOVE_SCALE, "150") == 1,
              "Move Speed accepts a typed value");
        check(raw_float(0x0056E1E8u) > 1.49f && raw_float(0x0056E1E8u) < 1.51f,
              "Move Speed writes gMoveScale (150 -> 1.5)");
        check(toolkit_menu_weapons_player_entered() == 1,
              "an entered player control is remembered");
        check(toolkit_menu_set_player_param_text(TOOLKIT_WEAPONS_PARAM_JUMP_SPEED, "175") == 1,
              "Jump Speed accepts a typed value");
        check(raw_float(0x0056E1ECu) > 17.49f && raw_float(0x0056E1ECu) < 17.51f,
              "Jump Speed writes gJumpSpeed (175 -> 17.5 km/h)");
        check(toolkit_menu_set_player_param_text(TOOLKIT_WEAPONS_PARAM_MOVE_SCALE, "x") == 0,
              "a non-numeric player control is rejected");
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_RESET);
        check(raw_float(0x0056E1E8u) > 0.99f && raw_float(0x0056E1E8u) < 1.01f &&
                  raw_float(0x0056E1ECu) > 6.49f && raw_float(0x0056E1ECu) < 6.51f,
              "Reset Player Controls restores the stock globals");
        check(toolkit_menu_weapons_player_entered() == 0,
              "Reset Player Controls clears the entered flags");

        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON_CYCLE);
        check(last_call_address == 0x0040F760u && last_call_argument_count == 2,
              "Cycle Weapon calls HumanPlayer_CycleWeapon(player, 1)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM);
        check(last_call_address == 0x00489F00u,
              "Reset Weapon Animation calls Human_StopWeaponAnim(player, 0)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM);
        check(last_call_address == 0x00413A60u,
              "Draw Weapon Animation calls HumanPlayer_RequestWeaponAnim");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_RESET_DAMAGE);
        check(last_call_address == 0x00489E30u,
              "Reset Player Damage calls Human_ResetDamage(player)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_SNAP_GROUND);
        check(last_call_address == 0x00463260u,
              "Snap Player To Ground calls Human_SnapToGround(player)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_COLLISION_OFF);
        check(last_call_address == 0x0048A200u,
              "Player Collision Off calls Human_DisableCollision(player)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_COLLISION_ON);
        check(last_call_address == 0x0048A100u,
              "Player Collision On calls Human_EnableCollision(player)");
        last_call_address = 0;
        toolkit_menu_run_action(TOOLKIT_MENU_ACTION_PLAYER_STATUS);
        check(last_call_address == 0x0048A700u,
              "Player Status reads the recovered human getters");

        toolkit_console_execute("player move 150");
        check(raw_float(0x0056E1E8u) > 1.49f && raw_float(0x0056E1E8u) < 1.51f,
              "console 'player move 150' writes the Move Speed global");
        toolkit_console_execute("player reset");
        check(raw_float(0x0056E1E8u) > 0.99f && raw_float(0x0056E1E8u) < 1.01f,
              "console 'player reset' restores the stock globals");
        last_call_address = 0;
        toolkit_console_execute("weapons cycle");
        check(last_call_address == 0x0040F760u,
              "console 'weapons cycle' calls the cycle native");
        last_call_address = 0;
        toolkit_console_execute("player reload");
        check(last_call_address == 0x004137A0u,
              "console 'player reload' runs HumanPlayer_LoadParameters");

        if (g_game_dir[0]) {
            int save_ok = toolkit_menu_weapons_save_physics();
            check(save_ok == 1, "Save Player Physics writes player-physics.ini");
            check(raw_float(0x0056E1E8u) > 0.99f, "stock move scale before read");
            toolkit_menu_set_player_param_text(TOOLKIT_WEAPONS_PARAM_MOVE_SCALE, "250");
            check(toolkit_menu_weapons_read_physics() == 1,
                  "Read Humanplayer reads the saved physics file");
            check(raw_float(0x0056E1E8u) > 0.99f && raw_float(0x0056E1E8u) < 1.01f,
                  "the saved physics file restores the saved Move Speed");
        }
#else
        check(root != NULL && root->row_count == 23, "basic root keeps its twenty-three rows");
        check(row_named(root, "Weapons") == NULL &&
                  row_named(root, "Player Controls") == NULL,
              "basic build has no advanced page rows");
        check(toolkit_menu_find_screen(TOOLKIT_MENU_SCREEN_ID_MIN + 4) == NULL &&
                  toolkit_menu_find_screen(TOOLKIT_MENU_SCREEN_ID_MIN + 5) == NULL,
              "basic build registers only the four standard pages");
        log_used = 0;
        toolkit_console_execute("player move 150");
        check(strstr(log_output, "unknown command") != NULL,
              "basic console has no player command");
        log_used = 0;
        toolkit_console_execute("weapons cycle");
        check(strstr(log_output, "unknown command") != NULL,
              "basic console has no weapons command");
        check(raw_float(0x0056E1E8u) > 0.99f && raw_float(0x0056E1E8u) < 1.01f,
              "basic console leaves the player globals untouched");
#endif
    } else {
        printf("unknown mode: %s\n", mode);
        free(g_mem);
        return 2;
    }

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("mods edition '%s' checks passed\n", mode);
    return 0;
}
"""


def _build(tmp_path: Path, advanced: bool) -> Path:
    source = tmp_path / ("mods_edition_advanced.c" if advanced else "mods_edition_basic.c")
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / ("mods_edition_advanced" if advanced else "mods_edition_basic")
    command = [
        "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
        str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
        str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
        str(ROOT / "runtime" / "src" / "toolkit_console.c"),
        str(ROOT / "runtime" / "src" / "toolkit_menu_weapons.c"),
        str(ROOT / "src" / "toolkit_guest.c"),
        str(ROOT / "runtime" / "src" / "config.c"),
        f"-I{ROOT / 'runtime' / 'include'}",
        f"-I{ROOT / 'src'}",
    ]
    if advanced:
        command.append("-DIGI_MODS_ADVANCED=1")
    subprocess.run(command, check=True)
    return binary


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_basic_edition(tmp_path: Path) -> None:
    binary = _build(tmp_path, advanced=False)
    proc = subprocess.run([str(binary), "basic"], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "mods edition 'basic' checks passed" in proc.stdout


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_advanced_edition(tmp_path: Path) -> None:
    binary = _build(tmp_path, advanced=True)
    game_dir = tmp_path / "game"
    game_dir.mkdir()
    proc = subprocess.run([str(binary), "basic", str(game_dir)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "mods edition 'basic' checks passed" in proc.stdout
    assert (game_dir / "player-physics.ini").exists()
