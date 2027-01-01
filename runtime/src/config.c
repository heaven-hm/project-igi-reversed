#include "config.h"
#include "runtime.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RuntimeConfig g_rt_config = {
    .exec_mode = RT_EXEC_HYBRID,
    .log_enabled = 1,
    .log_level = RT_LOG_INFO,
    .cat_enabled = { 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 },
    .native_calls = 1,
    .native_methods = 0,
    .guest_calls = 0,
    .dispatch_log = 0,
    .filter = "",
    .sample_hz = 1.0,
    .log_delay = 0.0,
    .path = "",
    .error = "",
    .inventory = 1,
    .inventory_file = "",
    .guest_calls_file = "",
    .exclude_filter = "",
    .toolkit_enabled = 0,
    .toolkit_windowed = 0,
    .toolkit_overlay = 0,
    .toolkit_overlay_key = "",
    .toolkit_menu_key = "",
    .toolkit_console = 0,
    .toolkit_console_file = "",
    .toolkit_console_key = "",
    .toolkit_capture = 0,
    .toolkit_capture_dir = "",
    .toolkit_capture_key = "",
    .toolkit_state = 0,
    .toolkit_save_key = "",
    .toolkit_load_key = "",
    .toolkit_state_file = "",
    /* Sandbox defaults: off, and when it is switched on the minimal set - the
     * script VM and the HUD are the only modules alive. */
    .sandbox_enabled = 0,
    .sandbox_level = 0,
    .sandbox_status = 1,
    .sandbox_module = { 0, 0, 0, 0, 0, 0, 1, 0, 1 },
    .sandbox_scene = { 1, 1, 0, 1 },
};

const char *rt_log_sev_name(RtLogSev sev)
{
    switch (sev) {
    case RT_LOG_ERROR: return "error";
    case RT_LOG_WARN: return "warning";
    case RT_LOG_INFO: return "info";
    case RT_LOG_DEBUG: return "debug";
    case RT_LOG_TRACE: return "trace";
    }
    return "?";
}

const char *rt_log_cat_name(RtLogCat cat)
{
    switch (cat) {
    case RT_CAT_CORE: return "core";
    case RT_CAT_NATIVE: return "native";
    case RT_CAT_GUEST: return "guest";
    case RT_CAT_DISPATCH: return "dispatch";
    case RT_CAT_RENDER: return "rendering";
    case RT_CAT_RESOURCE: return "resources";
    case RT_CAT_MEMORY: return "memory";
    case RT_CAT_AUDIO: return "audio";
    case RT_CAT_PLAYER: return "player";
    case RT_CAT_MOVEMENT: return "movement";
    case RT_CAT_PHYSICS: return "physics";
    case RT_CAT_COLLISION: return "collision";
    case RT_CAT_ANIMATION: return "animation";
    default: return "?";
    }
}

static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1]))
        *--e = '\0';
    return s;
}

static int ieq(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static void lower_str(char *s)
{
    for (; *s; s++)
        *s = (char)tolower((unsigned char)*s);
}

static int parse_bool(const char *s, int *out)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", s);
    lower_str(buf);
    if (!strcmp(buf, "1") || !strcmp(buf, "true") || !strcmp(buf, "yes") || !strcmp(buf, "on") ||
        !strcmp(buf, "enable") || !strcmp(buf, "enabled")) {
        *out = 1;
        return 1;
    }
    if (!strcmp(buf, "0") || !strcmp(buf, "false") || !strcmp(buf, "no") || !strcmp(buf, "off") ||
        !strcmp(buf, "disable") || !strcmp(buf, "disabled")) {
        *out = 0;
        return 1;
    }
    return 0;
}

static int parse_level(const char *s, RtLogSev *out)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", s);
    lower_str(buf);
    if (!strcmp(buf, "error") || !strcmp(buf, "err")) *out = RT_LOG_ERROR;
    else if (!strcmp(buf, "warn") || !strcmp(buf, "warning")) *out = RT_LOG_WARN;
    else if (!strcmp(buf, "info") || !strcmp(buf, "normal")) *out = RT_LOG_INFO;
    else if (!strcmp(buf, "debug") || !strcmp(buf, "verbose")) *out = RT_LOG_DEBUG;
    else if (!strcmp(buf, "trace")) *out = RT_LOG_TRACE;
    else return 0;
    return 1;
}

static int parse_mode(const char *s, RtExecMode *out)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", s);
    lower_str(buf);
    if (!strcmp(buf, "original")) *out = RT_EXEC_ORIGINAL;
    else if (!strcmp(buf, "hybrid")) *out = RT_EXEC_HYBRID;
    else if (!strcmp(buf, "native")) *out = RT_EXEC_NATIVE;
    else return 0;
    return 1;
}

