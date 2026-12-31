/* Reversed Mods - Code below here updated to add mods to original game: menu model and actions.
 *
 * Model and row behaviour for the Reversed Mods menu.  Nothing here touches
 * the game's memory: the model holds screens and rows, the live runtime bridge
 * in toolkit_menu_game.c creates the matching MenuScreen/MenuFrame/MenuText
 * tasks in C through the game's Task_New, and this file supplies the click
 * expressions (MenuManager_RequestScreen / MenuManager_LeaveMenus / IGI_RM_*)
 * and the toggle/action effects.  The 25 px rows with 4 px spacing follow the
 * widget layout documented by project-igi-dev (runtime/src/igi_fixes.c).
 */
#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "toolkit_state.h"
#include "runtime.h"
#if defined(IGI_MODS_ADVANCED)
#include "toolkit_menu_weapons.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define TOOLKIT_MENU_ROW_HEIGHT 25
#define TOOLKIT_MENU_ROW_SPACING 2
#define TOOLKIT_MENU_ROW_PITCH (TOOLKIT_MENU_ROW_HEIGHT + TOOLKIT_MENU_ROW_SPACING)
#define TOOLKIT_MENU_FRAME_X 160
#define TOOLKIT_MENU_FRAME_Y 10
#define TOOLKIT_MENU_FRAME_WIDTH 360
#define TOOLKIT_MENU_WIDGET_ID_BASE 2100
#define TOOLKIT_MENU_SLOW_MOTION_PERCENT 50
#define TOOLKIT_MENU_WEAPON_MAX 64

static ToolkitMenuScreen toolkit_menu_screens[TOOLKIT_MENU_MAX_SCREENS];
static int toolkit_menu_screen_count;
static int toolkit_menu_next_widget_id = TOOLKIT_MENU_WIDGET_ID_BASE;

static double toolkit_menu_teleport_x, toolkit_menu_teleport_y, toolkit_menu_teleport_z;
static int toolkit_menu_teleport_valid;
static int toolkit_menu_teleport_axis_valid[3];
static int toolkit_menu_weapon_id = 1;
static int toolkit_menu_weapon_amount = 100;
static int toolkit_menu_weapon_ids[TOOLKIT_MENU_WEAPON_MAX] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
static char toolkit_menu_weapon_names[TOOLKIT_MENU_WEAPON_MAX][TOOLKIT_MENU_LABEL_CHARS];
static int toolkit_menu_weapon_list_count;
static double toolkit_menu_frame_rate;
static int toolkit_menu_overlay_live;
static int toolkit_menu_overlay_mode_value = 0;
static int toolkit_menu_fps_limit_value = TOOLKIT_MENU_FPS_DEFAULT;
static const int toolkit_menu_fps_options[] = { 30, 60, 120, 240 };
static const int toolkit_menu_fps_option_count =
    (int)(sizeof(toolkit_menu_fps_options) / sizeof(toolkit_menu_fps_options[0]));

static void (*toolkit_menu_request_handler)(int screen_id);
static void (*toolkit_menu_leave_handler)(void);
static void (*toolkit_menu_fps_handler)(int fps);
static void (*toolkit_menu_reset_handler)(void);

static int toolkit_menu_root_id = TOOLKIT_MENU_SCREEN_ID_MIN;
static int toolkit_menu_overlay_id = TOOLKIT_MENU_SCREEN_ID_MIN + 1;
static int toolkit_menu_console_id = TOOLKIT_MENU_SCREEN_ID_MIN + 2;
static int toolkit_menu_experimental_id = TOOLKIT_MENU_SCREEN_ID_MIN + 3;
#if defined(IGI_MODS_ADVANCED)
static int toolkit_menu_weapons_id = TOOLKIT_MENU_SCREEN_ID_MIN + 4;
static int toolkit_menu_player_id = TOOLKIT_MENU_SCREEN_ID_MIN + 5;
static int toolkit_menu_cheats_id = TOOLKIT_MENU_SCREEN_ID_MIN + 6;
#else
static int toolkit_menu_cheats_id = TOOLKIT_MENU_SCREEN_ID_MIN + 4;
#endif

/* Find a page by its fixed title: the id chosen for one page can collide with
 * another page's default id while the ids are being reassigned, and a lookup
 * by id would then rename the wrong screen. */
static ToolkitMenuScreen *toolkit_menu_role_screen(const char *title, int current_id)
{
    for (int index = 0; index < toolkit_menu_screen_count; index++)
        if (strcmp(toolkit_menu_screens[index].title, title) == 0)
            return &toolkit_menu_screens[index];
    return toolkit_menu_find_screen(current_id);
}

int toolkit_menu_root_screen_id(void) { return toolkit_menu_root_id; }
int toolkit_menu_overlay_screen_id(void) { return toolkit_menu_overlay_id; }
int toolkit_menu_console_screen_id(void) { return toolkit_menu_console_id; }
int toolkit_menu_experimental_screen_id(void) { return toolkit_menu_experimental_id; }
int toolkit_menu_cheats_screen_id(void) { return toolkit_menu_cheats_id; }
#if defined(IGI_MODS_ADVANCED)
int toolkit_menu_weapons_screen_id(void) { return toolkit_menu_weapons_id; }
int toolkit_menu_player_screen_id(void) { return toolkit_menu_player_id; }

