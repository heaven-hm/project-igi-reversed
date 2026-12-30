/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats. */
#include "toolkit_cheats.h"
#include "runtime.h"
#include "toolkit_task.h"
#include "../../src/globals.h"
#include "../../src/human/human.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <string.h>

static int toolkit_health_mode;
static int toolkit_ammo_cheat;
static int toolkit_magz_cheat;
static int toolkit_anaconda_ammo_fix;

static int toolkit_teleport_armed;
static double toolkit_teleport_x, toolkit_teleport_y, toolkit_teleport_z;

static int toolkit_slow_percent = 100;

/* Weather: the mode is the flag; the RainEffect task is the level object the
 * recovered RainEffect_Init registers and RainEffect_Run ticks.  The task is
 * built through the recovered Task_NewHead native (the same way the menu bridge
 * builds its screens), its parameter fields follow RainEffect_Create, and the
 * Changed event builds the Rain object through RainEffect_Changed. */
static int toolkit_weather_mode;
static uint32_t toolkit_weather_task;
static uint32_t toolkit_weather_level;
static int toolkit_weather_applied_rain = -1;

#define TOOLKIT_WEATHER_FIELD_IS_RAIN 0x24u
#define TOOLKIT_WEATHER_FIELD_START 0x28u
#define TOOLKIT_WEATHER_FIELD_END 0x2Cu
#define TOOLKIT_WEATHER_FIELD_ALPHA 0x30u
#define TOOLKIT_WEATHER_FIELD_ALPHA_LAST 0x34u
#define TOOLKIT_WEATHER_FIELD_ACTIVE 0x38u
#define TOOLKIT_WEATHER_TASK_TYPE_OFFSET 0x1Cu

static int toolkit_weapon_armed;
static int toolkit_weapon_id;
static int toolkit_weapon_amount;

/* The humanplayer script fills these through DefineHumanPlayerGeneral.  Speed
 * is the movement scale (HumanPlayer_GetMoveScale); jump is the upward launch
 * velocity used by HumanPlayer_JumpEnter.  Stock values are captured when
 * HumanPlayer_LoadParameters has run, so off restores them exactly. */
static int toolkit_human_parameters_captured;
static int toolkit_speed_enabled;
static int toolkit_jump_enabled;
static float toolkit_speed_value;
static float toolkit_jump_value;
static float toolkit_speed_stock;
static float toolkit_jump_stock;

static float toolkit_read_human_float(uint32_t *slot)
{
    float value;
    memcpy(&value, slot, sizeof(value));
    return value;
}

static void toolkit_write_human_float(uint32_t *slot, float value)
{
    memcpy(slot, &value, sizeof(value));
}

static void toolkit_apply_human_parameters(void)
{
    if (!g_mem || !toolkit_human_parameters_captured)
        return;
    toolkit_write_human_float(&_globalData_0056e1e8,
                              toolkit_speed_enabled ? toolkit_speed_value : toolkit_speed_stock);
    toolkit_write_human_float(&_globalData_0056e1f0,
                              toolkit_jump_enabled ? toolkit_jump_value : toolkit_jump_stock);
}

void toolkit_cheat_capture_human_parameters(void)
{
    if (!g_mem)
        return;
    toolkit_speed_stock = toolkit_read_human_float(&_globalData_0056e1e8);
    toolkit_jump_stock = toolkit_read_human_float(&_globalData_0056e1f0);
    toolkit_human_parameters_captured = 1;
    toolkit_apply_human_parameters();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: human parameters stock speed=%g jump=%g", toolkit_speed_stock,
                   toolkit_jump_stock);
}

void toolkit_cheats_reset(void)
{
    toolkit_health_mode = 0;
    toolkit_ammo_cheat = 0;
    toolkit_magz_cheat = 0;
    toolkit_anaconda_ammo_fix = 0;
    toolkit_teleport_armed = 0;
    toolkit_slow_percent = 100;
    toolkit_weapon_armed = 0;
    toolkit_weather_mode = TOOLKIT_WEATHER_OFF;
    toolkit_speed_enabled = 0;
    toolkit_jump_enabled = 0;
    toolkit_apply_human_parameters();
}

int toolkit_cheat_health(int enabled)
{
    toolkit_health_mode = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: health %s",
                   toolkit_health_mode ? "on" : "off");
    return toolkit_health_mode;
}

