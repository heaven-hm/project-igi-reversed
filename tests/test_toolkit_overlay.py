"""Reversed Mods - Code below here updated to add mods to original game debug overlay tests.

The overlay is a config-gated developer tool ([toolkit] in igi.ini).  These
tests compile the toolkit module with the host compiler and drive it headless:
the key toggle, the key-name match and the formatted lines are all exercised
without a game window, and the runtime gather is checked against a seeded
guest memory image holding the fields the player diagnostic hooks read.
"""
from __future__ import annotations

import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

#define TEST_TASK_COUNT_ADDRESS 0x00567C58u
#define TEST_HUMAN_POSITION_X 0x20u
#define TEST_HUMAN_POSITION_Y 0x28u
#define TEST_HUMAN_POSITION_Z 0x30u
#define TEST_HUMAN_STATE 0x2FCu
#define TEST_HUMAN_BODY 0x33Du

int Task_GetCount(void)
{
    return (int)RD32(TEST_TASK_COUNT_ADDRESS);
}

int Human_GetState(void *human)
{
    return (int)RD32((uint32_t)(uintptr_t)human + TEST_HUMAN_STATE);
}

char Human_IsCrouching(void *human)
{
    return (char)g_mem[(uint32_t)(uintptr_t)human + TEST_HUMAN_BODY];
}

void Human_GetEyePos(double *out, void *human)
{
    uint32_t address = (uint32_t)(uintptr_t)human;
    memcpy(&out[0], g_mem + address + TEST_HUMAN_POSITION_X, 8u);
    memcpy(&out[1], g_mem + address + TEST_HUMAN_POSITION_Y, 8u);
    memcpy(&out[2], g_mem + address + TEST_HUMAN_POSITION_Z, 8u);
    out[3] = 0.0;
}