void toolkit_menu_set_advanced_screen_ids(int weapons, int player)
{
    if (weapons <= 0 || player <= 0 || weapons == player)
        return;
    if (weapons == toolkit_menu_root_id || weapons == toolkit_menu_overlay_id ||
        weapons == toolkit_menu_console_id || weapons == toolkit_menu_experimental_id ||
        weapons == toolkit_menu_cheats_id)
        return;
    if (player == toolkit_menu_root_id || player == toolkit_menu_overlay_id ||
        player == toolkit_menu_console_id || player == toolkit_menu_experimental_id ||
        player == toolkit_menu_cheats_id)
        return;
    ToolkitMenuScreen *weapons_screen =
        toolkit_menu_role_screen("Weapons", toolkit_menu_weapons_id);
    ToolkitMenuScreen *player_screen =
        toolkit_menu_role_screen("Player Controls", toolkit_menu_player_id);
    if (!weapons_screen || !player_screen)
        return;
    weapons_screen->screen_id = -10;
    player_screen->screen_id = -11;
    weapons_screen->screen_id = weapons;
    player_screen->screen_id = player;
    toolkit_menu_weapons_id = weapons;
    toolkit_menu_player_id = player;
}
#endif

void toolkit_menu_set_experimental_screen_id(int screen_id)
{
    if (screen_id <= 0 || screen_id == toolkit_menu_root_id ||
        screen_id == toolkit_menu_overlay_id || screen_id == toolkit_menu_console_id ||
        screen_id == toolkit_menu_cheats_id)
        return;
    ToolkitMenuScreen *screen =
        toolkit_menu_role_screen("Experimental", toolkit_menu_experimental_id);
    if (screen)
        screen->screen_id = screen_id;
    toolkit_menu_experimental_id = screen_id;
}

void toolkit_menu_set_cheats_screen_id(int screen_id)
{
    if (screen_id <= 0 || screen_id == toolkit_menu_root_id ||
        screen_id == toolkit_menu_overlay_id || screen_id == toolkit_menu_console_id ||
        screen_id == toolkit_menu_experimental_id)
        return;
    ToolkitMenuScreen *screen = toolkit_menu_role_screen("Cheats", toolkit_menu_cheats_id);
    if (screen)
        screen->screen_id = screen_id;
    toolkit_menu_cheats_id = screen_id;
}

void toolkit_menu_set_screen_ids(int root, int overlay, int console)
{
    if (root <= 0 || overlay <= 0 || console <= 0)
        return;
    if (root == overlay || root == console || overlay == console)
        return;
    ToolkitMenuScreen *screens[3] = {
        toolkit_menu_role_screen("Reversed Mods", toolkit_menu_root_id),
        toolkit_menu_role_screen("Debug Overlay Settings", toolkit_menu_overlay_id),
        toolkit_menu_role_screen("Console", toolkit_menu_console_id)
    };
    if (!screens[0] || !screens[1] || !screens[2])
        return;
    for (int index = 0; index < 3; index++)
        if (screens[index])
            screens[index]->screen_id = -(index + 1);
    screens[0]->screen_id = root;
    screens[1]->screen_id = overlay;
    screens[2]->screen_id = console;
    toolkit_menu_root_id = root;
    toolkit_menu_overlay_id = overlay;
    toolkit_menu_console_id = console;
}

void toolkit_menu_reset(void)
{
    memset(toolkit_menu_screens, 0, sizeof(toolkit_menu_screens));
    toolkit_menu_screen_count = 0;
    toolkit_menu_next_widget_id = TOOLKIT_MENU_WIDGET_ID_BASE;
    toolkit_menu_root_id = TOOLKIT_MENU_SCREEN_ID_MIN;
    toolkit_menu_overlay_id = TOOLKIT_MENU_SCREEN_ID_MIN + 1;
    toolkit_menu_console_id = TOOLKIT_MENU_SCREEN_ID_MIN + 2;
    toolkit_menu_experimental_id = TOOLKIT_MENU_SCREEN_ID_MIN + 3;
#if defined(IGI_MODS_ADVANCED)
    toolkit_menu_weapons_id = TOOLKIT_MENU_SCREEN_ID_MIN + 4;
    toolkit_menu_player_id = TOOLKIT_MENU_SCREEN_ID_MIN + 5;
    toolkit_menu_cheats_id = TOOLKIT_MENU_SCREEN_ID_MIN + 6;
#else
    toolkit_menu_cheats_id = TOOLKIT_MENU_SCREEN_ID_MIN + 4;
#endif
    toolkit_menu_teleport_x = toolkit_menu_teleport_y = toolkit_menu_teleport_z = 0.0;
    toolkit_menu_teleport_valid = 0;
    toolkit_menu_teleport_axis_valid[0] = 0;
    toolkit_menu_teleport_axis_valid[1] = 0;
    toolkit_menu_teleport_axis_valid[2] = 0;
    toolkit_menu_weapon_id = 1;
    toolkit_menu_weapon_amount = 100;
    toolkit_menu_weapon_list_count = 0;
    toolkit_menu_fps_limit_value = TOOLKIT_MENU_FPS_DEFAULT;
    toolkit_menu_frame_rate = 0.0;
    toolkit_menu_overlay_live = 0;
    toolkit_menu_overlay_mode_value = 0;
    toolkit_menu_request_handler = NULL;
    toolkit_menu_leave_handler = NULL;
    toolkit_menu_fps_handler = NULL;
    toolkit_menu_reset_handler = NULL;
}

ToolkitMenuScreen *toolkit_menu_find_screen(int screen_id)
{
    for (int index = 0; index < toolkit_menu_screen_count; index++)
        if (toolkit_menu_screens[index].screen_id == screen_id)
            return &toolkit_menu_screens[index];
    return NULL;
}

