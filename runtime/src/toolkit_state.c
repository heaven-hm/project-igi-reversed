/* Reversed Mods - experimental save/load: heuristic player snapshot.
 *
 * What the scan of the recovered C11 natives showed is recoverable through
 * existing first-party code:
 *   - the player entity via Game_GetPlayer (src/core);
 *   - its position via the Human position fields read by the toolkit's
 *     Guest_HumanPosition accessor (src/toolkit_guest.c; the same fields
 *     Human_GetEyePos reads, without the eye-height offset);
 *   - the toolkit cheat gates (host-side flags in toolkit_cheats.c).
 * The position write goes through the toolkit's first-party Guest accessor
 * (src/toolkit_guest.c) using the same 1/4096 fixed-point units as the
 * recovered Human position fields; Human_SendPosition, the game's own
 * position owner, is not an active native in the current bridge set, so the
 * restored position lands directly in the position fields the game reads.
 *
 * Not restorable with the recovered natives today (no getter/setter exists):
 * the damage/health accumulator, the weapon magazine/ammo pool and the weapon
 * slot task graph.  The file records the player state as read-only context and
 * the Experimental page says so.
 */
#include "toolkit_state.h"
#include "runtime.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "../../src/human/human.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOOLKIT_STATE_VERSION 1
#define TOOLKIT_STATE_MAGIC "IGISTAT1"

static int toolkit_state_save_pending;
static int toolkit_state_load_pending;
static int toolkit_state_written;

int toolkit_state_enabled(void)
{
    return toolkit_enabled() && g_rt_config.toolkit_state;
}

uint8_t toolkit_state_save_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_save_key, "F5");
}

uint8_t toolkit_state_load_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_load_key, "F6");
}

const char *toolkit_state_path(void)
{
    static char path[1024];
    if (g_rt_config.toolkit_state_file[0])
        snprintf(path, sizeof(path), "%s", g_rt_config.toolkit_state_file);
    else
        snprintf(path, sizeof(path), "%s", TOOLKIT_STATE_DEFAULT_FILE);
    return path;
}

void toolkit_state_request_save(void)
{
    toolkit_state_load_pending = 0;
    toolkit_state_save_pending = 1;
}

void toolkit_state_request_load(void)
{
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 1;
}

int toolkit_state_save_requested(void) { return toolkit_state_save_pending; }

int toolkit_state_load_requested(void) { return toolkit_state_load_pending; }

int toolkit_state_saved(void) { return toolkit_state_written; }

/* The player handle is owned by Game_GetPlayer; call it through the guest
 * dispatcher so the recovered body (including its ammo/magz branches) runs. */
static uint32_t toolkit_state_player(void)
{
    uint32_t address = src_symbol_address("Game_GetPlayer");
    Ctx *context = rt_current_ctx();
    if (!address || !context)
        return 0u;
    uint32_t player_index = 0u;
    return guest_call(context, address, 1, &player_index);
}

typedef struct ToolkitStateSnapshot {
    double x, y, z;
    uint32_t player_state;
    uint32_t player_dead;
    uint32_t player_crouching;
    int cheat_health;
    int cheat_ammo;
    int cheat_magz;
    int cheat_anaconda;
    int slow_percent;
} ToolkitStateSnapshot;

static void toolkit_state_read_cheats(ToolkitStateSnapshot *snapshot)
{
    snapshot->cheat_health = toolkit_cheat_health_enabled();
    snapshot->cheat_ammo = toolkit_cheat_ammo_enabled();
    snapshot->cheat_magz = toolkit_cheat_magz_enabled();
    snapshot->cheat_anaconda = toolkit_cheat_anaconda_enabled();
    snapshot->slow_percent = toolkit_cheat_slow_percent();
}

int toolkit_state_save_now(void)
{
    if (!toolkit_state_enabled()) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: save ignored (enable [toolkit] state)");
        return 0;
    }
    uint32_t player = toolkit_state_player();
    if (!player) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: no player to save");
        return 0;
    }
    double x = 0.0, y = 0.0, z = 0.0;
    if (!Guest_HumanPosition(player, &x, &y, &z)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: cannot read the player position");
        return 0;
    }
    ToolkitStateSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.x = x * TOOLKIT_POSITION_SCALE;
    snapshot.y = y * TOOLKIT_POSITION_SCALE;
    snapshot.z = z * TOOLKIT_POSITION_SCALE;
    snapshot.player_state = (uint32_t)Human_GetState((Human *)(uintptr_t)player);
    snapshot.player_dead = Human_IsDead((int32_t)player);
    snapshot.player_crouching = (uint32_t)Human_IsCrouching((Human *)(uintptr_t)player);
    toolkit_state_read_cheats(&snapshot);

    const char *path = toolkit_state_path();
    FILE *file = fopen(path, "w");
    if (!file) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: cannot write %s", path);
        return 0;
    }
    int ok = fprintf(file,
                     "# Reversed Mods experimental save (heuristic player snapshot)\n"
                     "magic=%s\n"
                     "version=%d\n"
                     "player_entity=0x%08X\n"
                     "x=%.6f\n"
                     "y=%.6f\n"
                     "z=%.6f\n"
                     "player_state=0x%08X\n"
                     "player_dead=%u\n"
                     "player_crouching=%u\n"
                     "cheat_health=%d\n"
                     "cheat_ammo=%d\n"
                     "cheat_magz=%d\n"
                     "cheat_anaconda=%d\n"
                     "slow_percent=%d\n",
                     TOOLKIT_STATE_MAGIC, TOOLKIT_STATE_VERSION, player, snapshot.x, snapshot.y,
                     snapshot.z, snapshot.player_state, snapshot.player_dead,
                     snapshot.player_crouching, snapshot.cheat_health, snapshot.cheat_ammo,
                     snapshot.cheat_magz, snapshot.cheat_anaconda, snapshot.slow_percent) > 0;
    if (fclose(file) != 0)
        ok = 0;
    if (!ok) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: save to %s failed", path);
        return 0;
    }
    toolkit_state_written = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-state: saved player %.2f %.2f %.2f (state=%08X dead=%u) to %s",
                   snapshot.x, snapshot.y, snapshot.z, snapshot.player_state,
                   snapshot.player_dead, path);
    return 1;
}

