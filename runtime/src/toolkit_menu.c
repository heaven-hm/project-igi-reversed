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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOOLKIT_MENU_ROW_HEIGHT 25
#define TOOLKIT_MENU_ROW_SPACING 4
#define TOOLKIT_MENU_ROW_PITCH (TOOLKIT_MENU_ROW_HEIGHT + TOOLKIT_MENU_ROW_SPACING)
#define TOOLKIT_MENU_FRAME_X 160
#define TOOLKIT_MENU_FRAME_Y 40
#define TOOLKIT_MENU_FRAME_WIDTH 360
#define TOOLKIT_MENU_WIDGET_ID_BASE 2100
#define TOOLKIT_MENU_FONT "font3.fnt"
#define TOOLKIT_MENU_LIST_FONT "font1.fnt"
#define TOOLKIT_MENU_SLOW_MOTION_PERCENT 50

static ToolkitMenuScreen toolkit_menu_screens[TOOLKIT_MENU_MAX_SCREENS];
static int toolkit_menu_screen_count;
static int toolkit_menu_next_widget_id = TOOLKIT_MENU_WIDGET_ID_BASE;

static double toolkit_menu_teleport_x, toolkit_menu_teleport_y, toolkit_menu_teleport_z;
static int toolkit_menu_teleport_valid;
static int toolkit_menu_teleport_axis_valid[3];
static int toolkit_menu_weapon_id = 1;
static int toolkit_menu_weapon_amount = 100;
static double toolkit_menu_frame_rate;

static void (*toolkit_menu_request_handler)(int screen_id);
static void (*toolkit_menu_leave_handler)(void);

static int toolkit_menu_root_id = TOOLKIT_MENU_SCREEN_ID_MIN;
static int toolkit_menu_overlay_id = TOOLKIT_MENU_SCREEN_ID_MIN + 1;
static int toolkit_menu_console_id = TOOLKIT_MENU_SCREEN_ID_MIN + 2;

int toolkit_menu_root_screen_id(void) { return toolkit_menu_root_id; }
int toolkit_menu_overlay_screen_id(void) { return toolkit_menu_overlay_id; }
int toolkit_menu_console_screen_id(void) { return toolkit_menu_console_id; }

static void toolkit_menu_rename_screen(int old_id, int new_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(old_id);
    if (screen && new_id > 0)
        screen->screen_id = new_id;
}

void toolkit_menu_set_screen_ids(int root, int overlay, int console)
{
    if (root <= 0 || overlay <= 0 || console <= 0)
        return;
    if (root == overlay || root == console || overlay == console)
        return;
    toolkit_menu_rename_screen(toolkit_menu_root_id, root);
    toolkit_menu_rename_screen(toolkit_menu_overlay_id, overlay);
    toolkit_menu_rename_screen(toolkit_menu_console_id, console);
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
    toolkit_menu_teleport_x = toolkit_menu_teleport_y = toolkit_menu_teleport_z = 0.0;
    toolkit_menu_teleport_valid = 0;
    toolkit_menu_teleport_axis_valid[0] = 0;
    toolkit_menu_teleport_axis_valid[1] = 0;
    toolkit_menu_teleport_axis_valid[2] = 0;
    toolkit_menu_weapon_id = 1;
    toolkit_menu_weapon_amount = 100;
    toolkit_menu_frame_rate = 0.0;
    toolkit_menu_request_handler = NULL;
    toolkit_menu_leave_handler = NULL;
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

/* ---- row scripts --------------------------------------------------------- */

/* The expression string a MenuText click (or a list collect item) runs.  The
 * navigation ids call the retail MenuManager script symbols, registered with
 * the live manager context by MenuManager_Create; the effect ids go through
 * our runtime callback so the toolkit flags change inside our own code. */
int toolkit_menu_action_script(int action_id, char *buffer, size_t size)
{
    if (!buffer || size == 0)
        return -1;
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
        return snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                        toolkit_menu_overlay_screen_id());
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
        return snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                        toolkit_menu_console_screen_id());
    case TOOLKIT_MENU_ACTION_BACK:
        return snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                        toolkit_menu_root_screen_id());
    case TOOLKIT_MENU_ACTION_RESUME:
        return snprintf(buffer, size, "IGI_RM_Action(%d) - MenuManager_LeaveMenus(%d, 9)",
                        action_id, TOOLKIT_MENU_IN_GAME_SCREEN_ID);
    default:
        return snprintf(buffer, size, "IGI_RM_Action(%d)", action_id);
    }
}

/* ---- row behaviour ------------------------------------------------------- */

int toolkit_menu_toggle_value(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_GOD:
        return toolkit_cheat_god_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_AMMO:
        return toolkit_cheat_ammo_enabled() ? 1 : 0;
    case TOOLKIT_MENU_TOGGLE_SLOW:
        return toolkit_cheat_slow_percent() < 100 ? 1 : 0;
    default:
        return -1;
    }
}

static const char *toolkit_menu_toggle_label(int toggle_id)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_GOD:
        return "God Mode";
    case TOOLKIT_MENU_TOGGLE_AMMO:
        return "Unlimited Ammo";
    case TOOLKIT_MENU_TOGGLE_SLOW:
        return "Slow Motion";
    default:
        return "Toggle";
    }
}

int toolkit_menu_set_toggle(int toggle_id, int enabled)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_GOD:
        toolkit_cheat_god(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_AMMO:
        toolkit_cheat_ammo(enabled ? 1 : 0);
        break;
    case TOOLKIT_MENU_TOGGLE_SLOW:
        toolkit_cheat_slow(enabled ? TOOLKIT_MENU_SLOW_MOTION_PERCENT : 100);
        break;
    default:
        return 0;
    }
    char feedback[96];
    snprintf(feedback, sizeof(feedback), "%s: %s",
             toolkit_menu_toggle_label(toggle_id), enabled ? "ON" : "OFF");
    toolkit_status_message(feedback);
    return 1;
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

