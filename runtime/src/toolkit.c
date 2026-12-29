/* Reversed Mods - Code below here updated to add mods to original game: debug overlay state and formatting. */
#include "toolkit.h"
#include "runtime.h"
#include "../../src/qtask/qtask.h"
#include "../../src/human/human.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#if defined(_WIN32)
#include <direct.h>
#include <sys/stat.h>
#else
#include <sys/stat.h>
#endif

static int toolkit_overlay_shown;
static int toolkit_capture_pending;
static uint32_t toolkit_player_entity;
static int toolkit_player_valid;
static char toolkit_player_mode[16];

static uint64_t toolkit_native_total;
static uint32_t toolkit_last_native_address;
static char toolkit_last_native_name[32];
static uint64_t toolkit_window_calls;
static uint64_t toolkit_window_start_ms;
static unsigned toolkit_native_rate;

/* Standard C clock(): available on every host under -std=c11 without a POSIX
 * feature macro (clock_gettime is hidden by strict c11 on glibc and absent from
 * MinGW).  The ticker rate is measured over one-second windows of this clock,
 * which is processor time here and advances as the game loop runs. */
static uint64_t toolkit_now_ms(void)
{
    clock_t ticks = clock();
    if (ticks == (clock_t)-1)
        return 0;
    return (uint64_t)((double)ticks * 1000.0 / (double)CLOCKS_PER_SEC);
}

int toolkit_enabled(void)
{
    return g_rt_config.toolkit_enabled;
}

int toolkit_overlay_enabled(void)
{
    return g_rt_config.toolkit_enabled && g_rt_config.toolkit_overlay;
}

int toolkit_overlay_visible(void)
{
    return toolkit_overlay_enabled() && toolkit_overlay_shown;
}

void toolkit_overlay_set_visible(int visible)
{
    toolkit_overlay_shown = visible != 0;
}

void toolkit_overlay_toggle(void)
{
    toolkit_overlay_shown = !toolkit_overlay_shown;
    rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "toolkit: overlay %s",
               toolkit_overlay_shown ? "shown" : "hidden");
}

uint8_t toolkit_overlay_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_overlay_key, "F9");
}

uint8_t toolkit_capture_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_capture_key, "F12");
}

void toolkit_init(void)
{
    toolkit_overlay_shown = g_rt_config.toolkit_overlay != 0;
    toolkit_player_entity = 0;
    toolkit_player_valid = 0;
    toolkit_player_mode[0] = '\0';
    __atomic_store_n(&toolkit_native_total, 0u, __ATOMIC_RELAXED);
    __atomic_store_n(&toolkit_last_native_address, 0u, __ATOMIC_RELAXED);
    toolkit_last_native_name[0] = '\0';
    toolkit_window_calls = 0;
    toolkit_window_start_ms = toolkit_now_ms();
    toolkit_native_rate = 0;
    __atomic_store_n(&toolkit_capture_pending, 0, __ATOMIC_RELAXED);
}

void toolkit_overlay_note_player(uint32_t entity, const char *mode)
{
    if (!toolkit_overlay_enabled())
        return;
    if (entity) {
        if (entity != toolkit_player_entity) {
            toolkit_player_entity = entity;
            toolkit_player_valid = 1;
            toolkit_player_mode[0] = '\0';
        }
        if (mode && *mode)
            snprintf(toolkit_player_mode, sizeof(toolkit_player_mode), "%s", mode);
    }
}

void toolkit_overlay_note_native(uint32_t address, const char *name)
{
    __atomic_add_fetch(&toolkit_native_total, 1u, __ATOMIC_RELAXED);
    __atomic_store_n(&toolkit_last_native_address, address, __ATOMIC_RELAXED);
    if (name && *name && strcmp(toolkit_last_native_name, name) != 0)
        snprintf(toolkit_last_native_name, sizeof(toolkit_last_native_name), "%s", name);
}

uint64_t toolkit_native_call_count(void)
{
    return __atomic_load_n(&toolkit_native_total, __ATOMIC_RELAXED);
}

/* Copy `text` for the overlay glyph set: upper-case letters, digits and dots
 * are drawable, an underscore becomes a space so names stay readable. */
static void toolkit_glyph_text(char *out, size_t out_size, const char *text)
{
    size_t used = 0;
    for (const char *cursor = text; cursor && *cursor && used + 1u < out_size; cursor++) {
        unsigned char character = (unsigned char)*cursor;
        if (character == '_' || character == '-')
            character = ' ';
        out[used++] = (char)toupper(character);
    }
    out[used] = '\0';
}

