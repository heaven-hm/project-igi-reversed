/* Reversed Mods - modular sandbox: the gates a sandbox run switches off.
 *
 * Every switch is read by the recovered C11 bodies through the inline gates in
 * src/igi.h, so the game's own code takes the decision: with [sandbox] enabled
 * = false the gate reads 1 and the body runs its stock path unchanged, and with
 * the sandbox on the gate reads the [modules] / [sandbox] switch and the body
 * returns before doing the module's work.  Nothing here writes guest memory or
 * calls a native: the sandbox only answers "is this module on".
 */
#include "toolkit_sandbox.h"
#include "config.h"
#include "runtime.h"
#include "toolkit.h"
#include "toolkit_console.h"
#include "../../src/igi.h"

#include <stdio.h>
#include <string.h>

/* The guest's own millisecond tick (kernel32 GetTickCount), the clock the
 * toolkit's other frame-boundary ticks use. */
extern uint32_t win32_tick_count(void);

_Static_assert(IGI_SANDBOX_MODULE_COUNT == TOOLKIT_SANDBOX_MODULE_COUNT,
               "src/igi.h and toolkit_sandbox.h must list the same modules");
_Static_assert(IGI_SANDBOX_SCENE_COUNT == TOOLKIT_SANDBOX_SCENE_COUNT,
               "src/igi.h and toolkit_sandbox.h must list the same scene switches");

/* The recovered natives each switch gates, in the enum order of
 * toolkit_sandbox.h.  This is the table the log prints and the README
 * documents: one [modules] line disables exactly these natives. */
static const char *const toolkit_sandbox_module_native_names[TOOLKIT_SANDBOX_MODULE_COUNT] = {
    "HumanPlayer_Update",
    "HumanPlayer_UpdateWeaponInput, Gun_RunHandler, Gun_FireHandler, Gun_ReloadHandler, Weapon_Fire",
    "AmmoPickup_Run, AmmoPickup_Update, AmmoList_Find",
    "Soldier_RunHandler, Soldier_Update, HumanAI_Update",
    "Vehicle_RunHandler, Car_Run, Heli_Run, Plane_Run, Train_Run, Rotor_Run, Wheel_Run, CarAI_Run",
    "SectorObject_Run, MagicObj_RunHandler, Door_RunHandler, Switch_RunHandler, Cabinet_Run, "
    "Fence_Run, Elevator_RunHandler",
    "LevelScript_Run, Script_Run",
    "HumanCamera_RunHandler, CameraControl_Run, SCamera_Run",
    "StatusMessageScreen_Run, StatusMessageScreen_Draw",
};

static const char *const toolkit_sandbox_scene_native_names[TOOLKIT_SANDBOX_SCENE_COUNT] = {
    "Scene_DrawAll",
    "ModelFile_LoadMeshes",
    "HumanPlayer_InputHandler",
    "Timer_GetMs",
};

#define TOOLKIT_SANDBOX_STATUS_PERIOD_MS 5000u

/* First time each switch blocked a native, so a run records that a gate was
 * reached without logging every frame. */
static unsigned toolkit_sandbox_blocked[TOOLKIT_SANDBOX_MODULE_COUNT];
static unsigned toolkit_sandbox_scene_blocked[TOOLKIT_SANDBOX_SCENE_COUNT];
static uint32_t toolkit_sandbox_status_at;
static unsigned toolkit_sandbox_level_serial;
static int toolkit_sandbox_level_announced;

static uint32_t toolkit_sandbox_now_ms(void)
{
    return win32_tick_count();
}

int toolkit_sandbox_enabled(void)
{
    return g_rt_config.toolkit_enabled && g_rt_config.sandbox_enabled;
}

const char *toolkit_sandbox_module_natives(int module_index)
{
    return module_index >= 0 && module_index < TOOLKIT_SANDBOX_MODULE_COUNT
               ? toolkit_sandbox_module_native_names[module_index]
               : "";
}

const char *toolkit_sandbox_scene_natives(int scene_index)
{
    return scene_index >= 0 && scene_index < TOOLKIT_SANDBOX_SCENE_COUNT
               ? toolkit_sandbox_scene_native_names[scene_index]
               : "";
}

static void toolkit_sandbox_note_blocked(int module_index)
{
    if (__atomic_load_n(&toolkit_sandbox_blocked[module_index], __ATOMIC_RELAXED) != 0u) {
        __atomic_add_fetch(&toolkit_sandbox_blocked[module_index], 1u, __ATOMIC_RELAXED);
        return;
    }
    __atomic_add_fetch(&toolkit_sandbox_blocked[module_index], 1u, __ATOMIC_RELAXED);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: module '%s' off - gate blocks %s",
                   rt_sandbox_module_name(module_index),
                   toolkit_sandbox_module_natives(module_index));
}

static void toolkit_sandbox_note_scene_blocked(int scene_index)
{
    if (__atomic_load_n(&toolkit_sandbox_scene_blocked[scene_index], __ATOMIC_RELAXED) != 0u) {
        __atomic_add_fetch(&toolkit_sandbox_scene_blocked[scene_index], 1u, __ATOMIC_RELAXED);
        return;
    }
    __atomic_add_fetch(&toolkit_sandbox_scene_blocked[scene_index], 1u, __ATOMIC_RELAXED);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: scene '%s' off - gate blocks %s",
                   rt_sandbox_scene_name(scene_index),
                   toolkit_sandbox_scene_natives(scene_index));
}

