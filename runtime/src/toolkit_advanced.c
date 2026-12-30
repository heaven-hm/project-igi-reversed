/* Reversed Mods - advanced edition (IGI_MODS_ADVANCED) helpers; see
 * runtime/include/toolkit_advanced.h.  The basic edition compiles an empty
 * translation unit and never registers the pages or console commands. */
#if defined(IGI_MODS_ADVANCED)

#include "toolkit_advanced.h"
#include "toolkit_menu.h"
#include "runtime.h"
#include "../../src/typed_globals.h"

#include <string.h>

static int toolkit_advanced_player_captured;
static int toolkit_advanced_entered[TOOLKIT_ADVANCED_PARAM_COUNT];
static double toolkit_advanced_value[TOOLKIT_ADVANCED_PARAM_COUNT];
static float toolkit_advanced_stock[TOOLKIT_ADVANCED_PARAM_COUNT];

/* Jump/air speeds are stored in engine units; the authored qvm value is km/h
 * and the menu shows km/h x10.  The conversion factor is the two static
 * constants next to the globals (same pair project-igi-mod-base reads), and a
 * zero factor falls back to the raw value rather than inventing a scale. */
static float toolkit_advanced_kmh_scale(void)
{
    float scale = kVelScale * kRise;
    return scale != 0.0f ? scale : 1.0f;
}

static int toolkit_advanced_is_speed(int param)
{
    return param == TOOLKIT_ADVANCED_PARAM_JUMP_SPEED ||
           param == TOOLKIT_ADVANCED_PARAM_JUMP_HEIGHT ||
           param == TOOLKIT_ADVANCED_PARAM_AIR_SPEED;
}

static float *toolkit_advanced_param_slot(int param)
{
    switch (param) {
    case TOOLKIT_ADVANCED_PARAM_MOVE_SCALE:
        return &gMoveScale;
    case TOOLKIT_ADVANCED_PARAM_JUMP_SPEED:
        return &gJumpSpeed;
    case TOOLKIT_ADVANCED_PARAM_JUMP_HEIGHT:
        return &gJumpUp;
    case TOOLKIT_ADVANCED_PARAM_AIR_SPEED:
        return &gHumanAirSpeed;
    case TOOLKIT_ADVANCED_PARAM_DAMAGE_SCALE:
        return &gMaxDamage;
    case TOOLKIT_ADVANCED_PARAM_FENCE_DAMAGE:
        return &gFenceDamage;
    default:
        return NULL;
    }
}

static double toolkit_advanced_display_from_raw(int param, float raw)
{
    if (toolkit_advanced_is_speed(param))
        return (double)(raw / toolkit_advanced_kmh_scale()) * 10.0;
    return (double)raw * 100.0;
}

static float toolkit_advanced_raw_from_display(int param, double displayed)
{
    if (toolkit_advanced_is_speed(param))
        return (float)(displayed / 10.0) * toolkit_advanced_kmh_scale();
    return (float)(displayed / 100.0);
}

void toolkit_advanced_player_capture(void)
{
    if (!g_mem)
        return;
    for (int param = 0; param < TOOLKIT_ADVANCED_PARAM_COUNT; param++) {
        float *slot = toolkit_advanced_param_slot(param);
        if (slot)
            toolkit_advanced_stock[param] = *slot;
    }
    toolkit_advanced_player_captured = 1;
}

int toolkit_advanced_player_set(int param, double displayed)
{
    float *slot = toolkit_advanced_param_slot(param);
    if (!slot || displayed < 0.0 || !g_mem)
        return 0;
    if (!toolkit_advanced_player_captured)
        toolkit_advanced_player_capture();
    toolkit_advanced_value[param] = displayed;
    toolkit_advanced_entered[param] = 1;
    *slot = toolkit_advanced_raw_from_display(param, displayed);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: player control %d = %.1f", param,
                   displayed);
    return 1;
}

double toolkit_advanced_player_display(int param)
{
    float *slot = toolkit_advanced_param_slot(param);
    if (!slot || !g_mem)
        return 0.0;
    if (toolkit_advanced_entered[param])
        return toolkit_advanced_value[param];
    return toolkit_advanced_display_from_raw(param, *slot);
}

int toolkit_advanced_player_apply(void)
{
    if (!g_mem)
        return 0;
    if (!toolkit_advanced_player_captured)
        toolkit_advanced_player_capture();
    for (int param = 0; param < TOOLKIT_ADVANCED_PARAM_COUNT; param++) {
        float *slot = toolkit_advanced_param_slot(param);
        if (slot && toolkit_advanced_entered[param])
            *slot = toolkit_advanced_raw_from_display(param, toolkit_advanced_value[param]);
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: player controls applied");
    return 1;
}

int toolkit_advanced_player_reload(void)
{
    uint32_t address = src_symbol_address("HumanPlayer_LoadParameters");
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0;
    guest_call(context, address, 0, NULL);
    memset(toolkit_advanced_entered, 0, sizeof(toolkit_advanced_entered));
    toolkit_advanced_player_captured = 0;
    toolkit_advanced_player_capture();
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-advanced: HumanPlayer_LoadParameters reloaded");
    return 1;
}

void toolkit_advanced_player_reset(void)
{
    if (!g_mem || !toolkit_advanced_player_captured)
        return;
    for (int param = 0; param < TOOLKIT_ADVANCED_PARAM_COUNT; param++) {
        float *slot = toolkit_advanced_param_slot(param);
        if (slot)
            *slot = toolkit_advanced_stock[param];
    }
    memset(toolkit_advanced_entered, 0, sizeof(toolkit_advanced_entered));
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: player controls reset to stock");
}

int toolkit_advanced_player_entered(void)
{
    for (int param = 0; param < TOOLKIT_ADVANCED_PARAM_COUNT; param++)
        if (toolkit_advanced_entered[param])
            return 1;
    return 0;
}

static uint32_t toolkit_advanced_player(void)
{
    Ctx *context = rt_current_ctx();
    if (!context)
        return 0u;
    uint32_t player_index = 0u;
    return guest_call(context, src_symbol_address("Game_GetPlayer"), 1, &player_index);
}

int toolkit_advanced_weapon_action(int action_id)
{
    Ctx *context = rt_current_ctx();
    uint32_t player = toolkit_advanced_player();
    if (!context || !player)
        return 0;
    const char *symbol = NULL;
    uint32_t arguments[2];
    int argument_count = 1;
    arguments[0] = player;
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM:
        symbol = "Human_StopWeaponAnim";
        arguments[1] = 0u;
        argument_count = 2;
        break;
    case TOOLKIT_MENU_ACTION_WEAPON_CYCLE:
        symbol = "HumanPlayer_CycleWeapon";
        arguments[1] = 1u;
        argument_count = 2;
        break;
    case TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM:
        symbol = "HumanPlayer_RequestWeaponAnim";
        arguments[1] = 2u;
        argument_count = 2;
        break;
    case TOOLKIT_MENU_ACTION_WEAPON_CATEGORY:
        symbol = "HumanPlayer_SelectWeaponCategory";
        break;
    default:
        return 0;
    }
    uint32_t address = src_symbol_address(symbol);
    if (!address)
        return 0;
    guest_call(context, address, argument_count, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-advanced: %s", symbol);
    return 1;
}

void toolkit_advanced_reset(void)
{
    toolkit_advanced_player_reset();
}

#endif
