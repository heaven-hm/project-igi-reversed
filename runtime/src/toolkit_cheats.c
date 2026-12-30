/* Reversed Mods - Code below here updated to add mods to original game: hybrid-mode cheats. */
#include "toolkit_cheats.h"
#include "runtime.h"
#include "../../src/human/human.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int toolkit_god_mode;
static int toolkit_ammo_cheat;
static int toolkit_magz_cheat;
static int toolkit_anaconda_ammo_fix;

static int toolkit_teleport_armed;
static double toolkit_teleport_x, toolkit_teleport_y, toolkit_teleport_z;

static int toolkit_slow_percent = 100;

#define TOOLKIT_WEAPON_MAX 64
#define TOOLKIT_WEAPON_NAME_CHARS 64

static int toolkit_weapon_armed;
static int toolkit_weapon_id;
static int toolkit_weapon_amount;
static char toolkit_weapon_pending_name[TOOLKIT_WEAPON_NAME_CHARS];
static const ToolkitWeaponCatalog *toolkit_weapon_catalog;

/* Names are compared case-insensitively against the live weapon catalog
 * built from the game's WeaponType table. */
static int toolkit_weapon_name_matches(const char *left, const char *right)
{
    if (!left || !right)
        return 0;
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right))
            return 0;
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

void toolkit_weapon_set_catalog(const ToolkitWeaponCatalog *catalog)
{
    toolkit_weapon_catalog = catalog;
}

int toolkit_weapon_count(void)
{
    if (!toolkit_weapon_catalog || !toolkit_weapon_catalog->count)
        return 0;
    int count = toolkit_weapon_catalog->count();
    if (count < 0)
        return 0;
    if (count > TOOLKIT_WEAPON_MAX)
        count = TOOLKIT_WEAPON_MAX;
    return count;
}

int toolkit_weapon_entry(int index, int *weapon_id, char *name, int name_size)
{
    if (!toolkit_weapon_catalog || !toolkit_weapon_catalog->entry ||
        !weapon_id || !name || name_size <= 0)
        return 0;
    name[0] = '\0';
    *weapon_id = 0;
    return toolkit_weapon_catalog->entry(index, weapon_id, name, name_size);
}

int toolkit_weapon_lookup(const char *text, int *weapon_id)
{
    if (!text || !*text || !weapon_id)
        return 0;
    int count = toolkit_weapon_count();
    for (int index = 0; index < count; index++) {
        int resolved = 0;
        char name[TOOLKIT_WEAPON_NAME_CHARS];
        if (!toolkit_weapon_entry(index, &resolved, name, (int)sizeof(name)))
            continue;
        if (resolved > 0 && toolkit_weapon_name_matches(text, name)) {
            *weapon_id = resolved;
            return 1;
        }
    }
    char *end = NULL;
    long value = strtol(text, &end, 0);
    if (!end || *end || value < 0 || value > 0xFFFF)
        return 0;
    *weapon_id = (int)value;
    return 1;
}

void toolkit_cheats_reset(void)
{
    toolkit_god_mode = 0;
    toolkit_ammo_cheat = 0;
    toolkit_magz_cheat = 0;
    toolkit_anaconda_ammo_fix = 0;
    toolkit_teleport_armed = 0;
    toolkit_slow_percent = 100;
    toolkit_weapon_armed = 0;
    toolkit_weapon_pending_name[0] = '\0';
}

int toolkit_cheat_god(int enabled)
{
    toolkit_god_mode = enabled != 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: health %s",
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

int toolkit_cheat_weapon(int weapon_id, int amount)
{
    toolkit_weapon_id = weapon_id;
    toolkit_weapon_amount = amount > 0 ? amount : 1;
    toolkit_weapon_pending_name[0] = '\0';
    toolkit_weapon_armed = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: weapon %d (+%d) armed", weapon_id,
                   toolkit_weapon_amount);
    return 0;
}

int toolkit_cheat_weapon_by_name(const char *weapon_name, int amount)
{
    int weapon_id = 0;
    if (!weapon_name || !*weapon_name)
        return 0;
    if (toolkit_weapon_lookup(weapon_name, &weapon_id)) {
        toolkit_cheat_weapon(weapon_id, amount);
        return 1;
    }
    /* The catalog is loaded, so an unmatched name is not a real weapon. */
    if (toolkit_weapon_count() > 0)
        return 0;
    snprintf(toolkit_weapon_pending_name, sizeof(toolkit_weapon_pending_name), "%s",
             weapon_name);
    toolkit_weapon_id = 0;
    toolkit_weapon_amount = amount > 0 ? amount : 1;
    toolkit_weapon_armed = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-cheat: weapon %s (+%d) armed",
                   toolkit_weapon_pending_name, toolkit_weapon_amount);
    return 1;
}

int toolkit_cheat_weapon_pending(void)
{
    return toolkit_weapon_armed;
}

int toolkit_cheat_weapon_take(int *weapon_id, int *amount)
{
    if (!toolkit_weapon_armed)
        return 0;
    if (toolkit_weapon_pending_name[0]) {
        int resolved = 0;
        if (!toolkit_weapon_lookup(toolkit_weapon_pending_name, &resolved))
            return 0;
        toolkit_weapon_id = resolved;
        toolkit_weapon_pending_name[0] = '\0';
    }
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
    /* The god-mode branch lives in HumanPlayer_CheckDeath (src/human). */
    (void)human;
}

