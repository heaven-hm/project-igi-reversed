/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats. */
#include "toolkit_cheats.h"
#include "runtime.h"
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
 * Changed event builds the Rain object through RainEffect_Changed.  The task
 * and its embedded VarString stay owned by the level: the weather only drives
 * the falling flag and the draw enable, never deletes the task or writes the
 * VarString, so the engine's own RainEffect_Delete tears down a clean object. */
static int toolkit_weather_mode;
static uint32_t toolkit_weather_task;
static uint32_t toolkit_weather_level;
static int toolkit_weather_applied_rain = -1;
static int toolkit_weather_running;

#define TOOLKIT_WEATHER_FIELD_IS_RAIN 0x24u
#define TOOLKIT_WEATHER_FIELD_START 0x28u
#define TOOLKIT_WEATHER_FIELD_END 0x2Cu
#define TOOLKIT_WEATHER_FIELD_ALPHA 0x30u
#define TOOLKIT_WEATHER_FIELD_ALPHA_LAST 0x34u
#define TOOLKIT_WEATHER_FIELD_RAIN 0x20u

static int toolkit_weapon_armed;
static int toolkit_weapon_id;
static int toolkit_weapon_amount;

/* The humanplayer script fills these through DefineHumanPlayerGeneral.  Speed
 * is the movement scale (HumanPlayer_GetMoveScale); jump is the third script
 * parameter, stored by DefineHumanPlayerGeneral in IGI_JUMP_UNIT units. The
 * toolkit exposes it in the script's own units (stock 27) and converts back
 * on apply. Stock values are captured when HumanPlayer_LoadParameters has run,
 * so off restores them exactly. */
static int toolkit_human_parameters_captured;
static int toolkit_speed_enabled;
static int toolkit_jump_enabled;
static float toolkit_speed_value;
static float toolkit_jump_value;
static float toolkit_speed_stock;
static float toolkit_forward_stock;
static float toolkit_jump_stock;

static float toolkit_read_human_float(uint32_t *slot)
{
    float value;
    memcpy(&value, slot, sizeof(value));
    return value;
}

#define TOOLKIT_JUMP_SCALE IGI_JUMP_UNIT
static int toolkit_human_parameters_restore;

int toolkit_cheat_human_parameters_apply(float *speed, float *jump, float *forward)
{
    if (!toolkit_human_parameters_captured || !speed || !jump || !forward)
        return 0;
    if (!toolkit_speed_enabled && !toolkit_jump_enabled && !toolkit_human_parameters_restore)
        return 0;
    if (toolkit_speed_enabled) {
        *speed = toolkit_speed_value;
    } else {
        *speed = toolkit_speed_stock;
    }
    if (toolkit_jump_enabled) {
        double value = toolkit_jump_value > 0.0f ? (double)toolkit_jump_value : 0.0;
        *jump = (float)(value * TOOLKIT_JUMP_SCALE);
        double ratio = toolkit_jump_stock > 0.0f ? value / (double)toolkit_jump_stock : 1.0;
        *forward = (float)((double)toolkit_forward_stock * ratio * IGI_JUMP_UNIT);
    } else {
        *jump = (float)((double)toolkit_jump_stock * TOOLKIT_JUMP_SCALE);
        *forward = (float)((double)toolkit_forward_stock * IGI_JUMP_UNIT);
    }
    toolkit_human_parameters_restore = 0;
    return 1;
}

void toolkit_cheat_capture_human_parameters(void)
{
    if (!g_mem)
        return;
    toolkit_speed_stock = toolkit_read_human_float(&_globalData_0056e1e8);
    toolkit_forward_stock =
        toolkit_read_human_float(&_globalData_0056e1ec) / (float)IGI_JUMP_UNIT;
    toolkit_jump_stock = toolkit_read_human_float(&_globalData_0056e1f0) / (float)TOOLKIT_JUMP_SCALE;
    toolkit_human_parameters_captured = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: human parameters stock speed=%g forward=%g jump=%g",
                   toolkit_speed_stock, toolkit_forward_stock, toolkit_jump_stock);
}