void *Game_Get(void)
{
    return NULL;
}

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat;
    (void)sev;
    (void)fmt;
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static void check_line(char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS], int index,
                       const char *expected)
{
    if (strcmp(lines[index], expected) != 0) {
        printf("FAIL: line %d is '%s', expected '%s'\n", index, lines[index], expected);
        failures++;
    }
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;

    /* 1. Defaults: the toolkit is off and nothing is visible. */
    check(!toolkit_enabled(), "toolkit off by default");
    check(!toolkit_overlay_enabled(), "overlay off by default");
    check(!toolkit_overlay_visible(), "overlay hidden by default");
    toolkit_overlay_toggle();
    check(!toolkit_overlay_visible(), "toggle does nothing while the toolkit is off");
    toolkit_init();

    /* 2. Enabled: the overlay starts on and the key toggles it. */
    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_overlay = 1;
    toolkit_init();
    check(toolkit_enabled(), "toolkit enabled");
    check(toolkit_overlay_enabled(), "overlay enabled");
    check(toolkit_overlay_visible(), "overlay shown at start");
    toolkit_overlay_toggle();
    check(!toolkit_overlay_visible(), "first toggle hides the overlay");
    toolkit_overlay_toggle();
    check(toolkit_overlay_visible(), "second toggle shows the overlay");
    toolkit_overlay_set_visible(0);
    check(!toolkit_overlay_visible(), "set_visible(0) hides the overlay");
    toolkit_overlay_set_visible(1);
    check(toolkit_overlay_visible(), "set_visible(1) shows the overlay");

    /* 3. One toggle key: the configured overlay_key, F9 by default. */
    g_rt_config.toolkit_overlay_key[0] = '\0';
    check(toolkit_overlay_key_dik() == 0x43, "empty overlay key is F9");
    check(toolkit_overlay_key_dik() == 0x43, "the overlay toggle key is F9 only");
    check(toolkit_overlay_key_dik() != toolkit_capture_key_dik(), "capture key F12 is not the overlay key");
    snprintf(g_rt_config.toolkit_overlay_key, sizeof(g_rt_config.toolkit_overlay_key), "F12");
    check(toolkit_overlay_key_dik() == 0x58, "configured overlay key replaces F9");
    g_rt_config.toolkit_overlay_key[0] = '\0';
    check(rt_config_function_key_dik("F1", "F9") == 0x3B, "F1 maps to its DirectInput code");
    check(rt_config_function_key_dik("F8", "F9") == 0x42, "F8 maps to its DirectInput code");
    check(rt_config_function_key_dik("G", "F9") == 0, "non function keys have no DirectInput mapping");
    check(rt_config_function_key_dik("F13", "F9") == 0, "keys past F12 have no DirectInput mapping");

    /* 4. Formatting is pure: no player yet. */
    ToolkitOverlayFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.fps = 30.0;
    frame.task_count = 1234;
    frame.native_calls = 987654u;
    frame.native_calls_per_second = 321u;
    char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS];
    int count = toolkit_overlay_format(&frame, lines);
    check(count == 3, "three lines without a player");
    check_line(lines, 0, "FPS 30.0 TASKS 1234 NAT 321/S");
    check_line(lines, 1, "POS -");
    check_line(lines, 2, "STATE -");

    /* 5. Formatting with a player: lower-case mode and underscores are glyph-safe. */
    frame.has_player = 1;
    frame.player_x = 12.34;
    frame.player_y = -5.6;
    frame.player_z = 789.0;
    frame.player_state = 0x30u;
    frame.player_body = 2u;
    snprintf(frame.player_mode, sizeof(frame.player_mode), "run");
    snprintf(frame.last_native, sizeof(frame.last_native), "HumanPlayer_Update");
    count = toolkit_overlay_format(&frame, lines);
    check(count == 3, "three lines with a player");
    check_line(lines, 0, "FPS 30.0 TASKS 1234 NAT 321/S");
    check_line(lines, 1, "POS 12.3 -5.6 789.0");
    check_line(lines, 2, "STATE 00000030 BODY 2 MODE RUN");

    /* 6. Gather: the overlay reads the seeded guest fields. */
    uint32_t entity = 0x00200000u;
    double position[3] = { 4096.0, -8192.0, 12288.0 };
    uint32_t state = 0x30u;
    uint8_t body = 1u;
    uint32_t task_count = 77u;
    memcpy(g_mem + entity + TEST_HUMAN_POSITION_X, &position[0], 8);
    memcpy(g_mem + entity + TEST_HUMAN_POSITION_Y, &position[1], 8);
    memcpy(g_mem + entity + TEST_HUMAN_POSITION_Z, &position[2], 8);
    memcpy(g_mem + entity + TEST_HUMAN_STATE, &state, 4);
    memcpy(g_mem + entity + TEST_HUMAN_BODY, &body, 1);
    memcpy(g_mem + TEST_TASK_COUNT_ADDRESS, &task_count, 4);

    toolkit_init();
    toolkit_overlay_note_player(entity, "fall");
    toolkit_overlay_note_player(entity, NULL);
    toolkit_overlay_note_native(0x004109A0u, "HumanPlayer_Update");
    toolkit_overlay_note_native(0x004109A0u, "HumanPlayer_Update");
    check(toolkit_native_call_count() == 2u, "native ticker counts every call");
    count = toolkit_overlay_render(29.5, lines);
    check(count == 3, "gather writes three lines");
    check_line(lines, 0, "FPS 29.5 TASKS 77 NAT 0/S");
    check_line(lines, 1, "POS 1.0 -2.0 3.0");
    check_line(lines, 2, "STATE 00000030 BODY 1 MODE FALL");
    check(strstr(lines[0], "NAT ") != NULL, "native rate is shown");

    /* 7. A stale entity outside the image is not read: the player lines blank out. */
    toolkit_init();
    toolkit_overlay_note_player(0x5FFFFCu, "run");
    count = toolkit_overlay_render(30.0, lines);
    check_line(lines, 1, "POS -");
    check_line(lines, 2, "STATE -");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit overlay checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_overlay_state_format_and_gather(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_overlay_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_overlay_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit overlay checks passed" in proc.stdout


def _run_headless_config(tmp_path: Path, config_text: str, extra_env: dict[str, str] | None = None):
    from tests.emu import find_igi1_binary, find_retail_exe, verify_retail_sha256

    igi1 = find_igi1_binary()
    exe = find_retail_exe()
    verify_retail_sha256(exe)
    env = dict(os.environ)
    env.update({
        "IGI_EXE": str(exe),
        "IGI_DIR": str(tmp_path),
        "IGI_PATH": str(tmp_path),
        "IGI_HEADLESS": "1",
        "IGI_DIFFTEST": "list",
    })
    for key in list(env):
        if key.startswith(("IGI_TOOLKIT", "IGI_LOG_", "IGI_CONFIG")) or key == "IGI_EXEC_MODE":
            env.pop(key, None)
    if extra_env:
        env.update(extra_env)
    command = [str(igi1)]
    if config_text:
        config_file = tmp_path / "toolkit.ini"
        config_file.write_text(config_text)
        command.append(f"--config={config_file}")
    return subprocess.run(command, cwd=tmp_path, env=env, capture_output=True, text=True, timeout=20)


def test_toolkit_tasks_are_released_before_level_teardown() -> None:
    """Overlay HUD and weather tasks must not outlive their level task subtree.

    The crash after a level change was Task_Delete on a cached overlay message
    pointer whose level had already been deleted (Task_Unlink -> List_Remove).
    Level_Clear and the loading-screen start release them while their owner is
    alive, and every cached pointer is validated against the live task list
    before Task_Delete so a stale or reused task is never deleted.
    """
    level_clear = (ROOT / "src" / "core" / "Level_Clear.c").read_text()
    assert "igi_toolkit_release_level_tasks();" in level_clear
    assert level_clear.index("igi_toolkit_release_level_tasks();") < level_clear.index(
        "Task_DeleteChildren(")
    fixes = (ROOT / "runtime" / "src" / "igi_fixes.c").read_text()
    loading = fixes[fixes.index("static void loading_screen"):]
    loading = loading[:loading.index("\n}\n")]
    assert "toolkit_release_level_tasks();" in loading
    assert loading.index("toolkit_release_level_tasks();") < loading.index("loading screen: up")
    bridge = (ROOT / "runtime" / "src" / "toolkit_menu_game.c").read_text()
    release = bridge[bridge.index("void toolkit_release_level_tasks(void)"):]
    release = release[:release.index("\n}\n")]
    assert "toolkit_overlay_reset();" in release
    assert "toolkit_weather_level_reset();" in release
    overlay = bridge[bridge.index("static void toolkit_overlay_release(void)"):]
    overlay = overlay[:overlay.index("\n}\n")]
    assert "toolkit_overlay_owner" in overlay
    assert "Level_GetDynamic" in overlay
    assert "Task_Delete" in overlay
    assert "ToolkitMenu" in bridge or "toolkit_menu" in bridge
    cheats = (ROOT / "runtime" / "src" / "toolkit_cheats.c").read_text()
    assert "Task_Delete" not in cheats
    igi = (ROOT / "src" / "igi.h").read_text()
    assert "toolkit_release_level_tasks" in igi


def test_overlay_dialogue_draws_only_from_the_status_draw_pass() -> None:
    """StatusMessageScreen_GetMessage serves the HUD draw and the task update.

    The gate armed by the overlay tick must not draw through the
    StatusMessageScreen_UpdateLine call: that runs outside the frame's draw
    pass, so the text draw queues render nodes into the status screen scene
    after its RenderQueue_Init, the next Frame_Reset recycles their frame-arena
    memory, and Scene_DrawAll dispatches through the overwritten type field
    (null primitive handler crash).  Only the call site inside
    StatusMessageScreen_Draw may consume the pending flag and draw.
    """
    bridge = (ROOT / "runtime" / "src" / "toolkit_menu_game.c").read_text()
    guard = bridge[bridge.index("static int toolkit_overlay_in_status_draw"):]
    guard = guard[:guard.index("\n}\n")]
    assert "context->r[4]" in guard
    assert 'src_symbol_address("StatusMessageScreen_Draw")' in guard
    assert 'src_symbol_address("StatusMessageScreen_DrawLine")' in guard
    draw = bridge[bridge.index("void toolkit_overlay_draw_dialogue(void)"):]
    draw = draw[:draw.index("\n}\n")]
    assert "toolkit_overlay_in_status_draw(context)" in draw
    assert draw.index("toolkit_overlay_in_status_draw(context)") < draw.index(
        "toolkit_overlay_draw_pending = 0")
    assert draw.index("toolkit_overlay_in_status_draw(context)") < draw.index("guest_call(")


def test_toolkit_overlay_lives_in_the_game_menu() -> None:
    """The overlay is drawn through the game's StatusMessage HUD, not SDL."""
    renderer = (ROOT / "shim" / "src" / "render_gl.c").read_text()
    assert "static void toolkit_overlay_draw" not in renderer
    assert "toolkit_menu_overlay_active()" not in renderer
    bridge = (ROOT / "runtime" / "src" / "toolkit_menu_game.c").read_text()
    assert "StatusMessageShow" in bridge
    assert "toolkit_overlay_service" in bridge
    assert "StatusMessageScreen_Clear" not in bridge
    menu = (ROOT / "runtime" / "src" / "toolkit_menu.c").read_text()
    assert "toolkit_overlay_render" in menu
    assert "toolkit_menu_overlay_screen_id()" in menu
    header = (ROOT / "runtime" / "include" / "toolkit_menu.h").read_text()
    assert "Debug Overlay" in (ROOT / "runtime" / "src" / "toolkit_menu.c").read_text()
    assert "TOOLKIT_MENU_LIST_OVERLAY" in header


@pytest.mark.retail
def test_toolkit_config_is_parsed_and_off_by_default(tmp_path: Path) -> None:
    proc = _run_headless_config(tmp_path, "")
    assert proc.returncode == 0, proc.stderr
    assert "toolkit=0 overlay=0 overlay_key=''" in proc.stderr

    proc = _run_headless_config(tmp_path, "[toolkit]\nenabled = true\noverlay = true\noverlay_key = F12\n")
    assert proc.returncode == 0, proc.stderr
    assert "toolkit=1 overlay=1 overlay_key='F12'" in proc.stderr


@pytest.mark.retail
def test_toolkit_env_overrides_config(tmp_path: Path) -> None:
    proc = _run_headless_config(
        tmp_path,
        "[toolkit]\nenabled = false\noverlay = true\n",
        {"IGI_TOOLKIT": "1", "IGI_TOOLKIT_OVERLAY_KEY": "F10"},
    )
    assert proc.returncode == 0, proc.stderr
    assert "toolkit=1 overlay=1 overlay_key='F10'" in proc.stderr


@pytest.mark.retail
def test_toolkit_invalid_boolean_is_rejected(tmp_path: Path) -> None:
    proc = _run_headless_config(tmp_path, "[toolkit]\nenabled = maybe\n")
    assert proc.returncode == 2
    assert "invalid boolean 'maybe'" in proc.stderr