/* Sandbox module and scene names, in the enum order of toolkit_sandbox.h.  The
 * gate table in toolkit_sandbox.c is indexed by the same constants, so the ini
 * parser and the sandbox log the same words. */
static const char *const rt_sandbox_module_names[TOOLKIT_SANDBOX_MODULE_COUNT] = {
    "human", "weapons", "ammo", "ai", "vehicles", "world", "script", "camera", "hud"
};
static const char *const rt_sandbox_scene_names[TOOLKIT_SANDBOX_SCENE_COUNT] = {
    "render", "models", "input", "time"
};

const char *rt_sandbox_module_name(int module_index)
{
    return module_index >= 0 && module_index < TOOLKIT_SANDBOX_MODULE_COUNT
               ? rt_sandbox_module_names[module_index]
               : "?";
}

const char *rt_sandbox_scene_name(int scene_index)
{
    return scene_index >= 0 && scene_index < TOOLKIT_SANDBOX_SCENE_COUNT
               ? rt_sandbox_scene_names[scene_index]
               : "?";
}

static int sandbox_module_index(const char *name)
{
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        if (ieq(name, rt_sandbox_module_names[index]))
            return index;
    return -1;
}

static int sandbox_scene_index(const char *name)
{
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        if (ieq(name, rt_sandbox_scene_names[index]))
            return index;
    return -1;
}

/* A [modules] toggle: the named module's on/off value, remembered as written so
 * a [sandbox] alias (player) never overrides an explicit [modules] line. */
static int apply_sandbox_module(const char *section, const char *key, const char *val,
                                int line, const char *path)
{
    int module_index = sandbox_module_index(key);
    if (module_index < 0) {
        snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                 "%s:%d: unknown sandbox module '%s' in [%s] (modules: human, weapons, ammo, ai, "
                 "vehicles, world, script, camera, hud)",
                 path, line, key, section);
        return -1;
    }
    int value = 0;
    if (!parse_bool(val, &value)) {
        snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                 path, line, val);
        return -1;
    }
    g_rt_config.sandbox_module[module_index] = value;
    return 0;
}

/* The sandbox defaults: off, and when it is switched on the minimal set - the
 * script VM and the HUD are the only modules alive.  rt_config_load restarts
 * from these, so loading a file is idempotent. */
static void sandbox_defaults(void)
{
    g_rt_config.sandbox_enabled = 0;
    g_rt_config.sandbox_level = 0;
    g_rt_config.sandbox_status = 1;
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        g_rt_config.sandbox_module[index] =
            index == TOOLKIT_SANDBOX_SCRIPT || index == TOOLKIT_SANDBOX_HUD;
    /* models and time stay on: the level's own model file and the game clock
     * are what the level loader and the renderer read, so switching them off
     * is a debugging tool, not the minimal default. */
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        g_rt_config.sandbox_scene[index] = index != TOOLKIT_SANDBOX_SCENE_INPUT;
    g_rt_config.sandbox_active[0] = '\0';
    g_rt_config.sandbox_profile_count = 0;
}

/* The [<name>] subsystem block the selector names, created on first use. */
static RtSandboxProfile *sandbox_profile_for(const char *name, int create)
{
    for (int index = 0; index < g_rt_config.sandbox_profile_count; index++)
        if (ieq(g_rt_config.sandbox_profiles[index].name, name))
            return &g_rt_config.sandbox_profiles[index];
    if (!create || g_rt_config.sandbox_profile_count >= RT_SANDBOX_PROFILES)
        return NULL;
    RtSandboxProfile *profile = &g_rt_config.sandbox_profiles[g_rt_config.sandbox_profile_count++];
    memset(profile, 0, sizeof(*profile));
    snprintf(profile->name, sizeof(profile->name), "%s", name);
    profile->status = -1;
    return profile;
}

/* One key of a [<name>] subsystem block: any module or scene switch, plus the
 * block's own level and status.  The values wait until [sandbox] active names
 * the block, so every block in the file can be written in advance. */
