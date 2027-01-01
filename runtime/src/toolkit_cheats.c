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
/* Alarm and security-camera switches default to the retail behaviour. */
static int toolkit_alarm_enabled = 1;
static int toolkit_scamera_enabled = 1;
#define TOOLKIT_CAMERA_NOTE_LIMIT 64
static uint32_t toolkit_scamera_noted[TOOLKIT_CAMERA_NOTE_LIMIT];
static int toolkit_scamera_noted_count;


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
#define TOOLKIT_WEATHER_MAX_TASKS 4
#define TOOLKIT_WEATHER_TASK_ID_LIMIT 0xFFFu

static int toolkit_weather_mode;
static uint32_t toolkit_weather_level;
static uint32_t toolkit_weather_tasks[TOOLKIT_WEATHER_MAX_TASKS];
static int toolkit_weather_task_applied[TOOLKIT_WEATHER_MAX_TASKS];
static int toolkit_weather_task_count;
static uint32_t toolkit_weather_owned_task;
static unsigned int toolkit_weather_scan_counter;
static uint32_t toolkit_weather_last_tick;
static uint32_t toolkit_weather_scan_at;
static int toolkit_weather_running;

extern uint32_t win32_tick_count(void);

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
    toolkit_alarm_enabled = 1;
    toolkit_scamera_enabled = 1;
    toolkit_scamera_noted_count = 0;
    toolkit_speed_enabled = 0;
    toolkit_jump_enabled = 0;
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

void toolkit_cheat_note_camera_mask(uint32_t lens, uint32_t previous_mask, uint32_t new_mask)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: camera lens %08X detect mask %08X -> %08X", (unsigned)lens,
                   (unsigned)previous_mask, (unsigned)new_mask);
}

void toolkit_cheat_note_alarm_state(uint32_t control, uint32_t cleared_alarm)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: alarm control %08X cleared alarm %u",
                   (unsigned)control, (unsigned)cleared_alarm);
}

static void toolkit_scamera_forget_notes(void)
{
    toolkit_scamera_noted_count = 0;
}

void toolkit_cheat_note_camera_active(uint32_t camera, uint32_t previous_active,
                                      uint32_t new_active)
{
    /* The on flag is cleared every tick while the toggle is off, so report each
     * camera once per switch rather than once per frame. */
    if (new_active == 0) {
        for (int index = 0; index < toolkit_scamera_noted_count; index++)
            if (toolkit_scamera_noted[index] == camera)
                return;
        if (toolkit_scamera_noted_count < TOOLKIT_CAMERA_NOTE_LIMIT)
            toolkit_scamera_noted[toolkit_scamera_noted_count++] = camera;
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: camera task %08X On Expression offline (on flag %u -> %u)",
                   (unsigned)camera, (unsigned)previous_active, (unsigned)new_active);
}

/* The alarm toggle stops the level's own alarm expression from firing.  The
 * guest AlarmControl_Run evaluates the Trigger Expression (control+0x2AC) and
 * the Alarm Expression (control+0x2FC) through VarString_HasExpr every frame;
 * hiding those two VarStrings keeps them from writing isTrigger/isAlarm, so
 * the stored alarm stays clear alongside the IsAlarm/IsLastAlarm gates.
 * Driving AlarmControl_Deactivate instead is wrong here: it removes the
 * script symbol AlarmControl_<id>.isAlarm and a mission script that reads it
 * aborts with "Unknown identifier". */
#define TOOLKIT_ALARM_CONTROL_MAX 16
static uint32_t toolkit_alarm_controls[TOOLKIT_ALARM_CONTROL_MAX];
static int toolkit_alarm_control_count;

void toolkit_cheat_note_alarm_control(uint32_t control)
{
    if (control == 0u)
        return;
    for (int index = 0; index < toolkit_alarm_control_count; index++)
        if (toolkit_alarm_controls[index] == control)
            return;
    if (toolkit_alarm_control_count >= TOOLKIT_ALARM_CONTROL_MAX)
        return;
    toolkit_alarm_controls[toolkit_alarm_control_count++] = control;
}