ToolkitMenuScreen *toolkit_menu_create_screen(int screen_id, const char *title)
{
    ToolkitMenuScreen *existing = toolkit_menu_find_screen(screen_id);
    if (existing)
        return existing;
    if (toolkit_menu_screen_count >= TOOLKIT_MENU_MAX_SCREENS)
        return NULL;
    ToolkitMenuScreen *screen = &toolkit_menu_screens[toolkit_menu_screen_count++];
    memset(screen, 0, sizeof(*screen));
    screen->screen_id = screen_id;
    snprintf(screen->title, sizeof(screen->title), "%s", title ? title : "");
    screen->frame_x = TOOLKIT_MENU_FRAME_X;
    screen->frame_y = TOOLKIT_MENU_FRAME_Y;
    screen->frame_width = TOOLKIT_MENU_FRAME_WIDTH;
    screen->frame_height = 0;
    return screen;
}

int toolkit_menu_add_row(ToolkitMenuScreen *screen, const char *label, ToolkitMenuRowKind kind,
                         int identifier)
{
    if (!screen || screen->row_count >= TOOLKIT_MENU_MAX_ROWS)
        return -1;
    ToolkitMenuRow *row = &screen->rows[screen->row_count];
    memset(row, 0, sizeof(*row));
    row->kind = kind;
    row->identifier = identifier;
    row->widget_id = toolkit_menu_next_widget_id++;
    snprintf(row->label, sizeof(row->label), "%s", label ? label : "");
    return screen->row_count++;
}

int toolkit_menu_add_toggle(ToolkitMenuScreen *screen, const char *label, int toggle_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_TOGGLE, toggle_id);
}

int toolkit_menu_add_action(ToolkitMenuScreen *screen, const char *label, int action_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_ACTION, action_id);
}

int toolkit_menu_add_list(ToolkitMenuScreen *screen, const char *label, int list_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_LIST, list_id);
}

int toolkit_menu_add_input(ToolkitMenuScreen *screen, const char *label, int input_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_INPUT, input_id);
}

int toolkit_menu_add_label(ToolkitMenuScreen *screen, const char *label, int line_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_LABEL, line_id);
}

int toolkit_menu_add_strip(ToolkitMenuScreen *screen, const char *label, int strip_id)
{
    return toolkit_menu_add_row(screen, label, TOOLKIT_MENU_ROW_STRIP, strip_id);
}

/* ---- row scripts --------------------------------------------------------- */

/* The expression string a MenuText click (or a list collect item) runs.  The
 * navigation ids call the retail MenuManager script symbols, registered with
 * the live manager context by MenuManager_Create; the effect ids go through
 * our runtime callback so the toolkit flags change inside our own code. */
int toolkit_menu_action_script(int action_id, char *buffer, size_t size)
{
    if (!buffer || size == 0)
        return -1;
    return snprintf(buffer, size, "IGI_RM_Action(%d)", action_id);
}

/* ---- row behaviour ------------------------------------------------------- */

int toolkit_menu_toggle_value(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_HEALTH:
        return toolkit_cheat_health_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_AMMO:
        return toolkit_cheat_ammo_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_SLOW:
        return toolkit_cheat_slow_percent() < 100 ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_MAGZ:
        return toolkit_cheat_magz_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_ANACONDA:
        return toolkit_cheat_anaconda_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_HARDCORE:
        return toolkit_cheat_hardcore_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_WININPUT:
        return toolkit_cheat_win_input_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_OVERLAY:
        return toolkit_menu_overlay_active() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_OVERLAY_BOX:
        return toolkit_menu_overlay_mode_value ? 1 : 0;
    default:
        return -1;
    }
}

static const char *toolkit_menu_toggle_label(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_HEALTH:
        return "Health";
    case TOOLKIT_MENU_TOGGLE_AMMO:
        return "Ammo";
    case TOOLKIT_MENU_TOGGLE_SLOW:
        return "Slow Motion";
    case TOOLKIT_MENU_TOGGLE_MAGZ:
        return "Magz";
    case TOOLKIT_MENU_TOGGLE_ANACONDA:
        return "Anaconda Ammo";
    case TOOLKIT_MENU_TOGGLE_HARDCORE:
        return "Hardcore";
    case TOOLKIT_MENU_TOGGLE_WININPUT:
        return "Win Input";
    case TOOLKIT_MENU_TOGGLE_OVERLAY:
        return "Debug Overlay";
    case TOOLKIT_MENU_TOGGLE_OVERLAY_BOX:
        return "Green Box";
    default:
        return "Toggle";
    }
}