static void toolkit_cheats_builtin_reset(void);

void toolkit_cheats_reset(void)
{
    toolkit_health_mode = 0;
    Human_SetInvulnerable(0);
    toolkit_ammo_cheat = 0;
    toolkit_magz_cheat = 0;
    toolkit_anaconda_ammo_fix = 0;
    toolkit_teleport_armed = 0;
    toolkit_slow_percent = 100;
    toolkit_weapon_armed = 0;
    if (toolkit_speed_enabled || toolkit_jump_enabled)
        toolkit_human_parameters_restore = 1;
    toolkit_weather_mode = TOOLKIT_WEATHER_OFF;
    toolkit_speed_enabled = 0;
    toolkit_jump_enabled = 0;
    toolkit_cheats_builtin_reset();
}

int toolkit_cheat_health(int enabled)
{
    toolkit_health_mode = enabled != 0;
    Human_SetInvulnerable(toolkit_health_mode);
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

/* ---- built-in game cheats (recovered C11 natives) ------------------------ */

#define TOOLKIT_CHEAT_COUNTRY_CHARS 64

static int toolkit_builtin_captured;
static char toolkit_country_stock[TOOLKIT_CHEAT_COUNTRY_CHARS];
static int toolkit_german_stock;
static int toolkit_win_input_stock;
static int toolkit_country_mode;
static int toolkit_hardcore_mode;
static int toolkit_win_input_mode;
static int toolkit_win_input_readback;
static char toolkit_country_readback[TOOLKIT_CHEAT_COUNTRY_CHARS];
static int toolkit_german_readback;

static uint32_t toolkit_builtin_call(const char *name, int argument_count,
                                     const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    return guest_call(context, address, argument_count, arguments);
}

static int toolkit_builtin_available(const char *name)
{
    return src_symbol_address(name) != 0u;
}

static int toolkit_builtin_german(void)
{
    return toolkit_builtin_call("AppContext_IsGerman", 0, NULL) ? 1 : 0;
}

static int toolkit_builtin_win_input(void)
{
    return toolkit_builtin_call("AppContext_GetWinInput", 0, NULL) ? 1 : 0;
}

static const char *toolkit_builtin_country(void)
{
    toolkit_country_readback[0] = '\0';
    uint32_t address = toolkit_builtin_call("AppContext_GetCountry", 0, NULL);
    if (address)
        Guest_MemoryReadString(address, toolkit_country_readback,
                               (uint32_t)sizeof(toolkit_country_readback));
    return toolkit_country_readback;
}

static void toolkit_builtin_capture(void)
{
    if (toolkit_builtin_captured || !Guest_MemoryAvailable())
        return;
    if (!toolkit_builtin_available("AppContext_GetCountry") ||
        !toolkit_builtin_available("AppContext_IsGerman") ||
        !toolkit_builtin_available("AppContext_GetWinInput"))
        return;
    snprintf(toolkit_country_stock, sizeof(toolkit_country_stock), "%s",
             toolkit_builtin_country());
    toolkit_german_stock = toolkit_builtin_german();
    toolkit_win_input_stock = toolkit_builtin_win_input();
    toolkit_builtin_captured = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: builtin stock country='%s' german=%d win_input=%d",
                   toolkit_country_stock, toolkit_german_stock, toolkit_win_input_stock);
}

static void toolkit_cheats_builtin_reset(void)
{
    if (!toolkit_builtin_captured)
        return;
    if (toolkit_country_mode != TOOLKIT_CHEAT_COUNTRY_STOCK)
        toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_STOCK);
    if (toolkit_hardcore_mode)
        toolkit_cheat_hardcore(0);
    if (toolkit_win_input_mode)
        toolkit_cheat_win_input(0);
}

const char *toolkit_cheat_country_name(void)
{
    switch (toolkit_country_mode) {
    case TOOLKIT_CHEAT_COUNTRY_GERMANY:
        return "germany";
    case TOOLKIT_CHEAT_COUNTRY_USA:
        return "usa";
    default:
        return "stock";
    }
}