int toolkit_cheat_alarm_expr_hidden(uint32_t varstring)
{
    if (toolkit_alarm_enabled || varstring == 0u)
        return 0;
    for (int index = 0; index < toolkit_alarm_control_count; index++) {
        uint32_t control = toolkit_alarm_controls[index];
        if (control != 0u &&
            (varstring == control + 0x2ACu || varstring == control + 0x2FCu)) {
            static uint32_t reported[TOOLKIT_ALARM_CONTROL_MAX * 2];
            static int reported_count;
            int seen = 0;
            for (int slot = 0; slot < reported_count; slot++)
                if (reported[slot] == varstring)
                    seen = 1;
            if (!seen && reported_count < TOOLKIT_ALARM_CONTROL_MAX * 2) {
                reported[reported_count++] = varstring;
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                               "toolkit-cheat: alarm control %08X expression %08X hidden",
                               (unsigned)control, (unsigned)varstring);
            }
            return 1;
        }
    }
    return 0;
}

/* An alarm that is already ringing when the switch goes off has to stop at
 * once: AlarmLight_Run is not an active native, so its gate never runs.  Each
 * live AlarmLight is forced off here (its siren sound stopped, the off model
 * restored, the game's own AlarmLight_Deactivate called). */
#define TOOLKIT_ALARM_LIGHT_MAX 16
static uint32_t toolkit_alarm_lights[TOOLKIT_ALARM_LIGHT_MAX];
static uint8_t toolkit_alarm_light_forced_off[TOOLKIT_ALARM_LIGHT_MAX];
static int toolkit_alarm_light_count;

#define TOOLKIT_ALARM_SIREN_MAX 16
static uint32_t toolkit_alarm_sirens[TOOLKIT_ALARM_SIREN_MAX];
static uint8_t toolkit_alarm_siren_stopped[TOOLKIT_ALARM_SIREN_MAX];
static int toolkit_alarm_siren_count;

void toolkit_cheat_note_alarm_light(uint32_t light)
{
    if (light == 0u)
        return;
    for (int index = 0; index < toolkit_alarm_light_count; index++)
        if (toolkit_alarm_lights[index] == light)
            return;
    if (toolkit_alarm_light_count >= TOOLKIT_ALARM_LIGHT_MAX)
        return;
    toolkit_alarm_lights[toolkit_alarm_light_count] = light;
    toolkit_alarm_light_forced_off[toolkit_alarm_light_count] = 0;
    toolkit_alarm_light_count++;
}

static void toolkit_cheat_note_siren(uint32_t siren)
{
    if (siren == 0u)
        return;
    for (int index = 0; index < toolkit_alarm_siren_count; index++)
        if (toolkit_alarm_sirens[index] == siren)
            return;
    if (toolkit_alarm_siren_count >= TOOLKIT_ALARM_SIREN_MAX)
        return;
    toolkit_alarm_sirens[toolkit_alarm_siren_count] = siren;
    toolkit_alarm_siren_stopped[toolkit_alarm_siren_count] = 0;
    toolkit_alarm_siren_count++;
}

static void toolkit_alarm_stop_siren(Ctx *context, uint32_t siren, int index)
{
    uint32_t sound = 0u;
    uint32_t stop_address = src_symbol_address("Sound_Stop");
    for (uint32_t offset = 0x2C8u; offset <= 0x2CCu; offset += 4u) {
        Guest_MemoryReadU32(siren + offset, &sound);
        if (sound != 0u) {
            if (stop_address) {
                uint32_t stop_arguments[1] = { sound };
                guest_call(context, stop_address, 1, stop_arguments);
            }
            Guest_MemoryWriteU32(siren + offset, 0u);
        }
    }
    Guest_MemoryWriteU8(siren + 0x2D0u, 0u);
    Guest_MemoryWriteU8(siren + 0x2D1u, 0u);
    toolkit_alarm_siren_stopped[index] = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: siren %08X stopped", (unsigned)siren);
}

