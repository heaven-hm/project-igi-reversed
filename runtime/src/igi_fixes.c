/* Game-specific behaviour fixes applied through entry hooks (rt_probe) that the
 * recompiler inserts into the functions listed in tools/recomp/gen.py GAME_HOOKS. */
#include "igi_fixes.h"
#include "bench.h"
#include "runtime.h"
#include "tick_rate.h"
#include "tick_test.h"
#include "../../src/core/core.h"
#include "../../src/config/config.h"
#include "../../src/toolkit_guest.h"
#include "toolkit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t fix_read_u32(uint32_t address)
{
    uint32_t value = 0u;
    Guest_MemoryReadU32(address, &value);
    return value;
}

static void fix_write_u32(uint32_t address, uint32_t value)
{
    Guest_MemoryWriteU32(address, value);
}

/* ---- cutscene window ------------------------------------------------------
 * During an in-engine cutscene (the mission 1/2 ANYA fly-over briefing and the
 * end-of-mission scene) a UI window (render function 0x418970) sits in state 16.
 * Its render walks the window's embedded 2D queue node (window+0x266c), which in
 * the original game is empty while the scene plays. In the port that node still
 * holds the in-game menu's "Game Paused" screen (menusystem/ingamemenu.qvm): the
 * dark translucent fill and green gradient band (untextured) plus the "Game
 * Paused"/menu item glyphs (textured, font3.fnt), all drawn as pre-transformed
 * 2D over the letterboxed scene. None of this shows in the original game.
 *
 * The scene itself, the letterbox bars and the subtitle line are drawn through
 * other paths, so the whole 2D queue node of the cutscene window is suppressed
 * while it is in that state -- not just the untextured part, which left the menu
 * text visible. igi_skip_cutscene_2d() is the single authority; the draw backend
 * (shim/src/d3d7.c) calls it for every pre-transformed 2D draw. */

#define WINDOW_STATE_CUTSCENE 16u
#define WINDOW_STATE_GAMEPLAY 9u     /* the gameplay HUD window */
#define WINDOW_NODE_OFFSET 0x266Cu   /* 2D queue node embedded in the window */
#define NODE_STATE_OFFSET 0xCu       /* argument passed to the per-node setup */

/* Every menu window holds its focusable widgets as an inline array of object
 * pointers at window+0x3C, with the count at window+0xBC and the index of the
 * widget in focus at window+0xC0. Each widget keeps its screen rectangle at
 * +0x20 x, +0x24 y, +0x28 w, +0x2C h. */
#define WINDOW_WIDGETS 0x3Cu       /* inline array of widget object pointers */
#define WINDOW_WIDGET_COUNT 0xBCu  /* number of focusable widgets */
#define WINDOW_FOCUS_INDEX 0xC0u   /* index of the widget in focus */
#define WIDGET_X 0x20u
#define WIDGET_Y 0x24u
#define WIDGET_W 0x28u
#define WIDGET_H 0x2Cu
#define WIDGET_MAX 64u             /* a sane cap on a window's widget array */

static uint32_t cutscene_window;     /* window object seen in the cutscene state */
static uint32_t ui_window, ui_state = IGI_UI_NONE;   /* last UI window rendered and its state */
static uint32_t ui_frames;           /* frames presented since a UI window was last rendered */
static uint32_t flushing_state;      /* node state of the 2D queue entry being drawn */

int igi_skip_cutscene_2d(void)
{
    if (!cutscene_window || !flushing_state)
        return 0;
    if (flushing_state != cutscene_window + WINDOW_NODE_OFFSET + NODE_STATE_OFFSET)
        return 0;
    return fix_read_u32(cutscene_window + 0x28u) == WINDOW_STATE_CUTSCENE;
}

void igi_end_frame(void)
{
    flushing_state = 0;
    if (++ui_frames > 2u)
        ui_state = IGI_UI_NONE;   /* no UI window drawn lately (videos, loading) */
}

uint32_t igi_ui_state(void)
{
    return ui_state;
}

/* ---- saving the options ---------------------------------------------------
 * The game writes its settings (pc/config.qvm, via 0x405BD0 "LOCAL:config.qsc")
 * only at a normal exit; the options screens just change them in memory. This
 * port saves whenever a menu screen is left: the window leaves state 2
 * (screen active) for 6 (main menu screen closing) or 14 (in-game menu switching
 * screens). At most once every two seconds. */
