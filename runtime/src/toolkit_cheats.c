/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats. */
#include "toolkit_cheats.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

static int toolkit_god_mode;
static int toolkit_ammo_cheat;

static int toolkit_teleport_armed;
static double toolkit_teleport_x, toolkit_teleport_y, toolkit_teleport_z;

static int toolkit_slow_percent = 100;

static int toolkit_weapon_armed;
static int toolkit_weapon_id;
static int toolkit_weapon_amount;

static int toolkit_guest_ok(uint32_t address, uint32_t length)
{
    return address >= GUEST_NULL_GUARD && address <= g_guest_mem_size &&
           length <= g_guest_mem_size - address;
}

void toolkit_cheats_reset(void)
{
    toolkit_god_mode = 0;
    toolkit_ammo_cheat = 0;
    toolkit_teleport_armed = 0;
    toolkit_slow_percent = 100;
    toolkit_weapon_armed = 0;
}

int toolkit_cheat_god(int enabled)
{
    toolkit_god_mode = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: god mode %s",
                   toolkit_god_mode ? "on" : "off");
    return toolkit_god_mode;
}

int toolkit_cheat_god_enabled(void)
{
    return toolkit_god_mode;
}

int toolkit_cheat_ammo(int enabled)
{
    /* The unlimited-ammo branch lives in the weapon state bodies
     * (src/human/HumanPlayer_WeaponReleaseRun.c, HumanPlayer_WeaponPlaceRun.c):
     * they pass the flag to Weapon_UseAmmo and keep the weapon when it is on. */
    toolkit_ammo_cheat = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: unlimited ammo %s",
                   toolkit_ammo_cheat ? "on" : "off");
    return toolkit_ammo_cheat;
}

int toolkit_cheat_ammo_enabled(void)
{
    return toolkit_ammo_cheat;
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
    if (!human)
        return;
    if (toolkit_god_mode) {
        /* The god-mode branch lives in HumanPlayer_CheckDeath (src/human): a
         * damage total at +0x254 that reaches the threshold +0x258 is cleared
         * there instead of killing the player.  This note only reports it. */
        uint32_t damage_address = human + TOOLKIT_CHEAT_DAMAGE_OFFSET;
        if (toolkit_guest_ok(damage_address, 4u)) {
            float damage = 0.0f;
            memcpy(&damage, g_mem + damage_address, 4u);
            if (damage != 0.0f)
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                               "toolkit-cheat: god mode sees %.2f damage at entity %08X", damage,
                               human);
        }
    }
    if (toolkit_teleport_armed) {
        /* The write itself is the teleport branch inside HumanPlayer_Update
         * (src/human); this note only reports the armed target. */
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-cheat: teleport target %.2f %.2f %.2f for entity %08X",
                       toolkit_teleport_x, toolkit_teleport_y, toolkit_teleport_z, human);
    }
    if (toolkit_weapon_armed) {
        toolkit_weapon_armed = 0;
        uint32_t ammo_list = human + TOOLKIT_CHEAT_AMMO_LIST_OFFSET;
        Ctx *context = rt_current_ctx();
        if (context && toolkit_guest_ok(ammo_list, 4u)) {
            uint32_t arguments[3] = { ammo_list, (uint32_t)toolkit_weapon_id,
                                      (uint32_t)toolkit_weapon_amount };
            uint32_t result = guest_call(context, TOOLKIT_CHEAT_AMMO_ADD_FUNCTION, 3, arguments);
            (void)result;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                           "toolkit-cheat: weapon %d (+%d) given to entity %08X", toolkit_weapon_id,
                           toolkit_weapon_amount, human);
        }
    }
}
