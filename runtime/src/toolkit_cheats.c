/* Reversed toolkit: hybrid-mode cheats. */
#include "toolkit_cheats.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

static int toolkit_god_mode;

static int toolkit_guest_ok(uint32_t address, uint32_t length)
{
    return address >= GUEST_NULL_GUARD && address <= g_guest_mem_size &&
           length <= g_guest_mem_size - address;
}

void toolkit_cheats_reset(void)
{
    toolkit_god_mode = 0;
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

void toolkit_cheats_note_player(uint32_t human)
{
    if (!human)
        return;
    if (toolkit_god_mode) {
        /* HumanPlayer_CheckDeath dies once damage (+0x254) reaches the
         * threshold (+0x258); clearing the total each frame keeps the player
         * alive through every hit. */
        uint32_t damage_address = human + TOOLKIT_CHEAT_DAMAGE_OFFSET;
        if (toolkit_guest_ok(damage_address, 4u)) {
            float zero = 0.0f;
            memcpy(g_mem + damage_address, &zero, 4u);
        }
    }
}