static int apply_sandbox_profile_key(const char *section, const char *key, const char *val,
                                     int line, const char *path)
{
    RtSandboxProfile *profile = sandbox_profile_for(section, 1);
    if (!profile) {
        snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                 "%s:%d: more than %d sandbox blocks (starting at [%s])", path, line,
                 RT_SANDBOX_PROFILES, section);
        return -1;
    }
    int module_index = sandbox_module_index(key);
    if (module_index >= 0) {
        int value = 0;
        if (!parse_bool(val, &value)) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                     path, line, val);
            return -1;
        }
        profile->module[module_index] = value;
        profile->module_written |= 1u << (unsigned)module_index;
        return 0;
    }
    int scene_index = sandbox_scene_index(key);
    if (scene_index >= 0) {
        int value = 0;
        if (!parse_bool(val, &value)) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                     path, line, val);
            return -1;
        }
        profile->scene[scene_index] = value;
        profile->scene_written |= 1u << (unsigned)scene_index;
        return 0;
    }
    if (ieq(key, "level") || ieq(key, "mission")) {
        char *end = NULL;
        long mission = strtol(val, &end, 10);
        while (end && (*end == ' ' || *end == '\t'))
            end++;
        if (end == val || (end && *end) || mission < 1 || mission > 100000) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "%s:%d: invalid sandbox level '%s' in [%s] (expected 1..100000)",
                     path, line, val, section);
            return -1;
        }
        profile->level = (int)mission;
        return 0;
    }
    if (ieq(key, "status") || ieq(key, "status_messages")) {
        int value = 0;
        if (!parse_bool(val, &value)) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                     path, line, val);
            return -1;
        }
        profile->status = value;
        return 0;
    }
    snprintf(g_rt_config.error, sizeof(g_rt_config.error),
             "%s:%d: unknown key '%s' in the [%s] sandbox block (modules: human, weapons, ammo, ai, "
             "vehicles, world, script, camera, hud; scene: render, models, input, time; level, status)",
             path, line, key, section);
    return -1;
}

/* Apply the block [sandbox] active names on top of the base switches. */
static int apply_sandbox_profile(void)
{
    if (!g_rt_config.sandbox_active[0])
        return 0;
    RtSandboxProfile *profile = sandbox_profile_for(g_rt_config.sandbox_active, 0);
    if (!profile) {
        snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                 "[sandbox] active = '%s' names no [%s] block in the file",
                 g_rt_config.sandbox_active, g_rt_config.sandbox_active);
        return -1;
    }
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        if (profile->module_written & (1u << (unsigned)index))
            g_rt_config.sandbox_module[index] = profile->module[index];
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        if (profile->scene_written & (1u << (unsigned)index))
            g_rt_config.sandbox_scene[index] = profile->scene[index];
    if (profile->level)
        g_rt_config.sandbox_level = profile->level;
    if (profile->status >= 0)
        g_rt_config.sandbox_status = profile->status;
    return 0;
}