int toolkit_menu_set_toggle(int toggle_id, int enabled)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_HEALTH:
        toolkit_cheat_health(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_AMMO:
        toolkit_cheat_ammo(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_SLOW:
        toolkit_cheat_slow(enabled ? TOOLKIT_MENU_SLOW_MOTION_PERCENT : 100);
        break;
    case TOOLKIT_MENU_TOGGLE_MAGZ:
        toolkit_cheat_magz(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_ANACONDA:
        toolkit_cheat_anaconda(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_HARDCORE:
        toolkit_cheat_hardcore(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_WININPUT:
        toolkit_cheat_win_input(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_OVERLAY:
        if (toolkit_menu_overlay_active() != (enabled ? 1 : 0))
            toolkit_menu_overlay_toggle();
        break;
    case TOOLKIT_MENU_TOGGLE_OVERLAY_BOX:
        toolkit_menu_set_overlay_mode(enabled ? 1 : 0);
        break;
    default:
        return 0;
    }
    char feedback[96];
    snprintf(feedback, sizeof(feedback), "%s: %s",
             toolkit_menu_toggle_label(toggle_id), enabled ? "ON" : "OFF");
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: %s", feedback);
    return 1;
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) void toolkit_status_message_clear(void) {}
#endif

void toolkit_menu_overlay_toggle(void)
{
    toolkit_menu_overlay_live = !toolkit_menu_overlay_live;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-overlay: %s",
                   toolkit_menu_overlay_live ? "shown" : "hidden");
}

int toolkit_menu_overlay_active(void)
{
    return toolkit_menu_overlay_live;
}

int toolkit_menu_overlay_mode(void)
{
    return toolkit_menu_overlay_mode_value;
}

void toolkit_menu_set_overlay_mode(int mode)
{
    toolkit_menu_overlay_mode_value = mode ? 1 : 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-overlay: mode %s",
                   toolkit_menu_overlay_mode_value ? "status" : "dialogue");
}

int toolkit_menu_step_overlay_mode(int direction)
{
    (void)direction;
    toolkit_menu_set_overlay_mode(toolkit_menu_overlay_mode_value ? 0 : 1);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: Overlay Style: %s",
                   toolkit_menu_overlay_mode_value ? "Status" : "Dialogue");
    return toolkit_menu_overlay_mode_value;
}

void toolkit_menu_set_teleport_target(double x, double y, double z)
{
    toolkit_menu_teleport_x = x;
    toolkit_menu_teleport_y = y;
    toolkit_menu_teleport_z = z;
    toolkit_menu_teleport_valid = 1;
    toolkit_menu_teleport_axis_valid[0] = 1;
    toolkit_menu_teleport_axis_valid[1] = 1;
    toolkit_menu_teleport_axis_valid[2] = 1;
}

int toolkit_menu_set_teleport_axis_text(int axis, const char *text)
{
    if (axis < 0 || axis > 2 || !text || !*text)
        return 0;
    char *end = NULL;
    double value = strtod(text, &end);
    if (end == text)
        return 0;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end)
        return 0;
    if (axis == 0)
        toolkit_menu_teleport_x = value;
    else if (axis == 1)
        toolkit_menu_teleport_y = value;
    else
        toolkit_menu_teleport_z = value;
    toolkit_menu_teleport_axis_valid[axis] = 1;
    if (toolkit_menu_teleport_axis_valid[0] && toolkit_menu_teleport_axis_valid[1] &&
        toolkit_menu_teleport_axis_valid[2])
        toolkit_menu_teleport_valid = 1;
    return 1;
}

int toolkit_menu_set_teleport_text(const char *text)
{
    if (!text || !*text)
        return 0;
    char *end = NULL;
    double coordinates[3];
    for (int index = 0; index < 3; index++) {
        coordinates[index] = strtod(text, &end);
        if (end == text)
            return 0;
        text = end;
    }
    while (*text == ' ' || *text == '\t')
        text++;
    if (*text)
        return 0;
    toolkit_menu_set_teleport_target(coordinates[0], coordinates[1], coordinates[2]);
    return 1;
}

int toolkit_menu_input_screen(int input_id)
{
    for (int screen_index = 0; screen_index < toolkit_menu_screen_count; screen_index++) {
        ToolkitMenuScreen *screen = &toolkit_menu_screens[screen_index];
        for (int row_index = 0; row_index < screen->row_count; row_index++)
            if (screen->rows[row_index].kind == TOOLKIT_MENU_ROW_INPUT &&
                screen->rows[row_index].identifier == input_id)
                return screen->screen_id;
    }
    return 0;
}

#if defined(IGI_MODS_ADVANCED)
int toolkit_menu_set_player_param_text(int param, const char *text)
{
    return toolkit_menu_weapons_input_text(TOOLKIT_MENU_INPUT_MOVE_SPEED + param, text);
}
#endif

void toolkit_menu_set_weapon_grant(int weapon_id, int amount)
{
    toolkit_menu_weapon_id = weapon_id;
    toolkit_menu_weapon_amount = amount > 0 ? amount : 1;
}

void toolkit_menu_set_weapon_ids(const int *ids, int count)
{
    if (!ids || count <= 0)
        return;
    if (count > 12)
        count = 12;
    for (int index = 0; index < count; index++)
        if (ids[index] > 0)
            toolkit_menu_weapon_ids[index] = ids[index];
}

void toolkit_menu_set_weapon_list(const int *ids, const char *const *names, int count)
{
    if (!ids || !names || count <= 0)
        return;
    if (count > TOOLKIT_MENU_WEAPON_MAX)
        count = TOOLKIT_MENU_WEAPON_MAX;
    int stored = 0;
    for (int index = 0; index < count; index++) {
        if (ids[index] <= 0 || !names[index] || !names[index][0])
            continue;
        toolkit_menu_weapon_ids[stored] = ids[index];
        snprintf(toolkit_menu_weapon_names[stored], sizeof(toolkit_menu_weapon_names[stored]),
                 "%s", names[index]);
        stored++;
    }
    if (stored > 0)
        toolkit_menu_weapon_list_count = stored;
}

int toolkit_menu_weapon_count(void)
{
    return toolkit_menu_weapon_list_count > 0 ? toolkit_menu_weapon_list_count : 12;
}

static const char *const toolkit_menu_default_weapon_names[12] = {
    "Knife", "Glock 17", "MP5 SD", "M16 A2", "Dragunov", "Shotgun",
    "RPG-7", "Grenade", "Flashbang", "Proximity Mine", "Medipack", "Binoculars"
};