void toolkit_menu_set_weapon_grant(int weapon_id, int amount)
{
    toolkit_menu_weapon_id = weapon_id;
    toolkit_menu_weapon_amount = amount > 0 ? amount : 1;
}

int toolkit_menu_cycle_slow_motion(void)
{
    int percent = toolkit_cheat_slow_percent() - TOOLKIT_MENU_SLOW_MOTION_STEP;
    if (percent < TOOLKIT_CHEAT_SLOW_MIN)
        percent = 100;
    return toolkit_cheat_slow(percent);
}

void toolkit_menu_reset_mods(void)
{
    toolkit_cheats_reset();
    toolkit_menu_teleport_x = toolkit_menu_teleport_y = toolkit_menu_teleport_z = 0.0;
    toolkit_menu_teleport_valid = 0;
    toolkit_menu_weapon_id = 1;
    toolkit_menu_weapon_amount = 100;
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
        snprintf(feedback, sizeof(feedback), "Weapon Spawn: %s",
                 result ? "armed" : "not ready");
        break;
    case TOOLKIT_MENU_ACTION_SLOW_CYCLE:
        snprintf(feedback, sizeof(feedback), "Slow Motion: %d%%", toolkit_cheat_slow_percent());
        break;
    case TOOLKIT_MENU_ACTION_RESET:
        snprintf(feedback, sizeof(feedback), "Reset All: %s",
                 result ? "every mod returned to stock" : "failed");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
        snprintf(feedback, sizeof(feedback), "Debug Overlay opened");
        break;
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
        snprintf(feedback, sizeof(feedback), "Console opened");
        break;
    case TOOLKIT_MENU_ACTION_BACK:
        snprintf(feedback, sizeof(feedback), "Back");
        break;
    case TOOLKIT_MENU_ACTION_RESUME:
        snprintf(feedback, sizeof(feedback), "Resume");
        break;
    default:
        snprintf(feedback, sizeof(feedback), "Action %d: %s", action_id,
                 result ? "OK" : "failed");
        break;
    }
    toolkit_status_message(feedback);
}

int toolkit_menu_run_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_TELEPORT: {
        int result = 0;
        if (toolkit_menu_teleport_valid) {
            toolkit_cheat_teleport(toolkit_menu_teleport_x, toolkit_menu_teleport_y,
                                   toolkit_menu_teleport_z);
            result = 1;
        }
        toolkit_menu_report_action(action_id, result);
        return result;
    }
    case TOOLKIT_MENU_ACTION_WEAPON:
        if (!toolkit_cheat_weapon_pending())
            toolkit_cheat_weapon(toolkit_menu_weapon_id, toolkit_menu_weapon_amount);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_SLOW_CYCLE:
        toolkit_menu_cycle_slow_motion();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_RESET:
        toolkit_menu_reset_mods();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
    case TOOLKIT_MENU_ACTION_BACK: {
        int target = toolkit_menu_root_screen_id();
        if (action_id == TOOLKIT_MENU_ACTION_OPEN_OVERLAY)
            target = toolkit_menu_overlay_screen_id();
        else if (action_id == TOOLKIT_MENU_ACTION_OPEN_CONSOLE)
            target = toolkit_menu_console_screen_id();
        if (toolkit_menu_request_handler)
            toolkit_menu_request_handler(target);
        toolkit_menu_report_action(action_id, 1);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_RESUME:
        if (toolkit_menu_leave_handler)
            toolkit_menu_leave_handler();
        toolkit_menu_report_action(action_id, 1);
        return 1;
    default:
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
        toolkit_menu_add_toggle(root, "God Mode", TOOLKIT_MENU_TOGGLE_GOD);
        toolkit_menu_add_toggle(root, "Unlimited Ammo", TOOLKIT_MENU_TOGGLE_AMMO);
        toolkit_menu_add_action(root, "Slow Motion", TOOLKIT_MENU_ACTION_SLOW_CYCLE);
        toolkit_menu_add_action(root, "Teleport", TOOLKIT_MENU_ACTION_TELEPORT);
        toolkit_menu_add_input(root, "Teleport X", TOOLKIT_MENU_INPUT_TELEPORT_X);
        toolkit_menu_add_input(root, "Teleport Y", TOOLKIT_MENU_INPUT_TELEPORT_Y);
        toolkit_menu_add_input(root, "Teleport Z", TOOLKIT_MENU_INPUT_TELEPORT_Z);
        toolkit_menu_add_action(root, "Weapon Spawn", TOOLKIT_MENU_ACTION_WEAPON);
        toolkit_menu_add_action(root, "Reset All", TOOLKIT_MENU_ACTION_RESET);
        toolkit_menu_add_action(root, "Debug Overlay", TOOLKIT_MENU_ACTION_OPEN_OVERLAY);
        toolkit_menu_add_action(root, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(root, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *overlay = toolkit_menu_create_screen(toolkit_menu_overlay_screen_id(),
                                                            "Debug Overlay");
    if (overlay) {
        toolkit_menu_add_list(overlay, "Overlay", TOOLKIT_MENU_LIST_OVERLAY);
        toolkit_menu_add_action(overlay, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(overlay, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(overlay, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    /* The `~` command screen is a single MenuFrame with one InputBox row. */
    ToolkitMenuScreen *console = toolkit_menu_create_screen(toolkit_menu_console_screen_id(),
                                                            "Console");
    if (console)
        toolkit_menu_add_input(console, "Command", TOOLKIT_MENU_INPUT_CONSOLE);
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
    return 0;
}