static int apply_key(const char *section, const char *key, const char *val, int line,
                     const char *path)
{
    int b;
    RtLogSev sev;
    RtExecMode mode;

    if (ieq(section, "execution")) {
        if (ieq(key, "mode")) {
            if (!parse_mode(val, &mode)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: unsupported execution mode '%s' (expected native, hybrid, or original)",
                         path, line, val);
                return -1;
            }
            g_rt_config.exec_mode = mode;
            return 0;
        }
        if (ieq(key, "required") || ieq(key, "strict")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            return 0;
        }
        return 0;
    }

    if (ieq(section, "logging") || ieq(section, "logs")) {
        if (ieq(key, "enabled") || ieq(key, "enable") || ieq(key, "enable_logs")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.log_enabled = b;
            return 0;
        }
        if (ieq(key, "level") || ieq(key, "verbosity") || ieq(key, "log_level")) {
            if (!parse_level(val, &sev)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: unsupported log level '%s' (expected error, warning, info, debug, or trace)",
                         path, line, val);
                return -1;
            }
            g_rt_config.log_level = sev;
            return 0;
        }
        if (ieq(key, "native_calls") || ieq(key, "log_native_calls") || ieq(key, "native_trace")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.native_calls = b;
            return 0;
        }
        if (ieq(key, "native_methods") || ieq(key, "log_native_methods")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.native_methods = b;
            return 0;
        }
        if (ieq(key, "guest_calls") || ieq(key, "log_guest_calls") || ieq(key, "guest_trace")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.guest_calls = b;
            return 0;
        }
        if (ieq(key, "dispatch") || ieq(key, "hybrid_dispatch") || ieq(key, "dispatch_diagnostics")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.dispatch_log = b;
            return 0;
        }
        if (ieq(key, "rendering") || ieq(key, "render")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_RENDER] = b;
            return 0;
        }
        if (ieq(key, "resources") || ieq(key, "resource_loading") || ieq(key, "resource")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_RESOURCE] = b;
            return 0;
        }
        if (ieq(key, "memory") || ieq(key, "mem")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_MEMORY] = b;
            return 0;
        }
        if (ieq(key, "audio") || ieq(key, "sound")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_AUDIO] = b;
            return 0;
        }
        if (ieq(key, "player") || ieq(key, "player_diagnostics")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_PLAYER] = b;
            return 0;
        }
        if (ieq(key, "movement") || ieq(key, "movement_diagnostics")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_MOVEMENT] = b;
            return 0;
        }
        if (ieq(key, "physics") || ieq(key, "physics_diagnostics")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_PHYSICS] = b;
            return 0;
        }
        if (ieq(key, "collision") || ieq(key, "collision_diagnostics")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_COLLISION] = b;
            return 0;
        }
        if (ieq(key, "animation") || ieq(key, "animation_diagnostics")) {
            if (!parse_bool(val, &b)) goto badbool;
            g_rt_config.cat_enabled[RT_CAT_ANIMATION] = b;
            return 0;
        }
        if (ieq(key, "sample_hz") || ieq(key, "sample_rate") || ieq(key, "position_sample_hz")) {
            char *end = NULL;
            double hz = strtod(val, &end);
            while (end && (*end == ' ' || *end == '\t')) end++;
            if (!*val || !end || *end || !(hz >= 0.1) || !(hz <= 1000.0)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: invalid sample rate '%s' (expected 0.1..1000 Hz)", path, line, val);
                return -1;
            }
            g_rt_config.sample_hz = hz;
            return 0;
        }
        if (ieq(key, "sample_delay") || ieq(key, "position_sample_delay")) {
            char *end = NULL;
            double delay = strtod(val, &end);
            while (end && (*end == ' ' || *end == '\t')) end++;
            if (!*val || !end || *end || !(delay > 0.0) || !(delay <= 60.0)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: invalid sample delay '%s' (expected > 0 and <= 60 seconds)", path, line, val);
                return -1;
            }
            g_rt_config.sample_hz = 1.0 / delay;
            return 0;
        }
        if (ieq(key, "log_delay")) {
            char *end = NULL;
            double delay = strtod(val, &end);
            while (end && (*end == ' ' || *end == '\t')) end++;
            if (!*val || !end || *end || !(delay > 0.0) || !(delay <= 60.0)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: invalid log delay '%s' (expected > 0 and <= 60 seconds)", path, line, val);
                return -1;
            }
            g_rt_config.log_delay = delay;
            return 0;
        }
        if (ieq(key, "filter") || ieq(key, "function_filter") || ieq(key, "call_filter") ||
            ieq(key, "include") || ieq(key, "include_methods") || ieq(key, "filter_include") ||
            ieq(key, "include_filter")) {
            snprintf(g_rt_config.filter, sizeof(g_rt_config.filter), "%s", val);
            return 0;
        }
        if (ieq(key, "exclude") || ieq(key, "filter_exclude") || ieq(key, "exclude_methods") ||
            ieq(key, "function_exclude") || ieq(key, "exclude_filter")) {
            snprintf(g_rt_config.exclude_filter, sizeof(g_rt_config.exclude_filter), "%s", val);
            return 0;
        }
        if (ieq(key, "inventory") || ieq(key, "inventory_enabled") || ieq(key, "native_inventory")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: invalid boolean '%s'", path, line, val);
                return -1;
            }
            g_rt_config.inventory = b;
            return 0;
        }
        if (ieq(key, "inventory_file") || ieq(key, "inventory_path") || ieq(key, "inventory_log")) {
            snprintf(g_rt_config.inventory_file, sizeof(g_rt_config.inventory_file), "%s", val);
            return 0;
        }
        if (ieq(key, "guest_calls_file") || ieq(key, "guest_inventory_file") ||
            ieq(key, "guest_calls_log")) {
            snprintf(g_rt_config.guest_calls_file, sizeof(g_rt_config.guest_calls_file), "%s", val);
            return 0;
        }
        return 0;
    }

    if (ieq(section, "sandbox")) {
        if (ieq(key, "active") || ieq(key, "profile")) {
            snprintf(g_rt_config.sandbox_active, sizeof(g_rt_config.sandbox_active), "%s", val);
            return 0;
        }
        if (ieq(key, "enabled") || ieq(key, "enable")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.sandbox_enabled = b;
            return 0;
        }
        if (ieq(key, "level") || ieq(key, "mission")) {
            char *end = NULL;
            long mission = strtol(val, &end, 10);
            while (end && (*end == ' ' || *end == '\t'))
                end++;
            if (end == val || (end && *end) || mission < 1 || mission > 100000) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                         "%s:%d: invalid sandbox level '%s' (expected 1..100000)", path, line, val);
                return -1;
            }
            g_rt_config.sandbox_level = (int)mission;
            return 0;
        }
        if (ieq(key, "status") || ieq(key, "status_messages")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.sandbox_status = b;
            return 0;
        }
        if (ieq(key, "player") || ieq(key, "spawn_player")) {
            /* The player is the human module; the two spellings write the same
             * toggle, so the last line of the file wins. */
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.sandbox_module[TOOLKIT_SANDBOX_HUMAN] = b;
            return 0;
        }
        int scene_index = sandbox_scene_index(key);
        if (scene_index >= 0) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.sandbox_scene[scene_index] = b;
            return 0;
        }
        return 0;
    }

    if (ieq(section, "modules"))
        return apply_sandbox_module(section, key, val, line, path);

    /* Any other section is a named sandbox block ([human], [weapon], [ui], ...). */
    if (!ieq(section, "execution") && !ieq(section, "logging") && !ieq(section, "logs") &&
        !ieq(section, "toolkit") && *section != '\0')
        return apply_sandbox_profile_key(section, key, val, line, path);

    if (ieq(section, "toolkit")) {
        if (ieq(key, "enabled") || ieq(key, "enable")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_enabled = b;
            return 0;
        }
        if (ieq(key, "windowed") || ieq(key, "window")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_windowed = b;
            return 0;
        }
        if (ieq(key, "overlay") || ieq(key, "debug_overlay")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_overlay = b;
            return 0;
        }
        if (ieq(key, "overlay_key") || ieq(key, "overlay_toggle_key")) {
            snprintf(g_rt_config.toolkit_overlay_key, sizeof(g_rt_config.toolkit_overlay_key), "%s", val);
            return 0;
        }
        if (ieq(key, "menu_key") || ieq(key, "mods_key")) {
            snprintf(g_rt_config.toolkit_menu_key, sizeof(g_rt_config.toolkit_menu_key), "%s", val);
            return 0;
        }
        if (ieq(key, "console") || ieq(key, "command_console")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_console = b;
            return 0;
        }
        if (ieq(key, "console_file") || ieq(key, "command_file")) {
            snprintf(g_rt_config.toolkit_console_file, sizeof(g_rt_config.toolkit_console_file), "%s", val);
            return 0;
        }
        if (ieq(key, "console_key") || ieq(key, "command_key")) {
            snprintf(g_rt_config.toolkit_console_key, sizeof(g_rt_config.toolkit_console_key), "%s", val);
            return 0;
        }
        if (ieq(key, "capture") || ieq(key, "screenshot")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_capture = b;
            return 0;
        }
        if (ieq(key, "capture_dir") || ieq(key, "screenshot_dir") || ieq(key, "capture_path")) {
            snprintf(g_rt_config.toolkit_capture_dir, sizeof(g_rt_config.toolkit_capture_dir), "%s", val);
            return 0;
        }
        if (ieq(key, "capture_key") || ieq(key, "screenshot_key")) {
            snprintf(g_rt_config.toolkit_capture_key, sizeof(g_rt_config.toolkit_capture_key), "%s", val);
            return 0;
        }
        if (ieq(key, "state") || ieq(key, "experimental_save")) {
            if (!parse_bool(val, &b)) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'",
                         path, line, val);
                return -1;
            }
            g_rt_config.toolkit_state = b;
            return 0;
        }
        if (ieq(key, "save_key") || ieq(key, "state_save_key")) {
            snprintf(g_rt_config.toolkit_save_key, sizeof(g_rt_config.toolkit_save_key), "%s", val);
            return 0;
        }
        if (ieq(key, "load_key") || ieq(key, "state_load_key")) {
            snprintf(g_rt_config.toolkit_load_key, sizeof(g_rt_config.toolkit_load_key), "%s", val);
            return 0;
        }
        if (ieq(key, "state_file") || ieq(key, "save_file")) {
            snprintf(g_rt_config.toolkit_state_file, sizeof(g_rt_config.toolkit_state_file), "%s", val);
            return 0;
        }
        return 0;
    }
    return 0;