int toolkit_menu_find_weapon_id(const char *query)
{
    if (!query || !*query)
        return 0;
    char *end = NULL;
    long numeric = strtol(query, &end, 10);
    if (end != query && *end == '\0' && numeric >= 0 && numeric <= 0xFFFF) {
        int id = (int)numeric;
        if (toolkit_menu_weapon_list_count <= 0)
            return id;
        for (int index = 0; index < toolkit_menu_weapon_list_count; index++)
            if (toolkit_menu_weapon_ids[index] == id)
                return id;
        return 0;
    }
    int count = toolkit_menu_weapon_list_count;
    for (int index = 0; index < count; index++) {
        const char *name = toolkit_menu_weapon_list_count > 0
                               ? toolkit_menu_weapon_names[index]
                               : toolkit_menu_default_weapon_names[index];
        if (strcasecmp(name, query) == 0)
            return toolkit_menu_weapon_ids[index];
    }
    for (int index = 0; index < count; index++) {
        const char *name = toolkit_menu_weapon_list_count > 0
                               ? toolkit_menu_weapon_names[index]
                               : toolkit_menu_default_weapon_names[index];
        const char *found = strcasestr(name, query);
        if (found)
            return toolkit_menu_weapon_ids[index];
    }
    return 0;
}

int toolkit_menu_fps_limit(void)
{
    return toolkit_menu_fps_limit_value;
}

void toolkit_menu_set_fps_limit(int fps)
{
    int selected = toolkit_menu_fps_options[0];
    for (int index = 0; index < toolkit_menu_fps_option_count; index++) {
        if (toolkit_menu_fps_options[index] == fps) {
            selected = fps;
            break;
        }
    }
    toolkit_menu_fps_limit_value = selected;
    if (toolkit_menu_fps_handler)
        toolkit_menu_fps_handler(selected);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: fps limit %d", selected);
}

int toolkit_menu_step_fps(int direction)
{
    int index = 0;
    for (int option = 0; option < toolkit_menu_fps_option_count; option++) {
        if (toolkit_menu_fps_options[option] == toolkit_menu_fps_limit_value) {
            index = option;
            break;
        }
    }
    index += direction;
    if (index < 0)
        index = toolkit_menu_fps_option_count - 1;
    if (index >= toolkit_menu_fps_option_count)
        index = 0;
    toolkit_menu_set_fps_limit(toolkit_menu_fps_options[index]);
    return toolkit_menu_fps_limit_value;
}

void toolkit_menu_set_fps_handler(void (*handler)(int fps))
{
    toolkit_menu_fps_handler = handler;
}

void toolkit_menu_set_reset_handler(void (*handler)(void))
{
    toolkit_menu_reset_handler = handler;
}

int toolkit_menu_cycle_slow_motion(void)
{
    int percent = toolkit_cheat_slow_percent() - TOOLKIT_MENU_SLOW_MOTION_STEP;
    if (percent < TOOLKIT_CHEAT_SLOW_MIN)
        percent = 100;
    return toolkit_cheat_slow(percent);
}

int toolkit_menu_set_slow_percent(int percent)
{
    int result = toolkit_cheat_slow(percent);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: slow motion %d%%", result);
    return result;
}

int toolkit_menu_step_slow_motion(int delta)
{
    int percent = toolkit_cheat_slow_percent() + delta;
    if (percent < TOOLKIT_CHEAT_SLOW_MIN)
        percent = TOOLKIT_CHEAT_SLOW_MIN;
    if (percent > 100)
        percent = 100;
    if (percent == toolkit_cheat_slow_percent())
        return percent;
    return toolkit_menu_set_slow_percent(percent);
}

int toolkit_menu_step_weather(int direction)
{
    int mode = toolkit_cheat_weather_mode();
    mode += direction < 0 ? TOOLKIT_WEATHER_SNOW : 1;
    if (mode > TOOLKIT_WEATHER_SNOW)
        mode = TOOLKIT_WEATHER_OFF;
    if (mode < TOOLKIT_WEATHER_OFF)
        mode = TOOLKIT_WEATHER_SNOW;
    int applied = toolkit_cheat_weather(mode);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: Weather: %s",
                   toolkit_cheat_weather_name());
    return applied;
}

int toolkit_menu_step_country(int direction)
{
    int mode = toolkit_cheat_country_mode();
    mode += direction < 0 ? TOOLKIT_CHEAT_COUNTRY_USA : 1;
    if (mode > TOOLKIT_CHEAT_COUNTRY_USA)
        mode = TOOLKIT_CHEAT_COUNTRY_STOCK;
    if (mode < TOOLKIT_CHEAT_COUNTRY_STOCK)
        mode = TOOLKIT_CHEAT_COUNTRY_USA;
    int applied = toolkit_cheat_country(mode);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: Country: %s",
                   toolkit_cheat_country_name());
    return applied;
}

int toolkit_menu_set_mod_value_text(int input_id, const char *text)
{
    if (!text)
        return 0;
    while (*text == ' ' || *text == '\t')
        text++;
    if (!*text)
        return 0;
    int is_jump = input_id == TOOLKIT_MENU_INPUT_JUMP;
    int is_speed = input_id == TOOLKIT_MENU_INPUT_SPEED;
    if (!is_jump && !is_speed)
        return 0;
    if (strcasecmp(text, "off") == 0) {
        if (is_jump)
            toolkit_cheat_jump_off();
        else
            toolkit_cheat_speed_off();
        return 1;
    }
    char *end = NULL;
    double value = strtod(text, &end);
    if (end == text)
        return 0;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end)
        return 0;
    if (is_jump)
        toolkit_cheat_jump(value);
    else
        toolkit_cheat_speed(value);
    return 1;
}

int toolkit_menu_step_mod_value(int input_id, int direction)
{
    int is_jump = input_id == TOOLKIT_MENU_INPUT_JUMP;
    int is_speed = input_id == TOOLKIT_MENU_INPUT_SPEED;
    if (!is_jump && !is_speed)
        return 0;
    double current = is_jump ? toolkit_cheat_jump_value() : toolkit_cheat_speed_value();
    double next = current + (double)direction;
    if (next < 0.0)
        next = 0.0;
    if (is_jump)
        toolkit_cheat_jump(next);
    else
        toolkit_cheat_speed(next);
    return 1;
}