int toolkit_cheat_health_enabled(void)
{
    return toolkit_health_mode;
}

/* The toolkit's HUD overlay outlives the 210-tick lifetime of a sent
 * StatusMessage task; StatusMessage_Delete asks this gate before detaching the
 * screen line that still references the message. */
int toolkit_status_message_cleanup(void)
{
    return 1;
}

int toolkit_cheat_ammo(int enabled)
{
    /* The unlimited-ammo branch lives in the weapon state bodies
     * (src/human/HumanPlayer_WeaponReleaseRun.c, HumanPlayer_WeaponPlaceRun.c):
     * they pass the flag to Weapon_UseAmmo and keep the weapon when it is on. */
    toolkit_ammo_cheat = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: ammo %s",
                   toolkit_ammo_cheat ? "on" : "off");
    return toolkit_ammo_cheat;
}

int toolkit_cheat_ammo_enabled(void)
{
    return toolkit_ammo_cheat;
}

int toolkit_cheat_magz(int enabled)
{
    /* The unlimited-magazines branch lives in Gun_FireHandler (src/weapon): the
     * clip counter at +0x144 is not decremented while this gate is on. */
    toolkit_magz_cheat = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: magz %s",
                   toolkit_magz_cheat ? "on" : "off");
    return toolkit_magz_cheat;
}

int toolkit_cheat_magz_enabled(void)
{
    return toolkit_magz_cheat;
}

int toolkit_cheat_anaconda(int enabled)
{
    /* The Anaconda pool selection lives in Gun_ParamChangedHandler (src/weapon):
     * the Colt Anaconda resolves its ammo type by the .44 magnum calibre
     * instead of the retail .357 record it shares with the Desert Eagle. */
    toolkit_anaconda_ammo_fix = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: anaconda %s",
                   toolkit_anaconda_ammo_fix ? "on" : "off");
    return toolkit_anaconda_ammo_fix;
}

int toolkit_cheat_anaconda_enabled(void)
{
    return toolkit_anaconda_ammo_fix;
}

int toolkit_cheat_teleport(double x, double y, double z)
{
    toolkit_teleport_x = x;
    toolkit_teleport_y = y;
    toolkit_teleport_z = z;
    toolkit_teleport_armed = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: teleport to %.2f %.2f %.2f armed", x, y, z);
    return 0;
}

int toolkit_cheat_teleport_pending(void)
{
    return toolkit_teleport_armed;
}

int toolkit_cheat_teleport_take(double *x, double *y, double *z)
{
    if (!toolkit_teleport_armed)
        return 0;
    toolkit_teleport_armed = 0;
    *x = toolkit_teleport_x;
    *y = toolkit_teleport_y;
    *z = toolkit_teleport_z;
    return 1;
}

void toolkit_cheat_note_teleport(double x, double y, double z)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: teleport applied at %.2f %.2f %.2f", x,
                   y, z);
}

int toolkit_cheat_slow(int percent)
{
    if (percent > 100)
        percent = 100;
    if (percent < TOOLKIT_CHEAT_SLOW_MIN)
        percent = TOOLKIT_CHEAT_SLOW_MIN;
    toolkit_slow_percent = percent;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: slow motion %d%%", toolkit_slow_percent);
    return toolkit_slow_percent;
}

int toolkit_cheat_slow_percent(void)
{
    return toolkit_slow_percent;
}

int toolkit_cheat_jump(double value)
{
    toolkit_jump_enabled = 1;
    toolkit_jump_value = (float)value;
    toolkit_apply_human_parameters();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: jump %g", toolkit_jump_value);
    return 0;
}

void toolkit_cheat_jump_off(void)
{
    toolkit_jump_enabled = 0;
    toolkit_apply_human_parameters();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: jump off (%g)", toolkit_jump_stock);
}

double toolkit_cheat_jump_value(void)
{
    if (!toolkit_jump_enabled)
        return (double)toolkit_jump_stock;
    return (double)toolkit_jump_value;
}

int toolkit_cheat_jump_enabled(void)
{
    return toolkit_jump_enabled;
}

int toolkit_cheat_speed(double value)
{
    toolkit_speed_enabled = 1;
    toolkit_speed_value = (float)value;
    toolkit_apply_human_parameters();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: speed %g", toolkit_speed_value);
    return 0;
}

void toolkit_cheat_speed_off(void)
{
    toolkit_speed_enabled = 0;
    toolkit_apply_human_parameters();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: speed off (%g)", toolkit_speed_stock);
}