badbool:
    snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: invalid boolean '%s'", path, line, val);
    return -1;
}

static int parse_file(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    char linebuf[1024];
    char section[64] = "";
    int lineno = 0;
    int rc = 0;
    /* Skip a UTF-8 BOM if present. */
    int c0 = fgetc(f);
    if (c0 != 0xEF)
        ungetc(c0, f);
    else {
        int c1 = fgetc(f), c2 = fgetc(f);
        if (c1 != 0xBB || c2 != 0xBF) {
            if (c1 != EOF) ungetc(c1, f);
            if (c2 != EOF) ungetc(c2, f);
        }
    }
    while (fgets(linebuf, sizeof(linebuf), f)) {
        lineno++;
        char *line = trim(linebuf);
        if (!*line || *line == ';' || *line == '#')
            continue;
        /* strip trailing comments introduced by ; or # */
        char *cmt = line;
        while (*cmt && *cmt != ';' && *cmt != '#') cmt++;
        if (*cmt)
            *cmt = '\0';
        line = trim(line);
        if (!*line)
            continue;
        if (*line == '[') {
            char *end = strchr(line, ']');
            if (!end) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: malformed section header",
                         path, lineno);
                rc = -1;
                break;
            }
            *end = '\0';
            char *name = trim(line + 1);
            snprintf(section, sizeof(section), "%s", name);
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq)
            eq = strchr(line, ':');
        if (!eq) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: expected key = value",
                     path, lineno);
            rc = -1;
            break;
        }
        *eq = '\0';
        char *key = trim(line);
        char *val = trim(eq + 1);
        if (!*key) {
            snprintf(g_rt_config.error, sizeof(g_rt_config.error), "%s:%d: empty key", path, lineno);
            rc = -1;
            break;
        }
        if (apply_key(section, key, val, lineno, path) != 0) {
            rc = -1;
            break;
        }
    }
    fclose(f);
    return rc;
}