int toolkit_overlay_format(const ToolkitOverlayFrame *frame,
                           char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{
    memset(lines, 0, (size_t)TOOLKIT_OVERLAY_LINES * TOOLKIT_OVERLAY_CHARS);
    int used = 0;
    snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "FPS %.1f", frame->fps);
    if (frame->has_player) {
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "POS %.1f %.1f %.1f", frame->player_x,
                 frame->player_y, frame->player_z);
        char mode[16];
        toolkit_glyph_text(mode, sizeof(mode), frame->player_mode[0] ? frame->player_mode : "?");
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "STATE %08X BODY %u MODE %s",
                 frame->player_state, frame->player_body, mode);
    } else {
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "POS -");
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "STATE -");
    }
    snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "TASKS %d", frame->task_count);
    char native_name[32];
    toolkit_glyph_text(native_name, sizeof(native_name), frame->last_native);
    if (native_name[0])
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "NATIVE %llu %u/S %s",
                 (unsigned long long)frame->native_calls, frame->native_calls_per_second,
                 native_name);
    else
        snprintf(lines[used++], TOOLKIT_OVERLAY_CHARS, "NATIVE %llu %u/S",
                 (unsigned long long)frame->native_calls, frame->native_calls_per_second);
    return used;
}

/* Calls per second over a one-second window; sampled when the overlay renders. */
static unsigned toolkit_take_native_rate(uint64_t now_ms)
{
    uint64_t total = toolkit_native_call_count();
    if (now_ms < toolkit_window_start_ms || now_ms - toolkit_window_start_ms < 1000u)
        return toolkit_native_rate;
    uint64_t elapsed = now_ms - toolkit_window_start_ms;
    uint64_t calls = total - toolkit_window_calls;
    if (!elapsed)
        elapsed = 1000u;
    toolkit_native_rate = (unsigned)((calls * 1000u) / elapsed);
    toolkit_window_calls = total;
    toolkit_window_start_ms = now_ms;
    return toolkit_native_rate;
}

int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS])
{
    ToolkitOverlayFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.fps = fps;
    frame.native_calls = toolkit_native_call_count();
    frame.native_calls_per_second = toolkit_take_native_rate(toolkit_now_ms());
    snprintf(frame.last_native, sizeof(frame.last_native), "%s", toolkit_last_native_name);

    frame.task_count = Task_GetCount();
    if (toolkit_player_valid && toolkit_player_entity) {
        double eye_position[4] = {0.0, 0.0, 0.0, 0.0};
        if (toolkit_player_entity >= 0x10000u &&
            toolkit_player_entity + sizeof(Human) <= g_guest_mem_size) {
            Human_GetEyePos(eye_position, (Human *)(uintptr_t)toolkit_player_entity);
            double position_x = eye_position[0];
            double position_y = eye_position[1];
            double position_z = eye_position[2];
            uint32_t state = (uint32_t)Human_GetState((Human *)(uintptr_t)toolkit_player_entity);
            uint8_t body = (uint8_t)Human_IsCrouching((Human *)(uintptr_t)toolkit_player_entity);
            frame.has_player = 1;
            frame.player_x = position_x * TOOLKIT_POSITION_SCALE;
            frame.player_y = position_y * TOOLKIT_POSITION_SCALE;
            frame.player_z = position_z * TOOLKIT_POSITION_SCALE;
            frame.player_state = state;
            frame.player_body = body;
            snprintf(frame.player_mode, sizeof(frame.player_mode), "%s", toolkit_player_mode);
        }
    }
    return toolkit_overlay_format(&frame, lines);
}

/* ---- screenshot capture -------------------------------------------------- */

int toolkit_capture_enabled(void)
{
    return g_rt_config.toolkit_enabled && g_rt_config.toolkit_capture;
}

void toolkit_capture_request(void)
{
    __atomic_store_n(&toolkit_capture_pending, 1, __ATOMIC_RELEASE);
    rt_log_cat(RT_CAT_RENDER, RT_LOG_INFO, "toolkit-capture: screenshot requested");
}

int toolkit_capture_take_request(void)
{
    return __atomic_exchange_n(&toolkit_capture_pending, 0, __ATOMIC_ACQ_REL) != 0;
}

/* One directory deep: a missing capture_dir is created, a nested path must
 * already exist (the console's operator chooses the directory). */
static int toolkit_make_directory(const char *path)
{
#if defined(_WIN32)
    if (_mkdir(path) == 0)
        return 0;
#else
    if (mkdir(path, 0755) == 0)
        return 0;
#endif
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode) ? 0 : -1;
}

int toolkit_capture_path(char *buffer, size_t size, uint32_t frame_serial)
{
    if (!buffer || size == 0)
        return -1;
    const char *directory = g_rt_config.toolkit_capture_dir[0] ? g_rt_config.toolkit_capture_dir : ".";
    if (strcmp(directory, ".") != 0 && toolkit_make_directory(directory) != 0)
        return -1;
    int written = snprintf(buffer, size, "%s/toolkit_%06u.png", directory, frame_serial);
    return written > 0 && (size_t)written < size ? 0 : -1;
}