#define WINDOW_STATE_ACTIVE 2u
uint32_t win32_tick_count(void);   /* shim/src/kernel32.c */

static void save_config(Ctx *c)
{
    static uint32_t last_ms;
    uint32_t now = win32_tick_count();
    if (last_ms && now - last_ms < 2000u)
        return;
    last_ms = now;
    const char *path = (const char *)string_LOCAL_config_qsc_005362f4;
    if (!path || strcmp(path, "LOCAL:config.qsc") != 0)
        return;   /* not the expected executable */
    uint32_t script_path = (uint32_t)((const uint8_t *)string_LOCAL_config_qsc_005362f4 - g_mem);
    uint32_t function_address = src_symbol_address("Config_Write");
    if (!script_path || !function_address)
        return;
    guest_call(c, function_address, 1, &script_path);
}

/* ---- idle time ------------------------------------------------------------
 * The main loop calls the scheduler (0x402260) over and over; a loop pass in
 * which it neither advanced the step counter ([*0x567C8C]+0x34) nor presented a
 * frame was spent waiting for the next fixed step. Benchmarks and the overlay
 * report busy time as frame time minus this. */
extern uint64_t g_idle_us;        /* shim/src/kernel32.c */
extern uint32_t g_frame_serial;   /* shim/src/render_gl.c: presented frames */
uint64_t win32_perf_counter(void);

static void scheduler_idle(void)
{
    static uint64_t last_us;
    static uint32_t last_steps, last_renders, last_frame;
    uint64_t now = win32_perf_counter();
    Flow *flow = Flow_Get();
    uint32_t g = flow ? igi_guest_addr(flow) : 0u;
    uint32_t steps = g ? fix_read_u32(g + 0x34u) : 0u;
    uint32_t renders = g ? fix_read_u32(g + 0x38u) : 0u;
    if (last_us && steps == last_steps && g_frame_serial == last_frame)
        g_idle_us += now - last_us;
    else if (last_us && bench_enabled())
        /* The previous pass ran an update ([+0x34]), a render ([+0x38]) or both. */
        bench_step((steps != last_steps ? BENCH_STEP_UPDATE : 0u) |
                   (renders != last_renders ? BENCH_STEP_RENDER : 0u), now - last_us);
    last_us = now;
    last_steps = steps;
    last_renders = renders;
    last_frame = g_frame_serial;
}

/* ---- loading screen -------------------------------------------------------
 * 0x48A440(steps) puts the loading screen up, 0x48A620(screen, n) advances its
 * progress bar by n steps and 0x48A5D0(screen) takes it down. Only logged here
 * (load times); the pictures reach the screen through the front buffer Blts
 * (shim/src/ddraw.c). */
static unsigned loading_screen_serial;

static void loading_screen(uint32_t func, uint32_t sp)
{
    static uint64_t start_us, last_us;
    static uint32_t done;
    uint64_t now = win32_perf_counter();
    if (func == 0x0048A440u) {
        start_us = last_us = now;
        done = 0;
        /* A level change starts its loading screen before the old level's
         * MenuManager/level tasks are torn down: release our overlay and
         * weather tasks first so they cannot outlive their owner. */
        toolkit_release_level_tasks();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "loading screen: up, %u steps", fix_read_u32(sp + 4u));
    } else if (func == 0x0048A620u) {
        done += fix_read_u32(sp + 8u);
        if (done > 0u)
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "loading screen: step %u after %.2f s (+%.2f s)", done, (double)(now - start_us) / 1e6,
                   (double)(now - last_us) / 1e6);
        last_us = now;
    } else if (start_us) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "loading screen: down after %.2f s", (double)(now - start_us) / 1e6);
        start_us = 0;
        loading_screen_serial++;
    }
}

unsigned rt_loading_screen_serial(void)
{
    return loading_screen_serial;
}

/* TEMP DIAGNOSTIC: dump the mission-select window so the ScrollListBox object,
 * its rect and its selected-index field can be found empirically. Enabled by
 * IGI_MISSION_DUMP=1. Removed before the final change. */
/* Automated mission selection: IGI_BENCH_MISSION=N sets the selected row of the
 * mission ScrollListBox before the benchmark presses Enter. */