static int toolkit_state_parse_line(const char *line, ToolkitStateSnapshot *snapshot,
                                    int *has_magic, int *version)
{
    char key[64];
    char value[128];
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\0')
        return 1;
    if (sscanf(line, "%63[^=]=%127s", key, value) != 2)
        return 0;
    if (strcmp(key, "magic") == 0) {
        *has_magic = strcmp(value, TOOLKIT_STATE_MAGIC) == 0;
    } else if (strcmp(key, "version") == 0) {
        *version = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "x") == 0) {
        snapshot->x = strtod(value, NULL);
    } else if (strcmp(key, "y") == 0) {
        snapshot->y = strtod(value, NULL);
    } else if (strcmp(key, "z") == 0) {
        snapshot->z = strtod(value, NULL);
    } else if (strcmp(key, "player_state") == 0) {
        snapshot->player_state = (uint32_t)strtoul(value, NULL, 0);
    } else if (strcmp(key, "player_dead") == 0) {
        snapshot->player_dead = (uint32_t)strtoul(value, NULL, 10);
    } else if (strcmp(key, "player_crouching") == 0) {
        snapshot->player_crouching = (uint32_t)strtoul(value, NULL, 10);
    } else if (strcmp(key, "cheat_health") == 0) {
        snapshot->cheat_health = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_ammo") == 0) {
        snapshot->cheat_ammo = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_magz") == 0) {
        snapshot->cheat_magz = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "cheat_anaconda") == 0) {
        snapshot->cheat_anaconda = (int)strtol(value, NULL, 10);
    } else if (strcmp(key, "slow_percent") == 0) {
        snapshot->slow_percent = (int)strtol(value, NULL, 10);
    }
    return 1;
}

int toolkit_state_load_now(void)
{
    if (!toolkit_state_enabled()) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-state: load ignored (enable [toolkit] state)");
        return 0;
    }
    const char *path = toolkit_state_path();
    FILE *file = fopen(path, "r");
    if (!file) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-state: no save file at %s", path);
        return 0;
    }
    ToolkitStateSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.slow_percent = 100;
    int has_magic = 0, version = 0, valid = 1;
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (!toolkit_state_parse_line(line, &snapshot, &has_magic, &version)) {
            valid = 0;
            break;
        }
    }
    fclose(file);
    if (!valid || !has_magic || version != TOOLKIT_STATE_VERSION) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-state: %s is not a valid save file",
                       path);
        return 0;
    }
    toolkit_cheat_health(snapshot.cheat_health);
    toolkit_cheat_ammo(snapshot.cheat_ammo);
    toolkit_cheat_magz(snapshot.cheat_magz);
    toolkit_cheat_anaconda(snapshot.cheat_anaconda);
    toolkit_cheat_slow(snapshot.slow_percent);
    uint32_t player = toolkit_state_player();
    int restored = 0;
    if (player)
        restored = Guest_HumanSetPosition(player, snapshot.x * 4096.0, snapshot.y * 4096.0,
                                          snapshot.z * 4096.0);
    rt_log_cat_now(RT_CAT_CORE, restored ? RT_LOG_INFO : RT_LOG_WARN,
                   "toolkit-state: loaded player %.2f %.2f %.2f from %s (%s; health, ammo and "
                   "weapon slots are not restored)",
                   snapshot.x, snapshot.y, snapshot.z, path,
                   restored ? "position restored" : "no player to restore");
    return restored;
}

int toolkit_state_tick(void)
{
    int save = toolkit_state_save_pending;
    int load = toolkit_state_load_pending;
    toolkit_state_save_pending = 0;
    toolkit_state_load_pending = 0;
    if (save) {
        toolkit_state_save_now();
        return 1;
    }
    if (load) {
        toolkit_state_load_now();
        return 1;
    }
    return 0;
}