int toolkit_menu_teleport_axis_entered(void)
{
    return toolkit_menu_teleport_axis_valid[0] || toolkit_menu_teleport_axis_valid[1] ||
           toolkit_menu_teleport_axis_valid[2];
}

int toolkit_menu_selected_weapon_id(void)
{
    return toolkit_menu_weapon_id;
}

int toolkit_menu_selected_weapon_amount(void)
{
    return toolkit_menu_weapon_amount;
}

void toolkit_menu_reset_mods(void)
{
    toolkit_cheats_reset();
#if defined(IGI_MODS_ADVANCED)
    toolkit_menu_weapons_reset();
#endif
    toolkit_menu_teleport_x = toolkit_menu_teleport_y = toolkit_menu_teleport_z = 0.0;
    toolkit_menu_teleport_valid = 0;
    toolkit_menu_teleport_axis_valid[0] = 0;
    toolkit_menu_teleport_axis_valid[1] = 0;
    toolkit_menu_teleport_axis_valid[2] = 0;
    toolkit_menu_weapon_id = toolkit_menu_weapon_list_count > 0 ? toolkit_menu_weapon_ids[0] : 1;
    toolkit_menu_weapon_amount = 100;
    toolkit_menu_fps_limit_value = TOOLKIT_MENU_FPS_DEFAULT;
    if (toolkit_menu_fps_handler)
        toolkit_menu_fps_handler(toolkit_menu_fps_limit_value);
    if (toolkit_menu_reset_handler)
        toolkit_menu_reset_handler();
}

static void toolkit_menu_report_action(int action_id, int result)
{
    char feedback[128];
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_TELEPORT:
        snprintf(feedback, sizeof(feedback), "Teleport: %s",
                 result ? "target armed" : "no target set");
        break;
    case TOOLKIT_MENU_ACTION_WEAPON:
        snprintf(feedback, sizeof(feedback), "Add Weapon: %s",
                 result ? "armed" : "not ready");
        break;
    case TOOLKIT_MENU_ACTION_SLOW_CYCLE:
    case TOOLKIT_MENU_ACTION_SLOW_DOWN:
    case TOOLKIT_MENU_ACTION_SLOW_UP:
        snprintf(feedback, sizeof(feedback), "Slow Motion: %d%%", toolkit_cheat_slow_percent());
        break;
    case TOOLKIT_MENU_ACTION_FPS_DOWN:
    case TOOLKIT_MENU_ACTION_FPS_UP:
        snprintf(feedback, sizeof(feedback), "FPS Limit: %d", toolkit_menu_fps_limit_value);
        break;
    case TOOLKIT_MENU_ACTION_WEATHER_DOWN:
    case TOOLKIT_MENU_ACTION_WEATHER_UP:
        snprintf(feedback, sizeof(feedback), "Weather: %s", toolkit_cheat_weather_name());
        break;
    case TOOLKIT_MENU_ACTION_COUNTRY_DOWN:
    case TOOLKIT_MENU_ACTION_COUNTRY_UP:
        snprintf(feedback, sizeof(feedback), "Country: %s", toolkit_cheat_country_name());
        break;
    case TOOLKIT_MENU_ACTION_OPEN_CHEATS:
        snprintf(feedback, sizeof(feedback), "Cheats opened");
        break;
    case TOOLKIT_MENU_ACTION_RESET:
        snprintf(feedback, sizeof(feedback), "Reset All: %s",
                 result ? "every mod returned to stock" : "failed");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
        snprintf(feedback, sizeof(feedback), "Debug Overlay: %s",
                 toolkit_menu_overlay_active() ? "ON" : "OFF");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
        snprintf(feedback, sizeof(feedback), "Console opened");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL:
        snprintf(feedback, sizeof(feedback), "Experimental opened");
        break;
    case TOOLKIT_MENU_ACTION_SAVE_STATE:
        snprintf(feedback, sizeof(feedback), "Save State: %s",
                 result ? "requested" : "disabled ([toolkit] state is off)");
        break;
    case TOOLKIT_MENU_ACTION_LOAD_STATE:
        snprintf(feedback, sizeof(feedback), "Load State: %s",
                 result ? "requested" : "disabled ([toolkit] state is off)");
        break;
    case TOOLKIT_MENU_ACTION_BACK:
        snprintf(feedback, sizeof(feedback), "Back");
        break;
    case TOOLKIT_MENU_ACTION_RESUME:
        snprintf(feedback, sizeof(feedback), "Resume");
        break;
#if defined(IGI_MODS_ADVANCED)
    case TOOLKIT_MENU_ACTION_OPEN_WEAPONS:
        snprintf(feedback, sizeof(feedback), "Weapons opened");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_PLAYER:
        snprintf(feedback, sizeof(feedback), "Player Controls opened");
        break;
#endif
    default:
        snprintf(feedback, sizeof(feedback), "Action %d: %s", action_id,
                 result ? "OK" : "failed");
        break;
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: %s", feedback);
}