static void apply_env_bool(const char *name, int *target)
{
    const char *v = getenv(name);
    int b;
    if (v && *v && parse_bool(v, &b))
        *target = b;
}

static void apply_env(void)
{
    const char *v = getenv("IGI_EXEC_MODE");
    RtExecMode mode;
    if (v && *v) {
        if (parse_mode(v, &mode))
            g_rt_config.exec_mode = mode;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_EXEC_MODE: unsupported execution mode '%s' (expected native, hybrid, or original)", v);
    }
    v = getenv("IGI_LOG_LEVEL");
    RtLogSev sev;
    if (v && *v) {
        if (parse_level(v, &sev))
            g_rt_config.log_level = sev;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_LOG_LEVEL: unsupported level '%s' (expected error, warning, info, debug, or trace)", v);
    }
    apply_env_bool("IGI_LOG_ENABLED", &g_rt_config.log_enabled);
    apply_env_bool("IGI_LOG_NATIVE_CALLS", &g_rt_config.native_calls);
    apply_env_bool("IGI_LOG_NATIVE_METHODS", &g_rt_config.native_methods);
    apply_env_bool("IGI_LOG_GUEST_CALLS", &g_rt_config.guest_calls);
    apply_env_bool("IGI_LOG_DISPATCH", &g_rt_config.dispatch_log);
    apply_env_bool("IGI_LOG_RENDERING", &g_rt_config.cat_enabled[RT_CAT_RENDER]);
    apply_env_bool("IGI_LOG_RESOURCES", &g_rt_config.cat_enabled[RT_CAT_RESOURCE]);
    apply_env_bool("IGI_LOG_MEMORY", &g_rt_config.cat_enabled[RT_CAT_MEMORY]);
    apply_env_bool("IGI_LOG_AUDIO", &g_rt_config.cat_enabled[RT_CAT_AUDIO]);
    apply_env_bool("IGI_LOG_PLAYER", &g_rt_config.cat_enabled[RT_CAT_PLAYER]);
    apply_env_bool("IGI_LOG_MOVEMENT", &g_rt_config.cat_enabled[RT_CAT_MOVEMENT]);
    apply_env_bool("IGI_LOG_PHYSICS", &g_rt_config.cat_enabled[RT_CAT_PHYSICS]);
    apply_env_bool("IGI_LOG_COLLISION", &g_rt_config.cat_enabled[RT_CAT_COLLISION]);
    apply_env_bool("IGI_LOG_ANIMATION", &g_rt_config.cat_enabled[RT_CAT_ANIMATION]);
    v = getenv("IGI_LOG_SAMPLE_HZ");
    if (v && *v) {
        char *end = NULL;
        double hz = strtod(v, &end);
        while (end && (*end == ' ' || *end == '\t')) end++;
        if (end && !*end && hz >= 0.1 && hz <= 1000.0)
            g_rt_config.sample_hz = hz;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_LOG_SAMPLE_HZ: invalid sample rate '%s' (expected 0.1..1000 Hz)", v);
    }
    v = getenv("IGI_LOG_SAMPLE_DELAY");
    if (v && *v) {
        char *end = NULL;
        double delay = strtod(v, &end);
        while (end && (*end == ' ' || *end == '\t')) end++;
        if (end && !*end && delay > 0.0 && delay <= 10.0)
            g_rt_config.sample_hz = 1.0 / delay;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_LOG_SAMPLE_DELAY: invalid sample delay '%s' (expected > 0 and <= 10 seconds)", v);
    }
    v = getenv("IGI_LOG_DELAY");
    if (v && *v) {
        char *end = NULL;
        double delay = strtod(v, &end);
        while (end && (*end == ' ' || *end == '\t')) end++;
        if (end && !*end && delay > 0.0 && delay <= 60.0)
            g_rt_config.log_delay = delay;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_LOG_DELAY: invalid log delay '%s' (expected > 0 and <= 60 seconds)", v);
    }
    v = getenv("IGI_LOG_FILTER");
    if (v && *v)
        snprintf(g_rt_config.filter, sizeof(g_rt_config.filter), "%s", v);
    v = getenv("IGI_LOG_EXCLUDE");
    if (v && *v)
        snprintf(g_rt_config.exclude_filter, sizeof(g_rt_config.exclude_filter), "%s", v);
    apply_env_bool("IGI_INVENTORY", &g_rt_config.inventory);
    v = getenv("IGI_INVENTORY_FILE");
    if (v && *v)
        snprintf(g_rt_config.inventory_file, sizeof(g_rt_config.inventory_file), "%s", v);
    v = getenv("IGI_GUEST_CALLS_FILE");
    if (v && *v)
        snprintf(g_rt_config.guest_calls_file, sizeof(g_rt_config.guest_calls_file), "%s", v);
    apply_env_bool("IGI_TOOLKIT", &g_rt_config.toolkit_enabled);
    apply_env_bool("IGI_WINDOWED", &g_rt_config.toolkit_windowed);
    apply_env_bool("IGI_TOOLKIT_OVERLAY", &g_rt_config.toolkit_overlay);
    v = getenv("IGI_TOOLKIT_OVERLAY_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_overlay_key, sizeof(g_rt_config.toolkit_overlay_key), "%s", v);
    v = getenv("IGI_TOOLKIT_MENU_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_menu_key, sizeof(g_rt_config.toolkit_menu_key), "%s", v);
    apply_env_bool("IGI_TOOLKIT_CONSOLE", &g_rt_config.toolkit_console);
    v = getenv("IGI_TOOLKIT_CONSOLE_FILE");
    if (v && *v)
        snprintf(g_rt_config.toolkit_console_file, sizeof(g_rt_config.toolkit_console_file), "%s", v);
    v = getenv("IGI_TOOLKIT_CONSOLE_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_console_key, sizeof(g_rt_config.toolkit_console_key), "%s", v);
    apply_env_bool("IGI_TOOLKIT_CAPTURE", &g_rt_config.toolkit_capture);
    v = getenv("IGI_TOOLKIT_CAPTURE_DIR");
    if (v && *v)
        snprintf(g_rt_config.toolkit_capture_dir, sizeof(g_rt_config.toolkit_capture_dir), "%s", v);
    v = getenv("IGI_TOOLKIT_CAPTURE_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_capture_key, sizeof(g_rt_config.toolkit_capture_key), "%s", v);
    apply_env_bool("IGI_TOOLKIT_STATE", &g_rt_config.toolkit_state);
    v = getenv("IGI_TOOLKIT_SAVE_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_save_key, sizeof(g_rt_config.toolkit_save_key), "%s", v);
    v = getenv("IGI_TOOLKIT_LOAD_KEY");
    if (v && *v)
        snprintf(g_rt_config.toolkit_load_key, sizeof(g_rt_config.toolkit_load_key), "%s", v);
    v = getenv("IGI_TOOLKIT_STATE_FILE");
    if (v && *v)
        snprintf(g_rt_config.toolkit_state_file, sizeof(g_rt_config.toolkit_state_file), "%s", v);
    apply_env_bool("IGI_SANDBOX", &g_rt_config.sandbox_enabled);
    v = getenv("IGI_SANDBOX_LEVEL");
    if (v && *v) {
        char *end = NULL;
        long mission = strtol(v, &end, 10);
        if (end && end != v && !*end && mission >= 1 && mission <= 100000)
            g_rt_config.sandbox_level = (int)mission;
        else
            snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                     "IGI_SANDBOX_LEVEL: invalid level '%s' (expected 1..100000)", v);
    }
    apply_env_bool("IGI_SANDBOX_STATUS", &g_rt_config.sandbox_status);
    v = getenv("IGI_SANDBOX_MODULES");
    if (v && *v) {
        /* Comma-separated list of the modules to run: "human,script". */
        for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
            g_rt_config.sandbox_module[index] = 0;
        char list[256];
        snprintf(list, sizeof(list), "%s", v);
        char *cursor = list;
        while (*cursor) {
            char *comma = strchr(cursor, ',');
            if (comma)
                *comma = '\0';
            char *name = trim(cursor);
            if (*name) {
                int module_index = sandbox_module_index(name);
                if (module_index >= 0)
                    g_rt_config.sandbox_module[module_index] = 1;
                else
                    snprintf(g_rt_config.error, sizeof(g_rt_config.error),
                             "IGI_SANDBOX_MODULES: unknown module '%s'", name);
            }
            if (!comma)
                break;
            cursor = comma + 1;
        }
    }
}

static int file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fclose(f);
    return 1;
}

int rt_config_load(const char *game_dir, const char *explicit_path)
{
    g_rt_config.error[0] = '\0';
    g_rt_config.path[0] = '\0';
    sandbox_defaults();

    const char *path = explicit_path;
    if (!path || !*path)
        path = getenv("IGI_CONFIG");

    char candidate[1200];
    int loaded = 0;
    int required = 0;

    if (path && *path) {
        snprintf(candidate, sizeof(candidate), "%s", path);
        required = 1;
    } else {
        if (game_dir && *game_dir) {
            snprintf(candidate, sizeof(candidate), "%s/igi.ini", game_dir);
            if (file_exists(candidate)) {
                path = candidate;
                loaded = 1;
            }
        }
        if (!loaded && file_exists("igi.ini")) {
            snprintf(candidate, sizeof(candidate), "igi.ini");
            path = candidate;
            loaded = 1;
        }
        if (!loaded) {
            const char *env_dir = getenv("IGI_PATH");
            if (env_dir && *env_dir) {
                snprintf(candidate, sizeof(candidate), "%s/igi.ini", env_dir);
                if (file_exists(candidate)) {
                    path = candidate;
                    loaded = 1;
                }
            }
        }
    }

    if (path && *path) {
        if (!file_exists(candidate) && required) {
            /* explicit path may not be normalized into candidate */
            snprintf(candidate, sizeof(candidate), "%s", path);
        }
        if (!file_exists(candidate)) {
            if (required) {
                snprintf(g_rt_config.error, sizeof(g_rt_config.error), "configuration file not found: %s",
                         candidate);
                return -1;
            }
        } else {
            if (parse_file(candidate) != 0)
                return -1;
            snprintf(g_rt_config.path, sizeof(g_rt_config.path), "%s", candidate);
            if (apply_sandbox_profile() != 0)
                return -1;
        }
    }

    apply_env();
    if (g_rt_config.error[0])
        return -1;
    return 0;
}

/* ---- filter and call dispatch diagnostics ------------------------------- */

static int token_match(const char *tok, size_t len, uint32_t addr, const char *name)
{
    while (len && (*tok == ' ' || *tok == '\t')) { tok++; len--; }
    while (len && (tok[len - 1] == ' ' || tok[len - 1] == '\t')) len--;
    if (!len)
        return 0;
    if (name && strlen(name) == len) {
        size_t i = 0;
        while (i < len && tolower((unsigned char)name[i]) == tolower((unsigned char)tok[i]))
            i++;
        if (i == len)
            return 1;
    }
    if (len < 34) {
        char buf[36];
        memcpy(buf, tok, len);
        buf[len] = '\0';
        const char *p = buf;
        if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
            p += 2;
        int all_hex = *p != '\0';
        for (const char *q = p; *q; q++) {
            char ch = *q;
            if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))) {
                all_hex = 0;
                break;
            }
        }
        if (all_hex) {
            char *end = NULL;
            unsigned long v = strtoul(p, &end, 16);
            if (end && *end == '\0' && (uint32_t)v == addr)
                return 1;
        }
    }
    return 0;
}

