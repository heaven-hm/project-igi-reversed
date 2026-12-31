"""Reversed Mods - the menu rows drive the recovered C gate functions.

Each Reversed Mods row is mapped to the same gate the recovered game bodies
read: ``igi_health_mode()`` (src/human/HumanPlayer_CheckDeath.c),
``igi_ammo_mode()`` (src/human/HumanPlayer_WeaponReleaseRun.c),
``igi_slow_ms()`` (src/qtask/Timer_GetMs.c) and ``igi_teleport_take()``
(src/human/HumanPlayer_Update.c).  The harness compiles the runtime model and
the recovered ``src/igi.h`` gate inline together, clicks each row through the
model and asserts that the native-facing gate changed.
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

uint8_t *g_mem;
uint32_t g_guest_mem_size;

int Human_GetState(Human *human)
{
    (void)human;
    return 0;
}

uint8_t Human_IsDead(int32_t human)
{
    (void)human;
    return 0;
}
char g_game_dir[1024];

Game *Game_Get(void)
{
    return NULL;
}

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev; (void)fmt;
}

void toolkit_status_message(const char *text)
{
    (void)text;
}

/* The Save Game page rows only record requests in this fixture. */
static int toolkit_state_save_requests;
static int toolkit_state_load_requests;
static int toolkit_state_restart_load_requests;

int toolkit_state_enabled(void) { return 1; }

void toolkit_state_request_save(void) { toolkit_state_save_requests++; }

void toolkit_state_request_load(void) { toolkit_state_load_requests++; }
void toolkit_state_request_restart_load(void) { toolkit_state_restart_load_requests++; }

/* toolkit_menu.c links the list fillers; this fixture never calls them. */
int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{
    (void)fps; (void)lines;
    return 0;
}

int toolkit_console_scrollback_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines)
{
    (void)lines; (void)max_lines;
    return 0;
}

int toolkit_console_submit_line(const char *line)
{
    (void)line;
    return 0;
}

static Ctx fake_context;

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

uint32_t guest_call(Ctx *context, uint32_t address, int argument_count, const uint32_t *arguments)
{
    (void)context; (void)address; (void)argument_count; (void)arguments;
    return 0;
}

uint32_t scratch_strdup_permanent(const char *text)
{
    (void)text;
    return 0;
}

uint32_t src_symbol_address(const char *function_name)
{
    (void)function_name;
    return 0;
}

static uint32_t harness_tick_ms;
uint32_t win32_tick_count(void)
{
    harness_tick_ms += 50u;
    return harness_tick_ms;
}

void AmmoList_Add(AmmoList *ammo_list, int weapon_id, int amount)
{
    (void)ammo_list; (void)weapon_id; (void)amount;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static const ToolkitMenuRow *row_for(ToolkitMenuScreen *screen, const char *label)
{
    for (int index = 0; index < screen->row_count; index++)
        if (strcmp(screen->rows[index].label, label) == 0)
            return &screen->rows[index];
    return NULL;
}

static void count_item(void *context, const char *label, int id)
{
    (void)label; (void)id;
    *(int *)context += 1;
}

static int click_row(ToolkitMenuScreen *screen, const char *label)
{
    const ToolkitMenuRow *row = row_for(screen, label);
    if (!row)
        return -1;
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE)
        return toolkit_menu_set_toggle(row->identifier, !toolkit_menu_toggle_value(row->identifier));
    if (row->kind == TOOLKIT_MENU_ROW_LIST) {
        int count = 0;
        toolkit_menu_fill_list(row->identifier, count_item, &count);
        return count;
    }
    return toolkit_menu_run_action(row->identifier);
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    toolkit_cheats_reset();
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    check(root != NULL, "root Reversed Mods page exists");

    /* Every row the owner asked for is on the page, in order. */
    static const char *const labels[] = {
        "Health", "Ammo", "Magz", "Anaconda Ammo", "Alarm", "Camera",
        "Slow Motion", "FPS Limit",
        "Weather", "Jump", "Speed", "Teleport", "Teleport X", "Teleport Y",
        "Teleport Z",
        "Weapon", "Ammo Amount", "Add Weapon", "Reset All", "Debug Overlay",
        "Console", "Game State", "Resume"
    };
    for (int index = 0; index < 23; index++) {
        check(root && index < root->row_count &&
                  strcmp(root->rows[index].label, labels[index]) == 0,
              labels[index]);
    }

    /* Clicking the Health row flips the gate HumanPlayer_CheckDeath reads. */
    check(igi_health_mode() == 0, "health mode starts off");
    check(click_row(root, "Health") == 1 && igi_health_mode() == 1,
          "Health row enables the igi_health_mode gate");
    check(click_row(root, "Health") == 1 && igi_health_mode() == 0,
          "Health row disables the igi_health_mode gate");

    /* Clicking Ammo flips the gate the weapon bodies read. */
    check(igi_ammo_mode() == 0, "unlimited ammo starts off");
    check(click_row(root, "Ammo") == 1 && igi_ammo_mode() == 1,
          "Ammo row enables the igi_ammo_mode gate");
    check(click_row(root, "Ammo") == 1 && igi_ammo_mode() == 0,
          "Ammo row disables the igi_ammo_mode gate");

    /* Clicking Magz flips the gate the clip counter reads. */
    check(igi_magz_mode() == 0, "magz unlimited starts off");
    check(click_row(root, "Magz") == 1 && igi_magz_mode() == 1,
          "Magz row enables the igi_magz_mode gate");
    check(click_row(root, "Magz") == 1 && igi_magz_mode() == 0,
          "Magz row disables the igi_magz_mode gate");

    /* Clicking Anaconda Ammo flips the gate the ammo-pool mapping reads. */
    check(igi_anaconda_ammo_fix() == 0, "Anaconda ammo fix starts off");
    check(click_row(root, "Anaconda Ammo") == 1 && igi_anaconda_ammo_fix() == 1,
          "Anaconda Ammo row enables the igi_anaconda_ammo_fix gate");
    check(click_row(root, "Anaconda Ammo") == 1 && igi_anaconda_ammo_fix() == 0,
          "Anaconda Ammo row disables the igi_anaconda_ammo_fix gate");

    /* Clicking Alarm / Camera flips the gates the alarm and camera bodies read. */
    check(igi_alarm_mode() == 1, "alarm starts on (retail)");
    check(click_row(root, "Alarm") == 1 && igi_alarm_mode() == 0,
          "Alarm row disables the igi_alarm_mode gate");
    check(click_row(root, "Alarm") == 1 && igi_alarm_mode() == 1,
          "Alarm row restores the igi_alarm_mode gate");
    check(igi_scamera_mode() == 1, "camera starts on (retail)");
    check(click_row(root, "Camera") == 1 && igi_scamera_mode() == 0,
          "Camera row disables the igi_scamera_mode gate");
    check(click_row(root, "Camera") == 1 && igi_scamera_mode() == 1,
          "Camera row restores the igi_scamera_mode gate");

    /* The Game State page carries the save and restart-then-load rows. */
    ToolkitMenuScreen *experimental =
        toolkit_menu_find_screen(toolkit_menu_experimental_screen_id());
    check(experimental != NULL, "Game State page exists");
    check(experimental != NULL && row_for(experimental, "Save Game") != NULL,
          "Game State page has a Save Game row");
    check(experimental != NULL && row_for(experimental, "Load Game") != NULL,
          "Game State page has a Load Game row");
    check(experimental != NULL && click_row(experimental, "Save Game") == 1 &&
              toolkit_state_save_requests == 1,
          "Save Game row requests a save");
    check(experimental != NULL && click_row(experimental, "Load Game") == 1 &&
              toolkit_state_restart_load_requests == 1,
          "Load Game row requests a restart-then-load");

    /* The Slow Motion % row accepts any percentage 1..100. */
    check(igi_slow_ms(1000u) == 1000u, "slow motion starts at 100%");
    check(toolkit_menu_set_slow_percent(75) == 75 && igi_slow_ms(1000u) == 750u,
          "Slow Motion row selects 75%");
    check(toolkit_menu_set_slow_percent(50) == 50 && igi_slow_ms(1000u) == 500u,
          "Slow Motion row selects 50%");
    check(toolkit_menu_set_slow_percent(1) == 1 && igi_slow_ms(1000u) == 10u,
          "Slow Motion row selects 1%");
    check(toolkit_menu_set_slow_percent(100) == 100 && igi_slow_ms(1000u) == 1000u,
          "Slow Motion row restores 100%");
    check(toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP) == 95 &&
              igi_slow_ms(1000u) == 950u,
          "Slow Motion strip steps down by 5%");
    check(toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP) == 90 &&
              igi_slow_ms(1000u) == 900u,
          "Slow Motion strip steps down again");
    for (int step = 0; step < 30; step++)
        toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP);
    check(toolkit_cheat_slow_percent() == 1 && igi_slow_ms(1000u) == 10u,
          "Slow Motion strip clamps at 1%");
    toolkit_menu_step_slow_motion(TOOLKIT_MENU_SLOW_STEP);
    check(toolkit_cheat_slow_percent() == 6 && igi_slow_ms(1000u) == 60u,
          "Slow Motion strip steps up from the clamp");
    for (int step = 0; step < 30; step++)
        toolkit_menu_step_slow_motion(TOOLKIT_MENU_SLOW_STEP);
    check(toolkit_cheat_slow_percent() == 100 && igi_slow_ms(1000u) == 1000u,
          "Slow Motion strip clamps at 100%");
    toolkit_menu_set_slow_percent(50);
    check(igi_slow_ms(1u) == 1u, "a slowed 1 ms tick still advances");

    /* FPS Limit strip cycles 30 / 60 / 120 / 240 and resets to 30. */
    check(toolkit_menu_fps_limit() == 30, "FPS Limit starts at 30");
    check(toolkit_menu_step_fps(1) == 60, "FPS Limit steps up to 60");
    check(toolkit_menu_step_fps(1) == 120, "FPS Limit steps up to 120");
    check(toolkit_menu_step_fps(1) == 240, "FPS Limit steps up to 240");
    check(toolkit_menu_step_fps(1) == 30, "FPS Limit wraps back to 30");
    check(toolkit_menu_step_fps(-1) == 240, "FPS Limit steps down to 240");
    toolkit_menu_set_fps_limit(120);
    check(toolkit_menu_fps_limit() == 120, "FPS Limit selects 120");

    /* The Teleport Target row sets the coordinate; Teleport arms igi_teleport_take. */
    check(toolkit_menu_set_teleport_text("40.5 12 -8.25") == 1,
          "the Teleport Target text parses three coordinates");
    check(click_row(root, "Teleport") == 1, "Teleport row runs");
    double x = 0.0, y = 0.0, z = 0.0;
    check(igi_teleport_take(&x, &y, &z) == 1, "Teleport row arms the igi_teleport_take gate");
    check(x == 40.5 && y == 12.0 && z == -8.25,
          "the teleport take carries the coordinate set from the menu");

    /* Add Weapon arms the player grant. */
    check(toolkit_cheat_weapon_pending() == 0, "no weapon grant is pending at start");
    check(click_row(root, "Add Weapon") == 1 && toolkit_cheat_weapon_pending() == 1,
          "Add Weapon row arms the grant");

    /* Reset All returns every gate to stock. */
    click_row(root, "Health");
    click_row(root, "Ammo");
    click_row(root, "Anaconda Ammo");
    toolkit_menu_set_slow_percent(50);
    click_row(root, "Add Weapon");
    check(click_row(root, "Reset All") == 1, "Reset All row runs");
    check(igi_health_mode() == 0 && igi_ammo_mode() == 0 &&
              igi_anaconda_ammo_fix() == 0 && igi_slow_ms(1000u) == 1000u &&
              toolkit_cheat_weapon_pending() == 0 &&
              toolkit_menu_fps_limit() == 30 &&
              igi_teleport_take(&x, &y, &z) == 0,
          "Reset All clears every gate and setting the recovered bodies read");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit mods checks passed\n");
    return 0;
}
"""


def test_ammo_and_magz_gates_in_recovered_bodies() -> None:
    """Ammo drives the retail unlimited-ammo native; Magz tops up only the magazine."""
    active_body = (ROOT / "src/core/Game_GetPlayer.c").read_text()
    assert "igi_magz_mode()" in active_body
    assert "igi_ammo_mode()" in active_body
    assert "0x00410360u" in active_body
    assert "globalData_0056e214" in active_body
    for relative in (
        "src/human/HumanPlayer_UpdateWeaponInput.c",
        "src/weapon/Gun_FireHandler.c",
    ):
        body = (ROOT / relative).read_text()
        assert "igi_magz_mode()" in body, relative
        assert "igi_ammo_mode()" not in body, relative
    reload_body = (ROOT / "src/weapon/Gun_Reload.c").read_text()
    assert "igi_magz_mode()" in reload_body and "igi_ammo_mode()" in reload_body


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_recovered_native_gates_from_menu_rows(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_mods_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_mods_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit mods checks passed" in proc.stdout