int toolkit_sandbox_module_enabled(int module_index)
{
    if (!toolkit_sandbox_enabled())
        return 1;
    if (module_index < 0 || module_index >= TOOLKIT_SANDBOX_MODULE_COUNT)
        return 1;
    if (g_rt_config.sandbox_module[module_index])
        return 1;
    toolkit_sandbox_note_blocked(module_index);
    return 0;
}

int toolkit_sandbox_scene_enabled(int scene_index)
{
    if (!toolkit_sandbox_enabled())
        return 1;
    if (scene_index < 0 || scene_index >= TOOLKIT_SANDBOX_SCENE_COUNT)
        return 1;
    if (g_rt_config.sandbox_scene[scene_index])
        return 1;
    toolkit_sandbox_note_scene_blocked(scene_index);
    return 0;
}

/* "L3 script hud | render- models- input- time-": the modules that are running
 * and the scene switches that are on.  The HUD glyph set is upper case, digits
 * and dots, so the text stays readable in the game's own status box. */
int toolkit_sandbox_state_text(char *buffer, size_t size)
{
    if (!buffer || size == 0)
        return 0;
    int written = snprintf(buffer, size, "L%d", g_rt_config.sandbox_level);
    if (written < 0 || (size_t)written >= size)
        return 0;
    size_t used = (size_t)written;
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++) {
        if (!g_rt_config.sandbox_module[index])
            continue;
        char name[16];
        size_t length = 0;
        for (const char *cursor = rt_sandbox_module_name(index);
             cursor && *cursor && length + 1 < sizeof(name); cursor++)
            name[length++] = (char)(*cursor >= 'a' && *cursor <= 'z' ? *cursor - 0x20 : *cursor);
        name[length] = '\0';
        written = snprintf(buffer + used, size - used, " %s", name);
        if (written < 0 || (size_t)written >= size - used)
            return 0;
        used += (size_t)written;
    }
    written = snprintf(buffer + used, size - used, " |");
    if (written < 0 || (size_t)written >= size - used)
        return 0;
    used += (size_t)written;
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++) {
        char name[16];
        size_t length = 0;
        for (const char *cursor = rt_sandbox_scene_name(index);
             cursor && *cursor && length + 1 < sizeof(name); cursor++)
            name[length++] = (char)(*cursor >= 'a' && *cursor <= 'z' ? *cursor - 0x20 : *cursor);
        name[length] = '\0';
        written = snprintf(buffer + used, size - used, " %s%s", name,
                           g_rt_config.sandbox_scene[index] ? "+" : "-");
        if (written < 0 || (size_t)written >= size - used)
            return 0;
        used += (size_t)written;
    }
    return 1;
}

void toolkit_sandbox_reset(void)
{
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        toolkit_sandbox_blocked[index] = 0;
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        toolkit_sandbox_scene_blocked[index] = 0;
    toolkit_sandbox_status_at = 0;
    toolkit_sandbox_level_serial = 0;
    toolkit_sandbox_level_announced = 0;
}

void toolkit_sandbox_init(void)
{
    toolkit_sandbox_reset();
    if (!toolkit_sandbox_enabled())
        return;
    char state[200];
    if (!toolkit_sandbox_state_text(state, sizeof(state)))
        snprintf(state, sizeof(state), "L%d", g_rt_config.sandbox_level);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: %s (level %d, status %d)", state,
                   g_rt_config.sandbox_level, g_rt_config.sandbox_status);
    for (int index = 0; index < TOOLKIT_SANDBOX_MODULE_COUNT; index++)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: modules.%s %s -> %s",
                       rt_sandbox_module_name(index),
                       g_rt_config.sandbox_module[index] ? "on" : "off",
                       g_rt_config.sandbox_module[index] ? "stock"
                                                         : toolkit_sandbox_module_natives(index));
    for (int index = 0; index < TOOLKIT_SANDBOX_SCENE_COUNT; index++)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: sandbox.%s %s -> %s",
                       rt_sandbox_scene_name(index),
                       g_rt_config.sandbox_scene[index] ? "on" : "off",
                       g_rt_config.sandbox_scene[index] ? "stock"
                                                        : toolkit_sandbox_scene_natives(index));
    toolkit_sandbox_level_serial = rt_loading_screen_serial();
}

void toolkit_sandbox_tick(void)
{
    if (!toolkit_sandbox_enabled())
        return;
    unsigned serial = rt_loading_screen_serial();
    uint32_t now = toolkit_sandbox_now_ms();
    if (!toolkit_sandbox_level_announced && serial != toolkit_sandbox_level_serial) {
        toolkit_sandbox_level_announced = 1;
        char state[200];
        if (!toolkit_sandbox_state_text(state, sizeof(state)))
            snprintf(state, sizeof(state), "L%d", g_rt_config.sandbox_level);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-sandbox: level %d loaded with %s",
                       g_rt_config.sandbox_level, state);
    }
    if (!toolkit_sandbox_level_announced || !g_rt_config.sandbox_status)
        return;
    if (toolkit_sandbox_status_at != 0u &&
        now - toolkit_sandbox_status_at < TOOLKIT_SANDBOX_STATUS_PERIOD_MS)
        return;
    toolkit_sandbox_status_at = now;
    char state[200];
    if (toolkit_sandbox_state_text(state, sizeof(state)))
        toolkit_status_message(state);
}