static void bench_select_mission(uint32_t window)
{
    static int want = -2;
    if (want == -2) {
        const char *e = getenv("IGI_BENCH_MISSION");
        want = e ? atoi(e) : 0;
        if (want <= 1)
            want = 0;
    }
    if (!want)
        return;
    uint32_t lo = window > 0x20000u ? window - 0x20000u : 0x02000000u;
    uint32_t hi = window + 0x20000u;
    if (hi > 0x03000000u)
        hi = 0x03000000u;
    for (uint32_t a = lo & ~3u; a < hi; a += 4u) {
        if (fix_read_u32(a + 0x44u) != window)
            continue;
        int32_t x = (int32_t)fix_read_u32(a + 0x20u), w = (int32_t)fix_read_u32(a + 0x28u), h = (int32_t)fix_read_u32(a + 0x2Cu);
        if (x >= 130 && x <= 150 && w >= 150 && w <= 200 && h >= 200) {
            uint32_t count = fix_read_u32(a + 0x1254u);
            if (count && (uint32_t)want <= count) {
                uint32_t idx = (uint32_t)(want - 1);
                uint32_t item = fix_read_u32(a + 0x54u + idx * 0x48u);
                fix_write_u32(a + 0x129cu, idx);
                fix_write_u32(a + 0x12a0u, item);
                static uint32_t logged;
                if (logged != item) {
                    rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "bench: mission list box %08X count %u selected %u (item id %u)", a, count, idx, item);
                    logged = item;
                }
            }
            return;
        }
    }
}

static void mission_dump(uint32_t window)
{
    static int on = -1;
    if (on < 0)
        on = getenv("IGI_MISSION_DUMP") != NULL;
    if (!on)
        return;
    static uint32_t last;
    static int frames;
    if (window != last) {
        last = window;
        frames = 0;
    }
    if (frames++ % 60u != 0u)
        return;
    uint32_t count = fix_read_u32(window + WINDOW_WIDGET_COUNT);
    rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump] window %08X state %u widgetcount %u focus %u cursor %d,%d | g539560=%d g539564=%d",
           window, fix_read_u32(window + 0x28u), count, fix_read_u32(window + WINDOW_FOCUS_INDEX),
           (int32_t)fix_read_u32(window + 0x27CCu + 0xCu), (int32_t)fix_read_u32(window + 0x27CCu + 0x10u),
           (int32_t)fix_read_u32(0x00539560u), (int32_t)fix_read_u32(0x00539564u));
    for (uint32_t i = 0; i < count && i < WIDGET_MAX; i++) {
        uint32_t w = fix_read_u32(window + WINDOW_WIDGETS + i * 4u);
        if (w)
            rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump]  widget[%u] %08X rect %d,%d %dx%d cmd %08X", i, w, (int32_t)fix_read_u32(w + WIDGET_X),
                   (int32_t)fix_read_u32(w + WIDGET_Y), (int32_t)fix_read_u32(w + WIDGET_W), (int32_t)fix_read_u32(w + WIDGET_H),
                   fix_read_u32(w + 0x50u));
    }
    /* window+0x30 is the screen's root container task (rect 0,0 640x480). Dump its
     * first 0x120 bytes as dwords so its child pointers (one being the
     * ScrollListBox) can be read; then follow each pointer-looking field one level
     * and print its rect, so the list-sized rect (x~140..315, y~210) stands out. */
    /* Every widget/task of this window keeps a back-pointer to the window at +0x44
     * (prior RE). Scan the heap around the window's own address for every object
     * whose +0x44 == window and print its rect plus candidate index fields, so the
     * ScrollListBox (a tall list-sized rect, x~140..315) and its selected-index
     * field are revealed. */
    uint32_t lo = window > 0x20000u ? window - 0x20000u : 0x02000000u;
    uint32_t hi = window + 0x20000u;
    if (hi > 0x03000000u)
        hi = 0x03000000u;
    for (uint32_t a = lo & ~3u; a < hi; a += 4u) {
        if (fix_read_u32(a + 0x44u) != window)
            continue;
        int32_t x = (int32_t)fix_read_u32(a + 0x20u), y = (int32_t)fix_read_u32(a + 0x24u);
        int32_t w = (int32_t)fix_read_u32(a + 0x28u), h = (int32_t)fix_read_u32(a + 0x2Cu);
        if (w <= 0 || w >= 640 || h <= 0 || h >= 480)
            continue;
        /* The mission ScrollListBox: a tall list at x~140, h~230 with the vtable's
         * item array at +0x180 ({index,nameptr} entries). Narrow to it. */
        if (x >= 130 && x <= 150 && w >= 150 && w <= 200 && h >= 200) {
            rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump]  SCROLLBOX %08X rect %d,%d %dx%d full dump:", a, x, y, w, h);
            for (uint32_t off = 0u; off < 0x200u; off += 0x10u)
                rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump]   +%03X: %08X %08X %08X %08X", off, fix_read_u32(a + off), fix_read_u32(a + off + 4u),
                       fix_read_u32(a + off + 8u), fix_read_u32(a + off + 0xCu));
            uint32_t vt = fix_read_u32(a);
            for (uint32_t s = 0u; s < 0x40u; s += 4u)
                rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump]   vt+%02X: %08X", s, fix_read_u32(vt + s));
            /* IGI_SB_SET=OFF:VAL writes VAL (decimal) to this object+OFF (hex) every
             * dumped frame, to find which field is nActiveID (the preview changes). */
            static int parsed;
            static uint32_t set_off;
            static int32_t set_val;
            static int set_on;
            if (!parsed) {
                parsed = 1;
                const char *e = getenv("IGI_SB_SET");
                if (e) {
                    set_off = (uint32_t)strtoul(e, NULL, 16);
                    const char *c2 = strchr(e, ':');
                    if (c2) {
                        set_val = atoi(c2 + 1);
                        set_on = 1;
                    }
                }
            }
            if (set_on) {
                fix_write_u32(a + set_off, (uint32_t)set_val);
                rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "[mdump]  SET +%03X = %d", set_off, set_val);
            }
        }
    }
}