/* The live bridge supplies the InputBox reader; pure-model harnesses use this
 * empty default. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) void toolkit_menu_refresh_teleport_inputs(void) {}
__attribute__((weak)) void toolkit_menu_refresh_weapon_ammo(void) {}
#else
void toolkit_menu_refresh_teleport_inputs(void) {}
void toolkit_menu_refresh_weapon_ammo(void) {}
#endif

int toolkit_menu_run_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_TELEPORT: {
        int result = 0;
        if (!toolkit_menu_teleport_valid)
            toolkit_menu_refresh_teleport_inputs();
        if (toolkit_menu_teleport_valid) {
            toolkit_cheat_teleport(toolkit_menu_teleport_x, toolkit_menu_teleport_y,
                                   toolkit_menu_teleport_z);
            result = 1;
        }
        toolkit_menu_report_action(action_id, result);
        if (result && toolkit_menu_leave_handler)
            toolkit_menu_leave_handler();
        return result;
    }
    case TOOLKIT_MENU_ACTION_WEAPON:
        toolkit_menu_refresh_weapon_ammo();
        toolkit_cheat_weapon(toolkit_menu_weapon_id, toolkit_menu_weapon_amount);
        toolkit_menu_report_action(action_id, 1);
        if (toolkit_menu_leave_handler)
            toolkit_menu_leave_handler();
        return 1;
    case TOOLKIT_MENU_ACTION_SLOW_CYCLE:
        toolkit_menu_cycle_slow_motion();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_SLOW_DOWN:
        toolkit_menu_step_slow_motion(-TOOLKIT_MENU_SLOW_STEP);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_SLOW_UP:
        toolkit_menu_step_slow_motion(TOOLKIT_MENU_SLOW_STEP);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_FPS_DOWN:
    case TOOLKIT_MENU_ACTION_FPS_UP:
        toolkit_menu_step_fps(action_id == TOOLKIT_MENU_ACTION_FPS_DOWN ? -1 : 1);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_WEATHER_DOWN:
    case TOOLKIT_MENU_ACTION_WEATHER_UP:
        toolkit_menu_step_weather(action_id == TOOLKIT_MENU_ACTION_WEATHER_DOWN ? -1 : 1);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_COUNTRY_DOWN:
    case TOOLKIT_MENU_ACTION_COUNTRY_UP:
        toolkit_menu_step_country(action_id == TOOLKIT_MENU_ACTION_COUNTRY_DOWN ? -1 : 1);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_OVERLAY_MODE_DOWN:
    case TOOLKIT_MENU_ACTION_OVERLAY_MODE_UP:
        toolkit_menu_step_overlay_mode(action_id == TOOLKIT_MENU_ACTION_OVERLAY_MODE_DOWN ? -1 : 1);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_RESET:
        toolkit_menu_reset_mods();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
        toolkit_menu_overlay_toggle();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
    case TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL:
    case TOOLKIT_MENU_ACTION_OPEN_CHEATS:
    case TOOLKIT_MENU_ACTION_BACK: {
        int target = toolkit_menu_root_screen_id();
        if (action_id == TOOLKIT_MENU_ACTION_OPEN_CONSOLE)
            target = toolkit_menu_console_screen_id();
        else if (action_id == TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL)
            target = toolkit_menu_experimental_screen_id();
        else if (action_id == TOOLKIT_MENU_ACTION_OPEN_CHEATS)
            target = toolkit_menu_cheats_screen_id();
        if (toolkit_menu_request_handler)
            toolkit_menu_request_handler(target);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_SAVE_STATE:
        if (toolkit_state_enabled())
            toolkit_state_request_save();
        toolkit_menu_report_action(action_id, toolkit_state_enabled());
        return 1;
    case TOOLKIT_MENU_ACTION_LOAD_STATE:
        if (toolkit_state_enabled())
            toolkit_state_request_load();
        toolkit_menu_report_action(action_id, toolkit_state_enabled());
        return 1;
    case TOOLKIT_MENU_ACTION_RESUME:
        if (toolkit_menu_leave_handler)
            toolkit_menu_leave_handler();
        toolkit_menu_report_action(action_id, 1);
        return 1;
#if defined(IGI_MODS_ADVANCED)
    case TOOLKIT_MENU_ACTION_OPEN_WEAPONS:
    case TOOLKIT_MENU_ACTION_OPEN_PLAYER: {
        int target = action_id == TOOLKIT_MENU_ACTION_OPEN_WEAPONS
                         ? toolkit_menu_weapons_screen_id()
                         : toolkit_menu_player_screen_id();
        if (toolkit_menu_request_handler)
            toolkit_menu_request_handler(target);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    }
#endif
    default:
#if defined(IGI_MODS_ADVANCED)
        if (toolkit_menu_weapons_run_action(action_id))
            return 1;
#endif
        if (action_id >= TOOLKIT_MENU_ACTION_TOGGLE_BASE &&
            action_id < TOOLKIT_MENU_ACTION_TOGGLE_BASE + TOOLKIT_MENU_TOGGLE_COUNT) {
            int toggle_id = action_id - TOOLKIT_MENU_ACTION_TOGGLE_BASE;
            return toolkit_menu_set_toggle(toggle_id, !toolkit_menu_toggle_value(toggle_id));
        }
        toolkit_menu_report_action(action_id, 0);
        return 0;
    }
}

void toolkit_menu_set_request_handler(void (*handler)(int screen_id))
{
    toolkit_menu_request_handler = handler;
}

void toolkit_menu_set_leave_handler(void (*handler)(void))
{
    toolkit_menu_leave_handler = handler;
}

/* ---- standard pages ------------------------------------------------------ */