static void toolkit_alarm_force_light_off(Ctx *context, uint32_t light, int index)
{
    uint32_t sound = 0u;
    Guest_MemoryReadU32(light + 0x1F4u, &sound);
    if (sound != 0u) {
        uint32_t stop_address = src_symbol_address("Sound_Stop");
        if (stop_address) {
            uint32_t stop_arguments[1] = { sound };
            guest_call(context, stop_address, 1, stop_arguments);
        }
        Guest_MemoryWriteU32(light + 0x1F4u, 0u);
    }
    Guest_MemoryWriteU8(light + 0x1A0u, 0u);
    uint32_t find_address = src_symbol_address("VirModel_Find");
    uint32_t set_model_address = src_symbol_address("RigidDynCubeObj_SetModel");
    if (find_address && set_model_address) {
        uint32_t find_arguments[1] = { light + 0x130u };
        uint32_t model = guest_call(context, find_address, 1, find_arguments);
        uint32_t set_arguments[2] = { light, model };
        guest_call(context, set_model_address, 2, set_arguments);
    }
    uint32_t deactivate_address = src_symbol_address("AlarmLight_Deactivate");
    if (deactivate_address) {
        uint32_t deactivate_arguments[1] = { light };
        guest_call(context, deactivate_address, 1, deactivate_arguments);
    }
    toolkit_alarm_light_forced_off[index] = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-cheat: alarm light %08X deactivated (siren %08X stopped)",
                   (unsigned)light, (unsigned)sound);
}

/* The AlarmLight tasks hang in the same task list as the AlarmControl task
 * (they are siblings, not children of the level or game root, so
 * Task_FindChild reaches neither), so walk from each tracked AlarmControl's
 * list node and take every sibling of the AlarmLight task type. */
static void toolkit_alarm_discover_lights(Ctx *context)
{
    static uint32_t name_address;
    static uint16_t light_type;
    if (!light_type) {
        uint32_t type_find = src_symbol_address("TaskType_Find");
        if (!type_find)
            return;
        if (!name_address) {
            name_address = scratch_strdup_permanent("AlarmLight");
            if (!name_address)
                return;
        }
        uint32_t type_arguments[1] = { name_address };
        light_type = (uint16_t)(guest_call(context, type_find, 1, type_arguments) & 0xFFFFu);
        if (!light_type)
            return;
    }
    /* The alarm tick runs on every message pump, so the type name is allocated
     * once: a permanent block per tick exhausted the scratch arena within
     * minutes of switching the alarm off. */
    static uint32_t siren_name;
    if (!siren_name)
        siren_name = scratch_strdup_permanent("Siren");
    uint32_t type_find = src_symbol_address("TaskType_Find");
    uint32_t siren_type_arguments[1] = { siren_name };
    uint16_t siren_type = 0u;
    if (siren_name && type_find)
        siren_type = (uint16_t)(guest_call(context, type_find, 1, siren_type_arguments) & 0xFFFFu);
    for (int anchor = 0; anchor < toolkit_alarm_control_count; anchor++) {
        uint32_t task = toolkit_alarm_controls[anchor];
        uint32_t start_task = task;
        for (int step = 0; task != 0u && step < 256; step++) {
            uint32_t next = 0u;
            if (!Guest_MemoryReadU32(task, &next) || next == 0u)
                break;
            uint16_t task_type = 0u;
            if (Guest_TaskType(next, &task_type)) {
                if (task_type == light_type)
                    toolkit_cheat_note_alarm_light(next);
                else if (siren_type && task_type == siren_type)
                    toolkit_cheat_note_siren(next);
            }
            if (next == start_task)
                break;
            task = next;
        }
    }
}