void rt_probe(Ctx *c, uint32_t func)
{
    uint32_t sp = c->r[4];
    switch (func) {
    case 0x00418970u: {
        uint32_t obj = fix_read_u32(sp + 4u);
        uint32_t state = fix_read_u32(obj + 0x28u);
        if (state == WINDOW_STATE_CUTSCENE)
            cutscene_window = obj;
        if (state == WINDOW_STATE_ACTIVE) {
            bench_select_mission(obj);
            mission_dump(obj);
        }
        static int log_states = -1;
        if (log_states < 0)
            log_states = getenv("IGI_STATE_LOG") != NULL;
        if (log_states && (obj != ui_window || state != ui_state))
            rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "ui window %08X state %u", obj, state);
        if (obj == ui_window && ui_state == WINDOW_STATE_ACTIVE && state != WINDOW_STATE_ACTIVE)
            save_config(c);   /* a menu screen is being left (OK/back on the options, main or in-game menu) */
        ui_window = obj;
        ui_state = state;
        ui_frames = 0;
        break;
    }
    case 0x00402820u: {
        /* SetRate(hz): gameplay runs the game's update and render at 30 Hz (menus
         * at 60). igi.cfg game_hz=N / IGI_GAME_HZ=N replaces the 30 (see
         * runtime/src/tick_rate.c). Updates stay fixed-step, so a rate the CPU
         * can't sustain renders less often. */
        fix_write_u32(sp + 4u, tick_set_rate(fix_read_u32(sp), fix_read_u32(sp + 4u)));
        tick_test_set_rate(fix_read_u32(sp), fix_read_u32(sp + 4u));
        break;
    }
    case 0x00402260u:
        tick_test_scheduler();
        scheduler_idle();
        break;
    case 0x00497700u:
        flushing_state = 0;
        break;
    case 0x00497860u:
        /* Called from the queue flush (0x49773D) with the node state of each entry. */
        flushing_state = fix_read_u32(sp) == 0x0049773Du ? fix_read_u32(sp + 4u) : flushing_state;
        break;
    case 0x0048A440u:
    case 0x0048A620u:
    case 0x0048A5D0u:
        loading_screen(func, sp);
        break;
    default:
        break;
    }
    static int log_probes = -1;
    if (log_probes < 0)
        log_probes = getenv("IGI_PROBE_LOG") != NULL;
    if (log_probes)
        rt_log_cat(RT_CAT_CORE, RT_LOG_INFO, "probe %08X from %08X args %08X %08X %08X %08X", func, fix_read_u32(sp), fix_read_u32(sp + 4u), fix_read_u32(sp + 8u),
               fix_read_u32(sp + 12u), fix_read_u32(sp + 16u));
}