void toolkit_menu_define_default_pages(void)
{
    ToolkitMenuScreen *root = toolkit_menu_create_screen(toolkit_menu_root_screen_id(),
                                                         "Reversed Mods");
    if (root) {
        toolkit_menu_add_toggle(root, "Health", TOOLKIT_MENU_TOGGLE_HEALTH);
        toolkit_menu_add_toggle(root, "Ammo", TOOLKIT_MENU_TOGGLE_AMMO);
        toolkit_menu_add_toggle(root, "Magz", TOOLKIT_MENU_TOGGLE_MAGZ);
        toolkit_menu_add_toggle(root, "Anaconda Ammo", TOOLKIT_MENU_TOGGLE_ANACONDA);
        toolkit_menu_add_strip(root, "Slow Motion", TOOLKIT_MENU_STRIP_SLOW);
        toolkit_menu_add_strip(root, "FPS Limit", TOOLKIT_MENU_STRIP_FPS);
        toolkit_menu_add_strip(root, "Weather", TOOLKIT_MENU_STRIP_WEATHER);
        toolkit_menu_add_input(root, "Jump", TOOLKIT_MENU_INPUT_JUMP);
        toolkit_menu_add_input(root, "Speed", TOOLKIT_MENU_INPUT_SPEED);
        toolkit_menu_add_action(root, "Teleport", TOOLKIT_MENU_ACTION_TELEPORT);
        toolkit_menu_add_input(root, "Teleport X", TOOLKIT_MENU_INPUT_TELEPORT_X);
        toolkit_menu_add_input(root, "Teleport Y", TOOLKIT_MENU_INPUT_TELEPORT_Y);
        toolkit_menu_add_input(root, "Teleport Z", TOOLKIT_MENU_INPUT_TELEPORT_Z);
        toolkit_menu_add_list(root, "Weapon", TOOLKIT_MENU_LIST_WEAPONS);
        toolkit_menu_add_input(root, "Ammo Amount", TOOLKIT_MENU_INPUT_WEAPON_AMMO);
        toolkit_menu_add_action(root, "Add Weapon", TOOLKIT_MENU_ACTION_WEAPON);
        toolkit_menu_add_action(root, "Reset All", TOOLKIT_MENU_ACTION_RESET);
        toolkit_menu_add_toggle(root, "Debug Overlay", TOOLKIT_MENU_TOGGLE_OVERLAY);
        toolkit_menu_add_action(root, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(root, "Experimental", TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL);
        toolkit_menu_add_action(root, "Cheats", TOOLKIT_MENU_ACTION_OPEN_CHEATS);
        toolkit_menu_add_action(root, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *overlay = toolkit_menu_create_screen(toolkit_menu_overlay_screen_id(),
                                                            "Debug Overlay Settings");
    if (overlay) {
        toolkit_menu_add_toggle(overlay, "Debug Overlay", TOOLKIT_MENU_TOGGLE_OVERLAY);
        toolkit_menu_add_strip(overlay, "Style", TOOLKIT_MENU_STRIP_OVERLAY_MODE);
        toolkit_menu_add_action(overlay, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(overlay, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(overlay, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    /* Experimental: heuristic player save/load (off unless [toolkit] state). */
    ToolkitMenuScreen *experimental =
        toolkit_menu_create_screen(toolkit_menu_experimental_screen_id(), "Experimental");
    if (experimental) {
        toolkit_menu_add_action(experimental, "Save State (F5)", TOOLKIT_MENU_ACTION_SAVE_STATE);
        toolkit_menu_add_action(experimental, "Load State (F6)", TOOLKIT_MENU_ACTION_LOAD_STATE);
        toolkit_menu_add_action(experimental, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(experimental, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    /* Cheats: the built-in switches the recovered C11 natives implement. */
    ToolkitMenuScreen *cheats =
        toolkit_menu_create_screen(toolkit_menu_cheats_screen_id(), "Cheats");
    if (cheats) {
        toolkit_menu_add_strip(cheats, "Country", TOOLKIT_MENU_STRIP_COUNTRY);
        toolkit_menu_add_toggle(cheats, "Hardcore", TOOLKIT_MENU_TOGGLE_HARDCORE);
        toolkit_menu_add_toggle(cheats, "Win Input", TOOLKIT_MENU_TOGGLE_WININPUT);
        toolkit_menu_add_action(cheats, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(cheats, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    /* The `~` command screen is a single MenuFrame with one InputBox row. */
    ToolkitMenuScreen *console = toolkit_menu_create_screen(toolkit_menu_console_screen_id(),
                                                            "Console");
    if (console) {
        for (int line = 0; line < TOOLKIT_CONSOLE_LINES - 1; line++) {
            char label[32];
            snprintf(label, sizeof(label), "Console line %d", line);
            toolkit_menu_add_label(console, label, line);
        }
        toolkit_menu_add_input(console, "Command", TOOLKIT_MENU_INPUT_CONSOLE);
    }

#if defined(IGI_MODS_ADVANCED)
    toolkit_menu_weapons_define_pages();
#endif
}

void toolkit_menu_set_frame_rate(double fps)
{
    toolkit_menu_frame_rate = fps;
}

int toolkit_menu_fill_list(int list_id, void (*add_item)(void *context, const char *label, int id),
                           void *context)
{
    if (!add_item)
        return 0;
    if (list_id == TOOLKIT_MENU_LIST_OVERLAY) {
        char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS];
        int count = toolkit_overlay_render(toolkit_menu_frame_rate, lines);
        for (int index = 0; index < count; index++)
            add_item(context, lines[index], index);
        return count;
    }
    if (list_id == TOOLKIT_MENU_LIST_CONSOLE) {
        char lines[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS];
        int count = toolkit_console_scrollback_lines(lines, TOOLKIT_CONSOLE_LINES);
        for (int index = 0; index < count; index++)
            add_item(context, lines[index], index);
        return count;
    }
    if (list_id == TOOLKIT_MENU_LIST_WEAPONS) {
        int count = toolkit_menu_weapon_list_count > 0 ? toolkit_menu_weapon_list_count : 12;
        for (int index = 0; index < count; index++) {
            const char *name = toolkit_menu_weapon_list_count > 0
                                   ? toolkit_menu_weapon_names[index]
                                   : toolkit_menu_default_weapon_names[index];
            add_item(context, name, toolkit_menu_weapon_ids[index]);
        }
        return count;
    }
    return 0;
}