static int filter_list_has_match(const char *list, uint32_t addr, const char *name)
{
    if (!list || !list[0])
        return 0;
    const char *p = list;
    while (p && *p) {
        const char *comma = strchr(p, ',');
        size_t len = comma ? (size_t)(comma - p) : strlen(p);
        if (token_match(p, len, addr, name))
            return 1;
        if (!comma)
            break;
        p = comma + 1;
    }
    return 0;
}

int rt_config_filter_match(uint32_t addr, const char *name)
{
    /* Include whitelist: an empty include list makes every method eligible. */
    if (g_rt_config.filter[0] && !filter_list_has_match(g_rt_config.filter, addr, name))
        return 0;
    /* Exclude blacklist: a matching method is suppressed from detailed logs. */
    if (g_rt_config.exclude_filter[0] &&
        filter_list_has_match(g_rt_config.exclude_filter, addr, name))
        return 0;
    return 1;
}

uint8_t rt_config_function_key_dik(const char *configured, const char *fallback)
{
    if (!configured[0])
        configured = fallback;
    if (tolower((unsigned char)configured[0]) != 'f')
        return 0;
    char *end = NULL;
    long number = strtol(configured + 1, &end, 10);
    if (!end || *end || number < 1 || number > 12)
        return 0;
    if (number <= 10)
        return (uint8_t)(0x3B + (number - 1));
    return (uint8_t)(number == 11 ? 0x57 : 0x58);
}
