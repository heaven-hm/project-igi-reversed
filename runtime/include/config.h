/*
 * Runtime configuration loaded from an INI file (igi.ini) and environment.
 *
 * The file is optional; defaults keep the runtime usable without one.  A
 * configuration error (unknown execution mode, malformed value, unreadable
 * explicit IGI_CONFIG) is reported at startup and stops the process.
 */
#ifndef IGI_CONFIG_H
#define IGI_CONFIG_H

#include <stdint.h>

#include "toolkit_sandbox.h"

/* ---- logging ------------------------------------------------------------ */

typedef enum {
    RT_LOG_ERROR = 0,
    RT_LOG_WARN = 1,
    RT_LOG_INFO = 2,
    RT_LOG_DEBUG = 3,
    RT_LOG_TRACE = 4
} RtLogSev;

typedef enum {
    RT_CAT_CORE = 0,
    RT_CAT_NATIVE,
    RT_CAT_GUEST,
    RT_CAT_DISPATCH,
    RT_CAT_RENDER,
    RT_CAT_RESOURCE,
    RT_CAT_MEMORY,
    RT_CAT_AUDIO,
    RT_CAT_PLAYER,
    RT_CAT_MOVEMENT,
    RT_CAT_PHYSICS,
    RT_CAT_COLLISION,
    RT_CAT_ANIMATION,
    RT_CAT_COUNT
} RtLogCat;

/* ---- sandbox profiles --------------------------------------------------- */

/* One [<name>] subsystem block of the ini ([human], [weapon], [ui], ...).  The
 * keys it writes are remembered separately from the base switches, and applied
 * only when [sandbox] active names the block. */
#define RT_SANDBOX_PROFILES 16
#define RT_SANDBOX_PROFILE_NAME 24

typedef struct RtSandboxProfile {
    char name[RT_SANDBOX_PROFILE_NAME];
    int module[TOOLKIT_SANDBOX_MODULE_COUNT];
    unsigned module_written;            /* bit i: module i is written in this block */
    int scene[TOOLKIT_SANDBOX_SCENE_COUNT];
    unsigned scene_written;             /* bit i: scene i is written in this block */
    int level;                          /* 0 = the block does not choose a level */
    int status;                         /* -1 = the block does not touch [sandbox] status */
} RtSandboxProfile;

/* ---- execution modes ---------------------------------------------------- */

typedef enum {
    RT_EXEC_ORIGINAL = 0,   /* original guest x86 only */
    RT_EXEC_HYBRID = 1,     /* registered native C11 + guest x86 fallback */
    RT_EXEC_NATIVE = 2      /* registered native C11 only; no guest game code */
} RtExecMode;

typedef struct RuntimeConfig {
    RtExecMode exec_mode;
    int log_enabled;                    /* global logging master switch */
    RtLogSev log_level;                 /* minimum severity printed */
    int cat_enabled[RT_CAT_COUNT];      /* per-subsystem switches */
    int native_calls;                   /* native function call logging */
    int native_methods;                 /* per-entry native C11 method logging */
    int guest_calls;                    /* guest x86 function call logging */
    int dispatch_log;                   /* native/guest dispatch diagnostics */
    char filter[256];                   /* comma-separated function names / hex addresses */
    double sample_hz;                   /* player/physics position/velocity sample rate (Hz); sample_delay sets it */
    double log_delay;                   /* minimum seconds between log lines (0 = no throttle) */
    char path[1024];                    /* INI file actually loaded, or "" */
    char error[512];                    /* load error message, empty on success */

    /* Distinct-native execution inventory.  inventory records every entered
       C11 native once with a count to inventory_file at exit, independent of
       the detailed-log throttle/filters.  exclude_filter is a comma-separated
       blacklist applied to live detailed logs; filter remains the include list. */
    int inventory;                      /* write distinct entered natives to a file */
    char inventory_file[1024];          /* inventory output path ("" = native_inventory.log) */
    char guest_calls_file[1024];        /* distinct executed guest functions ("" = guest_inventory.log) */
    char exclude_filter[256];           /* comma-separated names / hex addresses to suppress */

    /* Reversed Mods - Code below here updated to add mods to original game: developer debug overlay (runtime/src/toolkit.c).  Every
       switch is off by default, so a default run behaves exactly as before. */
    int toolkit_enabled;                /* master switch: [toolkit] enabled / IGI_TOOLKIT */
    int toolkit_windowed;               /* start windowed instead of fullscreen ([toolkit] windowed / IGI_WINDOWED) */
    int toolkit_overlay;                /* debug overlay available ([toolkit] overlay) */
    char toolkit_menu_key[32];          /* key that opens the Reversed Mods menu ([toolkit] menu_key; "" = F8) */
    char toolkit_overlay_key[32];       /* toggle key name ([toolkit] overlay_key; "" = F9) */
    int toolkit_console;                /* run the command file ([toolkit] console) */
    char toolkit_console_file[1024];    /* command file executed at startup ([toolkit] console_file) */
    char toolkit_console_key[32];       /* key that re-runs the file ([toolkit] console_key; "" = F10) */
    int toolkit_capture;                /* screenshot capture ([toolkit] capture) */
    char toolkit_capture_dir[1024];     /* screenshot directory ([toolkit] capture_dir; "" = ".") */
    char toolkit_capture_key[32];       /* screenshot key ([toolkit] capture_key; "" = F12) */
    int toolkit_state;                  /* save state ([toolkit] state; default off) */
    char toolkit_save_key[32];          /* snapshot save key ([toolkit] save_key; "" = F5) */
    char toolkit_load_key[32];          /* snapshot load key ([toolkit] load_key; "" = F6) */
    char toolkit_state_file[1024];      /* save file ([toolkit] state_file; "" = savedstate.dat) */

    /* Reversed Mods sandbox ([sandbox] / [modules]): load a real level with only
     * the named game modules running (runtime/src/toolkit_sandbox.c).  Every
     * switch is off or minimal by default, so a stock run is unaffected. */
    int sandbox_enabled;                /* master switch: [sandbox] enabled */
    int sandbox_level;                  /* mission to load ([sandbox] level; 0 = none) */
    int sandbox_status;                 /* show the sandbox status line ([sandbox] status) */
    int sandbox_module[TOOLKIT_SANDBOX_MODULE_COUNT]; /* [modules] toggles */
    int sandbox_scene[TOOLKIT_SANDBOX_SCENE_COUNT];   /* [sandbox] scene knobs */
    char sandbox_active[RT_SANDBOX_PROFILE_NAME];     /* [sandbox] active: block to apply */
    RtSandboxProfile sandbox_profiles[RT_SANDBOX_PROFILES];  /* one per [<name>] block */
    int sandbox_profile_count;
} RuntimeConfig;