double toolkit_cheat_speed_value(void)
{
    if (!toolkit_speed_enabled)
        return (double)toolkit_speed_stock;
    return (double)toolkit_speed_value;
}

int toolkit_cheat_speed_enabled(void)
{
    return toolkit_speed_enabled;
}

int toolkit_cheat_weapon(int weapon_id, int amount)
{
    toolkit_weapon_id = weapon_id;
    toolkit_weapon_amount = amount > 0 ? amount : 1;
    toolkit_weapon_armed = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: weapon %d (+%d) armed", weapon_id,
                   toolkit_weapon_amount);
    return 0;
}

int toolkit_cheat_weapon_pending(void)
{
    return toolkit_weapon_armed;
}

int toolkit_cheat_weapon_take(int *weapon_id, int *amount)
{
    if (!toolkit_weapon_armed)
        return 0;
    toolkit_weapon_armed = 0;
    *weapon_id = toolkit_weapon_id;
    *amount = toolkit_weapon_amount;
    return 1;
}

void toolkit_cheat_note_weapon(int weapon_id, int amount, int equipped)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: weapon %d (+%d) %s", weapon_id,
                   amount, equipped ? "equipped" : "added");
}

void toolkit_cheat_note_weapon_ammo(int weapon_id, int loaded, int reserve)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: weapon %d loaded=%d reserve=%d", weapon_id, loaded, reserve);
}

void toolkit_cheat_note_ammo_state(int loaded, int reserve)
{
    static int last_loaded = -1;
    static int last_reserve = -1;
    if (loaded == last_loaded && reserve == last_reserve)
        return;
    last_loaded = loaded;
    last_reserve = reserve;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: ammo state loaded=%d reserve=%d", loaded, reserve);
}

/* ---- weather ------------------------------------------------------------- */

const char *toolkit_cheat_weather_name(void)
{
    switch (toolkit_weather_mode) {
    case TOOLKIT_WEATHER_RAIN:
        return "rain";
    case TOOLKIT_WEATHER_SNOW:
        return "snow";
    default:
        return "off";
    }
}

int toolkit_cheat_weather_mode(void)
{
    return toolkit_weather_mode;
}

int toolkit_cheat_weather(int mode)
{
    if (mode < TOOLKIT_WEATHER_OFF || mode > TOOLKIT_WEATHER_SNOW)
        mode = TOOLKIT_WEATHER_OFF;
    toolkit_weather_mode = mode;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: weather %s",
                   toolkit_cheat_weather_name());
    return toolkit_weather_mode;
}

static uint32_t toolkit_weather_call(const char *name, int argument_count,
                                     const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static uint16_t toolkit_weather_type(void)
{
    static uint32_t name_address;
    static uint16_t type;
    if (type)
        return type;
    if (!name_address)
        name_address = scratch_strdup_permanent("RainEffect");
    if (!name_address)
        return 0u;
    uint32_t arguments[1] = { name_address };
    type = (uint16_t)toolkit_weather_call("TaskType_Find", 1, arguments);
    return type;
}

static uint32_t toolkit_weather_create(uint16_t type, uint32_t level)
{
    uint32_t arguments[3] = { level, (uint32_t)type, 0u };
    uint32_t task = toolkit_weather_call("Task_NewHead", 3, arguments);
    if (!task)
        return 0u;
    /* The defaults RainEffect_Create hands a new effect: traceline start 50 and
     * end 20 (world units), rain alpha 0.3125.  The Is Active VarString is a
     * constant 1 so RainEffect_Run keeps the falling flag requested; the mode
     * itself is enforced by the igi_weather_mode() gate in Rain_SetFalling. */
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_START, 0x42480000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_END, 0x41A00000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_ALPHA, 0x3EA00000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_ALPHA_LAST, 0x3EA00000u);
    /* The Is Active field is a real engine VarString; its text must come from
     * the game's allocator because RainEffect_Delete frees it through
     * VarString_Free/Mem_Free (a toolkit scratch pointer faults there). */
    uint32_t allocate_arguments[2] = { 2u, 1u };
    uint32_t expression = toolkit_weather_call("Mem_Alloc", 2, allocate_arguments);
    if (expression &&
        Guest_MemoryWriteString(expression, 2u, "1"))
        Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_ACTIVE, expression);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-weather: RainEffect task %08X created", task);
    return task;
}