int toolkit_cheat_country_mode(void)
{
    return toolkit_country_mode;
}

const char *toolkit_cheat_country_value(void)
{
    return toolkit_country_readback;
}

int toolkit_cheat_country_german(void)
{
    return toolkit_german_readback;
}

int toolkit_cheat_country(int mode)
{
    if (mode < TOOLKIT_CHEAT_COUNTRY_STOCK || mode > TOOLKIT_CHEAT_COUNTRY_USA)
        mode = TOOLKIT_CHEAT_COUNTRY_STOCK;
    toolkit_builtin_capture();
    const char *native = "AppContext_SetCountry";
    if (mode == TOOLKIT_CHEAT_COUNTRY_GERMANY) {
        native = "Main_ParseGermanyCB";
        toolkit_builtin_call(native, 0, NULL);
        toolkit_hardcore_mode = 0;
    } else if (mode == TOOLKIT_CHEAT_COUNTRY_USA) {
        native = "Main_ParseUSACB";
        toolkit_builtin_call(native, 0, NULL);
    } else {
        uint32_t stock = scratch_strdup_permanent(toolkit_country_stock);
        if (stock)
            toolkit_builtin_call(native, 1, &stock);
        uint32_t german = (uint32_t)(toolkit_german_stock ? 1 : 0);
        toolkit_builtin_call("AppContext_SetGerman", 1, &german);
    }
    toolkit_country_mode = mode;
    toolkit_builtin_country();
    toolkit_german_readback = toolkit_builtin_german();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: country %s via %s (country='%s' german=%d)",
                   toolkit_cheat_country_name(), native, toolkit_country_readback,
                   toolkit_german_readback);
    return toolkit_country_mode;
}

int toolkit_cheat_hardcore(int enabled)
{
    toolkit_builtin_capture();
    const char *native;
    if (enabled) {
        native = "Main_ParseHardcoreGermanCB";
        toolkit_builtin_call(native, 0, NULL);
        toolkit_hardcore_mode = 1;
    } else {
        native = "AppContext_SetGerman";
        uint32_t german = (uint32_t)(toolkit_german_stock ? 1 : 0);
        toolkit_builtin_call(native, 1, &german);
        toolkit_hardcore_mode = 0;
    }
    toolkit_german_readback = toolkit_builtin_german();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: hardcore %s via %s (german=%d)",
                   toolkit_hardcore_mode ? "on" : "off", native, toolkit_german_readback);
    return toolkit_hardcore_mode;
}

int toolkit_cheat_hardcore_enabled(void)
{
    return toolkit_hardcore_mode;
}

int toolkit_cheat_win_input(int enabled)
{
    toolkit_builtin_capture();
    const char *native;
    if (enabled) {
        native = "Main_ParseWinInputCB";
        toolkit_builtin_call(native, 0, NULL);
        toolkit_win_input_mode = 1;
    } else {
        native = "AppContext_SetWinInput";
        uint32_t stock = (uint32_t)(toolkit_win_input_stock ? 1 : 0);
        toolkit_builtin_call(native, 1, &stock);
        toolkit_win_input_mode = 0;
    }
    toolkit_win_input_readback = toolkit_builtin_win_input();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: wininput %s via %s (win_input=%d)",
                   toolkit_win_input_mode ? "on" : "off", native, toolkit_win_input_readback);
    return toolkit_win_input_mode;
}

int toolkit_cheat_win_input_enabled(void)
{
    return toolkit_win_input_mode;
}

int toolkit_cheat_win_input_value(void)
{
    return toolkit_win_input_readback;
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
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: jump %g", toolkit_jump_value);
    return 0;
}

void toolkit_cheat_jump_off(void)
{
    if (toolkit_jump_enabled)
        toolkit_human_parameters_restore = 1;
    toolkit_jump_enabled = 0;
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
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: speed %g", toolkit_speed_value);
    return 0;
}