extern RuntimeConfig g_rt_config;

/* Load <game_dir>/igi.ini (or IGI_CONFIG, $IGI_PATH/igi.ini, igi.ini in CWD,
 * --config).  Returns 0 on success and -1 on a configuration error (message in
 * g_rt_config.error). */
int rt_config_load(const char *game_dir, const char *explicit_path);

static inline RtExecMode rt_config_exec_mode(void)
{
    return g_rt_config.exec_mode;
}

static inline const char *rt_config_exec_mode_name(void)
{
    switch (g_rt_config.exec_mode) {
    case RT_EXEC_ORIGINAL: return "original";
    case RT_EXEC_HYBRID: return "hybrid";
    case RT_EXEC_NATIVE: return "native";
    }
    return "hybrid";
}

static inline int rt_config_log_enabled(RtLogCat cat, RtLogSev sev)
{
    return g_rt_config.log_enabled && (int)sev <= (int)g_rt_config.log_level &&
           cat >= 0 && cat < RT_CAT_COUNT && g_rt_config.cat_enabled[cat];
}

static inline int rt_config_native_calls_enabled(void)
{
    return g_rt_config.log_enabled && (int)RT_LOG_INFO <= (int)g_rt_config.log_level &&
           g_rt_config.cat_enabled[RT_CAT_NATIVE] && g_rt_config.native_calls;
}

/* Per-entry recovered native C11 method logging (the [logging] native_methods
 * switch).  It is independent of the older aggregate native_calls milestone
 * logging and does not require any subsystem category switch. */
static inline int rt_config_native_methods_enabled(void)
{
    return g_rt_config.log_enabled && (int)RT_LOG_INFO <= (int)g_rt_config.log_level &&
           g_rt_config.native_methods;
}

static inline int rt_config_native_debug_enabled(void)
{
    return g_rt_config.log_enabled && (int)RT_LOG_DEBUG <= (int)g_rt_config.log_level &&
           g_rt_config.cat_enabled[RT_CAT_NATIVE] && g_rt_config.native_calls;
}

static inline int rt_config_guest_calls_enabled(void)
{
    return g_rt_config.log_enabled && (int)RT_LOG_INFO <= (int)g_rt_config.log_level &&
           g_rt_config.cat_enabled[RT_CAT_GUEST] && g_rt_config.guest_calls;
}

static inline int rt_config_dispatch_log_enabled(void)
{
    return g_rt_config.log_enabled && (int)RT_LOG_INFO <= (int)g_rt_config.log_level &&
           g_rt_config.cat_enabled[RT_CAT_DISPATCH] && g_rt_config.dispatch_log;
}

/* Does a function address/name pass the configured call filter?  An empty
 * filter matches everything. */
int rt_config_filter_match(uint32_t addr, const char *name);

void rt_log_cat(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* Same switches as rt_log_cat, but bypasses log_delay throttling.  Used for
 * low-volume events that must be auditable even while traces are enabled. */
void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* DirectInput scan code for an "Fn" config key ("F1".."F12"), with an empty
 * configured name selecting the given default.  Zero when the name is not a
 * function key: scripted input and the SDL event path arrive as DIK codes. */
uint8_t rt_config_function_key_dik(const char *configured, const char *fallback);
void rt_native_call_event(uint32_t addr, const char *name, uint64_t index, int trampoline);
void rt_native_method_enter(uint32_t addr, const char *name, unsigned arg_count, ...);
void rt_guest_call_event(uint32_t addr, const char *name);
void rt_dispatch_event(uint32_t addr, const char *name, int native, const char *reason);

const char *rt_log_sev_name(RtLogSev sev);
const char *rt_log_cat_name(RtLogCat cat);

#endif
