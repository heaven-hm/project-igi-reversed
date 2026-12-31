"""Reversed Mods - one focused automated check per mod and menu action.

The live smoke (``scripts/mods_menu_smoke.py``) exercises the real game window;
these host-compiled checks pin the menu model behind each row so a refactor that
breaks a single mod fails a named test.  Every mod is asserted against the
recovered C gate the game body reads:

* Health Mode        -> ``igi_health_mode()``
* Unlimited Ammo  -> ``igi_ammo_mode()``
* Anaconda Ammo   -> ``igi_anaconda_ammo_fix()``
* Slow Motion     -> ``igi_slow_ms()``
* Teleport X/Y/Z  -> per-axis input text and ``igi_teleport_take()``
* Weapon Spawn    -> ``toolkit_cheat_weapon_pending()`` / ``toolkit_cheat_weapon_take()``
* Reset All       -> every gate back to stock
* Debug Overlay / Console / Back / Resume / menu rows -> request/leave callbacks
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
char g_game_dir[1024];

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
int toolkit_state_enabled(void) { return 1; }
void toolkit_state_request_save(void) {}
void toolkit_state_request_load(void) {}
void toolkit_state_request_restart_load(void) {}

/* toolkit_menu.c links the list fillers and console submit; this fixture only
 * drives the menu model, the console module has its own harness. */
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

Game *Game_Get(void)
{
    return NULL;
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
static int leave_count;

static void capture_request(int screen_id)
{
    requested_screen = screen_id;
}

static void capture_leave(void)
{
    leave_count++;
}

static void check_rows(ToolkitMenuScreen *root, ToolkitMenuScreen *overlay,
                       ToolkitMenuScreen *console_screen)
{
    static const char *const root_labels[] = {
        "Health", "Ammo", "Magz", "Anaconda Ammo", "Alarm", "Camera",
        "Slow Motion", "FPS Limit",
        "Weather", "Jump", "Speed", "Teleport", "Teleport X", "Teleport Y",
        "Teleport Z",
        "Weapon", "Ammo Amount", "Add Weapon", "Reset All", "Debug Overlay",
        "Console", "Game State", "Resume"
    };
    check(root != NULL, "root Reversed Mods page exists");
    if (!root)
        return;
    check(root->row_count == 23, "root page has twenty-three rows");
    for (int index = 0; index < 23; index++) {
        check(index < root->row_count &&
                  strcmp(root->rows[index].label, root_labels[index]) == 0,
              root_labels[index]);
    }
    check(overlay != NULL && overlay->row_count == 5, "Debug Overlay page has five rows");
    static const char *const overlay_labels[] = {
        "Debug Overlay", "Style", "Console", "Back", "Resume"
    };
    for (int index = 0; index < 5 && overlay; index++) {
        check(index < overlay->row_count &&
                  strcmp(overlay->rows[index].label, overlay_labels[index]) == 0,
              overlay_labels[index]);
    }
    check(console_screen != NULL && console_screen->row_count == 9 &&
              console_screen->rows[0].kind == TOOLKIT_MENU_ROW_LABEL &&
              console_screen->rows[7].kind == TOOLKIT_MENU_ROW_LABEL &&
              strcmp(console_screen->rows[8].label, "Command") == 0,
          "Console page holds eight history frames and the command input row");
    ToolkitMenuScreen *experimental =
        toolkit_menu_find_screen(toolkit_menu_experimental_screen_id());
    check(experimental != NULL && experimental->row_count == 4,
          "Game State page has four rows");
    static const char *const experimental_labels[] = {
        "Save Game", "Load Game", "Back", "Resume"
    };
    for (int index = 0; index < 4 && experimental; index++) {
        check(index < experimental->row_count &&
                  strcmp(experimental->rows[index].label, experimental_labels[index]) == 0,
              experimental_labels[index]);
    }
}

static void check_health(ToolkitMenuScreen *root)
{
    check(igi_health_mode() == 0, "health mode starts off");
    check(click_named(root, "Health") == 1 && igi_health_mode() == 1,
          "Health row enables the igi_health_mode gate");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_HEALTH) == 1,
          "Health toggle shows on");
    check(click_named(root, "Health") == 1 && igi_health_mode() == 0,
          "Health row disables the igi_health_mode gate");
}

static void check_ammo(ToolkitMenuScreen *root)
{
    check(igi_ammo_mode() == 0, "unlimited ammo starts off");
    check(click_named(root, "Ammo") == 1 && igi_ammo_mode() == 1,
          "Ammo row enables the igi_ammo_mode gate");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_AMMO) == 1,
          "Ammo toggle shows on");
    check(click_named(root, "Ammo") == 1 && igi_ammo_mode() == 0,
          "Ammo row disables the igi_ammo_mode gate");
    check(igi_magz_mode() == 0, "magz unlimited starts off");
    check(click_named(root, "Magz") == 1 && igi_magz_mode() == 1,
          "Magz row enables the igi_magz_mode gate");
    check(click_named(root, "Magz") == 1 && igi_magz_mode() == 0,
          "Magz row disables the igi_magz_mode gate");
    check(igi_anaconda_ammo_fix() == 0, "the Anaconda ammo fix starts off");
    check(click_named(root, "Anaconda Ammo") == 1 && igi_anaconda_ammo_fix() == 1,
          "Anaconda Ammo row enables the igi_anaconda_ammo_fix gate");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ANACONDA) == 1,
          "Anaconda Ammo toggle shows on");
    check(click_named(root, "Anaconda Ammo") == 1 && igi_anaconda_ammo_fix() == 0,
          "Anaconda Ammo row disables the igi_anaconda_ammo_fix gate");
}

static void check_alarm_camera(ToolkitMenuScreen *root)
{
    check(igi_alarm_mode() == 1, "alarm starts on (retail)");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ALARM) == 1,
          "Alarm toggle shows on");
    check(click_named(root, "Alarm") == 1 && igi_alarm_mode() == 0,
          "Alarm row turns the igi_alarm_mode gate off");
    check(click_named(root, "Alarm") == 1 && igi_alarm_mode() == 1,
          "Alarm row turns the igi_alarm_mode gate back on");
    check(igi_scamera_mode() == 1, "camera starts on (retail)");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_CAMERA) == 1,
          "Camera toggle shows on");
    check(click_named(root, "Camera") == 1 && igi_scamera_mode() == 0,
          "Camera row turns the igi_scamera_mode gate off");
    check(click_named(root, "Camera") == 1 && igi_scamera_mode() == 1,
          "Camera row turns the igi_scamera_mode gate back on");
}

static void check_slow(ToolkitMenuScreen *root)
{
    check(igi_slow_ms(1000u) == 1000u, "slow motion starts at 100%");
    check(toolkit_menu_set_slow_percent(75) == 75 && igi_slow_ms(1000u) == 750u,
          "Slow Motion row selects 75%");
    check(toolkit_menu_set_slow_percent(50) == 50 && igi_slow_ms(1000u) == 500u,
          "Slow Motion row selects 50%");
    check(toolkit_menu_set_slow_percent(25) == 25 && igi_slow_ms(1000u) == 250u,
          "Slow Motion row selects 25%");
    check(toolkit_menu_set_slow_percent(100) == 100 && igi_slow_ms(1000u) == 1000u,
          "Slow Motion row restores 100%");
    check(toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP) == 95 &&
              igi_slow_ms(1000u) == 950u,
          "Slow Motion strip steps down by 5%");
    for (int step = 0; step < 30; step++)
        toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP);
    check(toolkit_cheat_slow_percent() == 1 && igi_slow_ms(1000u) == 10u,
          "Slow Motion strip clamps at 1%");
    for (int step = 0; step < 30; step++)
        toolkit_menu_step_slow_motion(TOOLKIT_MENU_SLOW_STEP);
    check(toolkit_cheat_slow_percent() == 100 && igi_slow_ms(1000u) == 1000u,
          "Slow Motion strip clamps at 100%");
}

static void check_teleport(ToolkitMenuScreen *root)
{
    double x = 0.0, y = 0.0, z = 0.0;
    check(click_named(root, "Teleport") == 0, "Teleport refuses to arm without all axes");
    check(igi_teleport_take(&x, &y, &z) == 0, "an unarmed Teleport leaves the gate off");
    check(toolkit_menu_set_teleport_axis_text(0, "12.5") == 1,
          "Teleport X row accepts a decimal");
    check(toolkit_menu_set_teleport_axis_text(1, "nope") == 0,
          "Teleport Y row rejects non-numeric text");
    check(click_named(root, "Teleport") == 0, "Teleport still refuses with two axes missing");
    check(toolkit_menu_set_teleport_axis_text(1, "-3") == 1,
          "Teleport Y row accepts a negative value");
    check(click_named(root, "Teleport") == 0, "Teleport still refuses with Z missing");
    check(toolkit_menu_set_teleport_axis_text(2, "7.25") == 1,
          "Teleport Z row accepts a decimal");
    check(click_named(root, "Teleport") == 1, "Teleport row arms all three input axes");
    check(igi_teleport_take(&x, &y, &z) == 1,
          "Teleport row arms the igi_teleport_take gate");
    check(x == 12.5 && y == -3.0 && z == 7.25,
          "the teleport take carries the values typed into Teleport X/Y/Z");
    check(igi_teleport_take(&x, &y, &z) == 0, "the armed teleport is consumed once");
    toolkit_menu_clear_teleport_state();
    check(toolkit_menu_teleport_axis_entered() == 0 &&
              click_named(root, "Teleport") == 0,
          "clearing teleport state lets the menu prefill the loaded position again");
}

static void check_weapon(ToolkitMenuScreen *root)
{
    int weapon_id = 0;
    int amount = 0;
    check(toolkit_cheat_weapon_pending() == 0, "no weapon grant is pending at start");
    check(click_named(root, "Add Weapon") == 1 && toolkit_cheat_weapon_pending() == 1,
          "Add Weapon row arms the grant");
    check(toolkit_cheat_weapon_take(&weapon_id, &amount) == 1,
          "the weapon grant can be taken by the player body");
    check(weapon_id == 1 && amount == 100, "Add Weapon grants weapon 1 (+100)");
    check(toolkit_cheat_weapon_pending() == 0, "the weapon grant is consumed once");
    check(click_named(root, "Add Weapon") == 1 && toolkit_cheat_weapon_pending() == 1,
          "Add Weapon re-arms the grant");
    ToolkitMenuScreen *overlay_page =
        toolkit_menu_find_screen(toolkit_menu_overlay_screen_id());
    check(overlay_page && overlay_page->rows[1].kind == TOOLKIT_MENU_ROW_STRIP &&
              overlay_page->rows[1].identifier == TOOLKIT_MENU_STRIP_OVERLAY_MODE,
          "Style row is the Status/Dialogue mode selector");
    check(toolkit_menu_step_overlay_mode(1) == 1 && toolkit_menu_overlay_mode() == 1,
          "Style step selects the Status mode");
    check(toolkit_menu_step_overlay_mode(1) == 0 && toolkit_menu_overlay_mode() == 0,
          "Style step returns to the Dialogue mode");
}

static void check_reset(ToolkitMenuScreen *root)
{
    double x = 0.0, y = 0.0, z = 0.0;
    check(click_named(root, "Health") == 1, "Health on before reset");
    check(click_named(root, "Ammo") == 1, "Ammo on before reset");
    check(click_named(root, "Anaconda Ammo") == 1, "Anaconda Ammo on before reset");
    check(toolkit_menu_set_slow_percent(75) == 75, "Slow Motion 75% before reset");
    check(toolkit_menu_set_teleport_axis_text(0, "1") == 1 &&
              toolkit_menu_set_teleport_axis_text(1, "2") == 1 &&
              toolkit_menu_set_teleport_axis_text(2, "3") == 1,
          "Teleport X/Y/Z set before reset");
    check(click_named(root, "Teleport") == 1, "Teleport armed before reset");
    check(click_named(root, "Add Weapon") == 1, "Add Weapon armed before reset");
    check(click_named(root, "Reset All") == 1, "Reset All row runs");
    check(igi_health_mode() == 0 && igi_ammo_mode() == 0 &&
              igi_anaconda_ammo_fix() == 0 && igi_slow_ms(1000u) == 1000u,
          "Reset All clears the toggles and slow motion");
    check(toolkit_cheat_weapon_pending() == 0, "Reset All clears the weapon grant");
    check(igi_teleport_take(&x, &y, &z) == 0, "Reset All clears the teleport request");
    check(click_named(root, "Teleport") == 0, "Reset All clears the teleport target");
    check(toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_HEALTH) == 0 &&
              toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_AMMO) == 0 &&
              toolkit_menu_toggle_value(TOOLKIT_MENU_TOGGLE_ANACONDA) == 0,
          "Reset All clears the menu toggle widgets");
    check(igi_alarm_mode() == 1 && igi_scamera_mode() == 1,
          "Reset All restores the alarm and camera gates to retail");
}

static void check_navigation(ToolkitMenuScreen *root, ToolkitMenuScreen *overlay)
{
    toolkit_menu_set_request_handler(capture_request);
    toolkit_menu_set_leave_handler(capture_leave);
    requested_screen = 0;
    leave_count = 0;
    check(toolkit_menu_overlay_active() == 0, "live overlay starts off");
    check(click_named(root, "Debug Overlay") == 1 && toolkit_menu_overlay_active() == 1 &&
              requested_screen == 0,
          "Debug Overlay row toggles the live overlay on");
    check(click_named(root, "Debug Overlay") == 1 && toolkit_menu_overlay_active() == 0 &&
              requested_screen == 0,
          "Debug Overlay row toggles the live overlay off");
    check(click_named(root, "Console") == 1 &&
              requested_screen == toolkit_menu_console_screen_id(),
          "Console row requests the Console page");
    check(click_named(overlay, "Console") == 1 &&
              requested_screen == toolkit_menu_console_screen_id(),
          "the Debug Overlay page Console row requests the Console page");
    check(click_named(overlay, "Back") == 1 &&
              requested_screen == toolkit_menu_root_screen_id(),
          "the Debug Overlay page Back row requests the root page");
    check(click_named(overlay, "Resume") == 1 && leave_count == 1,
          "the Debug Overlay page Resume row leaves the menu");
    check(click_named(root, "Resume") == 1 && leave_count == 2,
          "the root Resume row leaves the menu");
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    const char *mode = argv[1];
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    toolkit_cheats_reset();
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    ToolkitMenuScreen *root = toolkit_menu_find_screen(toolkit_menu_root_screen_id());
    ToolkitMenuScreen *overlay = toolkit_menu_find_screen(toolkit_menu_overlay_screen_id());
    ToolkitMenuScreen *console_screen = toolkit_menu_find_screen(toolkit_menu_console_screen_id());

    if (strcmp(mode, "rows") == 0) {
        check_rows(root, overlay, console_screen);
    } else if (strcmp(mode, "health") == 0) {
        check_health(root);
    } else if (strcmp(mode, "ammo") == 0) {
        check_ammo(root);
    } else if (strcmp(mode, "alarmcamera") == 0) {
        check_alarm_camera(root);
    } else if (strcmp(mode, "slow") == 0) {
        check_slow(root);
    } else if (strcmp(mode, "teleport") == 0) {
        check_teleport(root);
    } else if (strcmp(mode, "weapon") == 0) {
        check_weapon(root);
    } else if (strcmp(mode, "reset") == 0) {
        check_reset(root);
    } else if (strcmp(mode, "navigation") == 0) {
        check_navigation(root, overlay);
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
    printf("mods feature '%s' checks passed\n", mode);
    return 0;
}
"""


@pytest.fixture(scope="module")
def mods_harness(tmp_path_factory: pytest.TempPathFactory) -> Path:
    if shutil.which("cc") is None:
        pytest.skip("no host C compiler")
    directory = tmp_path_factory.mktemp("mods_features")
    source = directory / "mods_features_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = directory / "mods_features_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_menu.c"),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'src'}",
        ],
        check=True,
    )
    return binary


@pytest.mark.parametrize(
    "mode",
    ["rows", "health", "ammo", "alarmcamera", "slow", "teleport", "weapon", "reset", "navigation"],
)
def test_mods_feature_coverage(mods_harness: Path, mode: str) -> None:
    proc = subprocess.run([str(mods_harness), mode], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert f"mods feature '{mode}' checks passed" in proc.stdout