void toolkit_alarm_tick(void)
{
    Ctx *context = rt_current_ctx();
    if (!context)
        return;
    if (!toolkit_alarm_enabled)
        toolkit_alarm_discover_lights(context);
    if (toolkit_alarm_light_count == 0)
        return;
    for (int index = 0; index < toolkit_alarm_light_count; index++) {
        uint32_t light = toolkit_alarm_lights[index];
        if (light == 0u)
            continue;
        if (!toolkit_alarm_enabled) {
            if (!toolkit_alarm_light_forced_off[index])
                toolkit_alarm_force_light_off(context, light, index);
        } else if (toolkit_alarm_light_forced_off[index]) {
            /* Reactivating through AlarmLight_Activate re-registers its script
             * symbols; the level's alarm lights all resolve to the same
             * "AlarmLight_-1.isOn" name, and the second register faults with
             * "already registered in hash table".  No level script reads an
             * AlarmLight symbol, so leave the symbols removed and only clear
             * the forced-off mark: the light's own Run re-triggers the alarm
             * the normal way. */
            toolkit_alarm_light_forced_off[index] = 0;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: alarm light %08X released",
                           (unsigned)light);
        }
    }
    for (int index = 0; index < toolkit_alarm_siren_count; index++) {
        uint32_t siren = toolkit_alarm_sirens[index];
        if (siren == 0u)
            continue;
        if (!toolkit_alarm_enabled) {
            if (!toolkit_alarm_siren_stopped[index])
                toolkit_alarm_stop_siren(context, siren, index);
        } else {
            toolkit_alarm_siren_stopped[index] = 0;
        }
    }
}

void toolkit_alarm_level_reset(void)
{
    toolkit_alarm_control_count = 0;
    toolkit_alarm_light_count = 0;
    toolkit_alarm_siren_count = 0;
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
    if (!(value >= TOOLKIT_CHEAT_JUMP_MIN && value <= TOOLKIT_CHEAT_JUMP_MAX)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-cheat: jump %g out of range (%.0f..%.0f)", value,
                       TOOLKIT_CHEAT_JUMP_MIN, TOOLKIT_CHEAT_JUMP_MAX);
        return -1;
    }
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
    if (!(value >= TOOLKIT_CHEAT_SPEED_MIN && value <= TOOLKIT_CHEAT_SPEED_MAX)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-cheat: speed %g out of range (%.1f..%.0f)", value,
                       TOOLKIT_CHEAT_SPEED_MIN, TOOLKIT_CHEAT_SPEED_MAX);
        return -1;
    }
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

/* ---- alarm and security cameras ------------------------------------------ */

int toolkit_cheat_alarm(int enabled)
{
    toolkit_alarm_enabled = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: alarm %s",
                   toolkit_alarm_enabled ? "on" : "off");
    return toolkit_alarm_enabled;
}

int toolkit_cheat_alarm_enabled(void)
{
    return toolkit_alarm_enabled;
}

int toolkit_cheat_scamera(int enabled)
{
    toolkit_scamera_enabled = enabled != 0;
    toolkit_scamera_forget_notes();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: camera %s",
                   toolkit_scamera_enabled ? "on" : "off");
    return toolkit_scamera_enabled;
}

int toolkit_cheat_scamera_enabled(void)
{
    return toolkit_scamera_enabled;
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
    static uint32_t flag;
    if (!flag)
        flag = scratch_strdup_permanent("1");
    if (!flag)
        return;
    Guest_MemoryWriteU8(flag, 1u);
    uint32_t event = toolkit_weather_call("Param_GetChangedEvent", 0, NULL) & 0xFFu;
    uint32_t arguments[3] = { task, event, flag };
    toolkit_weather_call("Task_Broadcast", 3, arguments);
}