static void toolkit_weather_broadcast(uint32_t task)
{
    uint32_t flag = scratch_strdup_permanent("1");
    if (!flag)
        return;
    Guest_MemoryWriteU8(flag, 1u);
    uint32_t event = toolkit_weather_call("Param_GetChangedEvent", 0, NULL) & 0xFFu;
    uint32_t arguments[3] = { task, event, flag };
    toolkit_weather_call("Task_Broadcast", 3, arguments);
}

/* Release the RainEffect task while its level is still alive. Called before
 * the level's task subtree is freed (Level_Clear / loading screen up); the
 * liveness walk makes a second call or a stale pointer safe. */
void toolkit_weather_release(void)
{
    if (!toolkit_weather_task)
        return;
    uint16_t type = toolkit_weather_type();
    uint32_t level = toolkit_weather_call("Level_Get", 0, NULL);
    if (type && level && level == toolkit_weather_level &&
        toolkit_task_live(level, type, toolkit_weather_task)) {
        uint32_t arguments[1] = { toolkit_weather_task };
        toolkit_weather_call("Task_Delete", 1, arguments);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-weather: RainEffect task %08X removed", toolkit_weather_task);
    }
    toolkit_weather_task = 0u;
    toolkit_weather_applied_rain = -1;
    toolkit_weather_level = 0u;
}

void toolkit_weather_tick(void)
{
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF && !toolkit_weather_task)
        return;
    uint32_t level = toolkit_weather_call("Level_Get", 0, NULL);
    if (!level)
        return;
    if (level != toolkit_weather_level) {
        /* The old level's task subtree belongs to the game and is freed as a
         * whole; drop the cached pointer instead of deleting it. */
        toolkit_weather_level = level;
        toolkit_weather_task = 0u;
        toolkit_weather_applied_rain = -1;
    }
    uint16_t type = toolkit_weather_type();
    if (toolkit_weather_task) {
        if (!type || !toolkit_task_live(level, type, toolkit_weather_task)) {
            toolkit_weather_task = 0u;
            toolkit_weather_applied_rain = -1;
        }
    }
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF) {
        if (toolkit_weather_task) {
            uint32_t arguments[1] = { toolkit_weather_task };
            toolkit_weather_call("Task_Delete", 1, arguments);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-weather: RainEffect task %08X removed", toolkit_weather_task);
        }
        toolkit_weather_task = 0u;
        toolkit_weather_applied_rain = -1;
        return;
    }
    if (!type) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-weather: the RainEffect task type is not registered");
        return;
    }
    if (!toolkit_weather_task) {
        toolkit_weather_task = toolkit_weather_create(type, level);
        if (!toolkit_weather_task)
            return;
        toolkit_weather_applied_rain = -1;
    }
    int desired_rain = toolkit_weather_mode == TOOLKIT_WEATHER_RAIN ? 1 : 0;
    if (toolkit_weather_applied_rain != desired_rain) {
        Guest_MemoryWriteU8(toolkit_weather_task + TOOLKIT_WEATHER_FIELD_IS_RAIN,
                            (uint8_t)desired_rain);
        toolkit_weather_broadcast(toolkit_weather_task);
        toolkit_weather_applied_rain = desired_rain;
        uint32_t enable_arguments[1] = { 1u };
        toolkit_weather_call("Rain_Enable", 1, enable_arguments);
        uint32_t rain_object = 0u;
        Guest_MemoryReadU32(toolkit_weather_task + 0x20u, &rain_object);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-weather: RainEffect task %08X switched to %s (rain %08X)",
                       toolkit_weather_task, toolkit_cheat_weather_name(), rain_object);
    }
}

uint32_t toolkit_cheat_scale_ms(uint32_t milliseconds)
{
    if (toolkit_slow_percent >= 100 || milliseconds == 0u)
        return milliseconds;
    uint32_t scaled =
        (uint32_t)(((uint64_t)milliseconds * (uint64_t)toolkit_slow_percent) / 100u);
    /* A scaled tick must still advance: rounding a 1 ms tick to 0 froze the
     * game's clock until the cheat was turned off. */
    return scaled == 0u ? 1u : scaled;
}

void toolkit_cheats_note_player(uint32_t human)
{
    /* The health-mode branch lives in HumanPlayer_CheckDeath (src/human). */
    (void)human;
    toolkit_weather_tick();
}