void toolkit_cheat_speed_off(void)
{
    if (toolkit_speed_enabled)
        toolkit_human_parameters_restore = 1;
    toolkit_speed_enabled = 0;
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
     * end 20 (world units), rain alpha 0.3125.  Its Is Active VarString is left
     * exactly as RainEffect_Create initialised it (an empty VarString the level
     * owns); the falling flag comes from the weather tick through
     * Rain_SetFalling instead of an expression, and the mode is enforced by the
     * igi_weather_mode() gate in Rain_SetFalling. */
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_START, 0x42480000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_END, 0x41A00000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_ALPHA, 0x3EA00000u);
    Guest_MemoryWriteU32(task + TOOLKIT_WEATHER_FIELD_ALPHA_LAST, 0x3EA00000u);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-weather: RainEffect task %08X created", task);
    return task;
}

static void toolkit_weather_set_falling(uint32_t task, int falling)
{
    uint32_t rain = 0u;
    if (!Guest_MemoryReadU32(task + TOOLKIT_WEATHER_FIELD_RAIN, &rain) || !rain)
        return;
    uint32_t arguments[2] = { rain, (uint32_t)(falling ? 1u : 0u) };
    toolkit_weather_call("Rain_SetFalling", 2, arguments);
}

static void toolkit_weather_set_enabled(int enabled)
{
    uint32_t arguments[1] = { (uint32_t)(enabled ? 1u : 0u) };
    toolkit_weather_call("Rain_Enable", 1, arguments);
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

void toolkit_weather_level_reset(void)
{
    toolkit_weather_task = 0u;
    toolkit_weather_applied_rain = -1;
    toolkit_weather_running = 0;
}

void toolkit_weather_tick(void)
{
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF && !toolkit_weather_running)
        return;
    uint32_t level = toolkit_weather_call("Level_Get", 0, NULL);
    if (!level)
        return;
    if (level != toolkit_weather_level) {
        toolkit_weather_level = level;
        toolkit_weather_task = 0u;
        toolkit_weather_applied_rain = -1;
        toolkit_weather_running = 0;
    }
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF) {
        /* Off stops the effect through the task the level owns: the falling
         * flag goes down so the drops fade out and the draw pass is turned off
         * again.  The task itself is never deleted here; the engine frees it
         * with the level. */
        if (toolkit_weather_task) {
            toolkit_weather_set_falling(toolkit_weather_task, 0);
            toolkit_weather_set_enabled(0);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-weather: RainEffect task %08X stopped",
                           toolkit_weather_task);
        }
        toolkit_weather_task = 0u;
        toolkit_weather_applied_rain = -1;
        toolkit_weather_running = 0;
        return;
    }
    uint16_t type = toolkit_weather_type();
    if (!type) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-weather: the RainEffect task type is not registered");
        return;
    }
    if (toolkit_weather_task) {
        uint16_t task_type = 0u;
        if (!Guest_TaskType(toolkit_weather_task, &task_type) || task_type != type) {
            toolkit_weather_task = 0u;
            toolkit_weather_applied_rain = -1;
        }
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
        toolkit_weather_set_enabled(1);
        uint32_t rain_object = 0u;
        Guest_MemoryReadU32(toolkit_weather_task + TOOLKIT_WEATHER_FIELD_RAIN, &rain_object);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-weather: RainEffect task %08X switched to %s (rain %08X)",
                       toolkit_weather_task, toolkit_cheat_weather_name(), rain_object);
    }
    /* The task's Is Active VarString is the level's empty one, so the falling
     * flag is driven here every frame instead of through a script expression. */
    toolkit_weather_set_falling(toolkit_weather_task, 1);
    toolkit_weather_running = 1;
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
    if (!toolkit_human_parameters_captured)
        toolkit_cheat_capture_human_parameters();
    /* Reassert the engine invulnerability flag on the current Game object
     * while Health is on, so a level reset cannot silently drop it. */
    if (toolkit_health_mode)
        Human_SetInvulnerable(1);
    (void)human;
    toolkit_weather_tick();
}