static void toolkit_weather_forget_tasks(void)
{
    toolkit_weather_task_count = 0;
    for (int index = 0; index < TOOLKIT_WEATHER_MAX_TASKS; index++) {
        toolkit_weather_tasks[index] = 0u;
        toolkit_weather_task_applied[index] = -1;
    }
}

/* The level data carries its own RainEffect task on the snow levels (the level
 * script instantiates it, often after the level starts), so the weather adopts
 * those instead of adding a second precipitation effect: every RainEffect task
 * is collected and switched in place. */
static int toolkit_weather_collect(uint32_t level, uint16_t type)
{
    uint32_t previous_tasks[TOOLKIT_WEATHER_MAX_TASKS];
    int previous_applied[TOOLKIT_WEATHER_MAX_TASKS];
    int previous_count = toolkit_weather_task_count;
    for (int index = 0; index < TOOLKIT_WEATHER_MAX_TASKS; index++) {
        previous_tasks[index] = toolkit_weather_tasks[index];
        previous_applied[index] = toolkit_weather_task_applied[index];
    }
    toolkit_weather_forget_tasks();
    uint32_t arguments[2] = { level, (uint32_t)type };
    uint32_t task = toolkit_weather_call("Task_FindChild", 2, arguments);
    while (task && toolkit_weather_task_count < TOOLKIT_WEATHER_MAX_TASKS) {
        toolkit_weather_tasks[toolkit_weather_task_count++] = task;
        uint32_t next_arguments[2] = { task, (uint32_t)type };
        task = toolkit_weather_call("Task_FindNext", 2, next_arguments);
    }
    /* A level effect is not always a direct child of the level task, so the
     * task table is scanned by id when the child walk found nothing. */
    if (toolkit_weather_task_count == 0) {
        for (uint32_t id = 1u; id <= TOOLKIT_WEATHER_TASK_ID_LIMIT; id++) {
            uint32_t id_argument = id;
            uint32_t found = toolkit_weather_call("Task_FindById", 1, &id_argument);
            if (!found)
                continue;
            if (toolkit_weather_task_count >= TOOLKIT_WEATHER_MAX_TASKS)
                continue;
            uint16_t found_type = 0u;
            if (!Guest_TaskType(found, &found_type) || found_type != type)
                continue;
            if (toolkit_weather_task_count == 0 ||
                toolkit_weather_tasks[toolkit_weather_task_count - 1] != found)
                toolkit_weather_tasks[toolkit_weather_task_count++] = found;
        }
    }
    for (int index = 0; index < toolkit_weather_task_count; index++)
        for (int old = 0; old < previous_count; old++)
            if (previous_tasks[old] == toolkit_weather_tasks[index])
                toolkit_weather_task_applied[index] = previous_applied[old];
    return toolkit_weather_task_count;
}

static int toolkit_weather_tasks_live(uint16_t type)
{
    for (int index = 0; index < toolkit_weather_task_count; index++) {
        uint16_t task_type = 0u;
        if (!Guest_TaskType(toolkit_weather_tasks[index], &task_type) || task_type != type)
            return 0;
    }
    return 1;
}

void toolkit_weather_level_reset(void)
{
    toolkit_weather_forget_tasks();
    toolkit_weather_owned_task = 0u;
    toolkit_weather_running = 0;
}

void toolkit_weather_tick(void)
{
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF && !toolkit_weather_running)
        return;
    /* The tick is driven from the message pump, which runs many times a frame;
     * the effect only needs one update per frame. */
    uint32_t now = win32_tick_count();
    if ((uint32_t)(now - toolkit_weather_last_tick) < 16u)
        return;
    toolkit_weather_last_tick = now;
    uint32_t level = toolkit_weather_call("Level_Get", 0, NULL);
    if (!level)
        return;
    if (level != toolkit_weather_level) {
        toolkit_weather_level = level;
        toolkit_weather_forget_tasks();
        toolkit_weather_owned_task = 0u;
        toolkit_weather_scan_counter = 0u;
        toolkit_weather_running = 0;
    }
    if (toolkit_weather_mode == TOOLKIT_WEATHER_OFF) {
        /* Off stops the effects through the tasks the level owns: the falling
         * flag goes down so the drops fade out and the draw pass is turned off
         * again.  The tasks themselves are never deleted here; the engine frees
         * them with the level. */
        if (toolkit_weather_task_count > 0) {
            for (int index = 0; index < toolkit_weather_task_count; index++)
                toolkit_weather_set_falling(toolkit_weather_tasks[index], 0);
            toolkit_weather_set_enabled(0);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-weather: %d RainEffect task(s) stopped",
                           toolkit_weather_task_count);
        }
        toolkit_weather_forget_tasks();
        toolkit_weather_running = 0;
        return;
    }
    uint16_t type = toolkit_weather_type();
    if (!type) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-weather: the RainEffect task type is not registered");
        return;
    }
    /* The level script may instantiate its own RainEffect task after the level
     * starts, so the task list is re-read on the first frame and then once a
     * second while a mode is on. */
    toolkit_weather_scan_counter++;
    if (toolkit_weather_task_count == 0 || !toolkit_weather_tasks_live(type) ||
        (uint32_t)(now - toolkit_weather_scan_at) >= 1000u) {
        toolkit_weather_scan_at = now;
        toolkit_weather_scan_counter = 0u;
        int found = toolkit_weather_collect(level, type);
        int owned_index = -1;
        for (int index = 0; index < found; index++)
            if (toolkit_weather_owned_task && toolkit_weather_tasks[index] == toolkit_weather_owned_task)
                owned_index = index;
        if (toolkit_weather_owned_task && (found > 1 || owned_index < 0)) {
            /* The level's own effect appeared: release the task the weather
             * built so only the level's precipitation renders. */
            uint32_t owned = toolkit_weather_owned_task;
            toolkit_weather_owned_task = 0u;
            if (owned_index >= 0) {
                for (int index = owned_index; index + 1 < found; index++) {
                    toolkit_weather_tasks[index] = toolkit_weather_tasks[index + 1];
                    toolkit_weather_task_applied[index] = toolkit_weather_task_applied[index + 1];
                }
                toolkit_weather_task_count = found - 1;
            }
            uint32_t delete_arguments[1] = { owned };
            toolkit_weather_call("Task_Delete", 1, delete_arguments);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-weather: the level's RainEffect task takes over (%d)",
                           toolkit_weather_task_count);
        }
        if (toolkit_weather_task_count == 0) {
            uint32_t created = toolkit_weather_create(type, level);
            if (!created)
                return;
            toolkit_weather_tasks[0] = created;
            toolkit_weather_task_applied[0] = -1;
            toolkit_weather_task_count = 1;
            toolkit_weather_owned_task = created;
        }
    }
    int desired_rain = toolkit_weather_mode == TOOLKIT_WEATHER_RAIN ? 1 : 0;
    int switched = 0;
    for (int index = 0; index < toolkit_weather_task_count; index++) {
        uint32_t task = toolkit_weather_tasks[index];
        if (toolkit_weather_task_applied[index] != desired_rain) {
            Guest_MemoryWriteU8(task + TOOLKIT_WEATHER_FIELD_IS_RAIN, (uint8_t)desired_rain);
            toolkit_weather_broadcast(task);
            toolkit_weather_task_applied[index] = desired_rain;
            switched = 1;
            uint32_t rain_object = 0u;
            Guest_MemoryReadU32(task + TOOLKIT_WEATHER_FIELD_RAIN, &rain_object);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-weather: RainEffect task %08X switched to %s (rain %08X)",
                           task, toolkit_cheat_weather_name(), rain_object);
        }
        /* The level task's Is Active VarString is the level's own expression, so
         * the falling flag is driven here every frame as well. */
        toolkit_weather_set_falling(task, 1);
    }
    if (switched)
        toolkit_weather_set_enabled(1);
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

