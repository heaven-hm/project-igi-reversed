/* Reversed Mods - Code below here updated to add mods to original game: menu model and script writer.
 *
 * Model and QSC serializer for the Reversed Mods menu.  Nothing here touches
 * the game's memory: the model holds screens and rows, and the serializer
 * writes the same task shape the retail MenuManager reads (see
 * project-igi-mod-base src/ui/menu_script.cpp, ADAPTED under its own licence:
 * Task_DeclareParameters prologue, MenuScreen -> MenuFrame -> MenuText /
 * ToggleBox / ListBox nesting, 25 px rows with 4 px spacing, and the action
 * strings that call MenuManager_RequestScreen / MenuManager_LeaveMenus).
 */
#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"

#include <stdarg.h>
#include <stdio.h>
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
static int toolkit_menu_weapon_id = 1;
static int toolkit_menu_weapon_amount = 100;
static double toolkit_menu_frame_rate;

static void (*toolkit_menu_request_handler)(int screen_id);
static void (*toolkit_menu_leave_handler)(void);

void toolkit_menu_reset(void)
{
    memset(toolkit_menu_screens, 0, sizeof(toolkit_menu_screens));
    toolkit_menu_screen_count = 0;
    toolkit_menu_next_widget_id = TOOLKIT_MENU_WIDGET_ID_BASE;
    toolkit_menu_teleport_x = toolkit_menu_teleport_y = toolkit_menu_teleport_z = 0.0;
    toolkit_menu_teleport_valid = 0;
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

/* ---- QSC script writer --------------------------------------------------- */

typedef struct ToolkitMenuWriter {
    char *buffer;
    size_t size;
    size_t used;
    int overflow;
} ToolkitMenuWriter;

static void toolkit_menu_write(ToolkitMenuWriter *writer, const char *text)
{
    size_t length = strlen(text);
    if (writer->used + length + 1u > writer->size) {
        writer->overflow = 1;
        return;
    }
    memcpy(writer->buffer + writer->used, text, length);
    writer->used += length;
    writer->buffer[writer->used] = '\0';
}

static void toolkit_menu_write_format(ToolkitMenuWriter *writer, const char *format, ...)
{
    if (writer->overflow)
        return;
    char scratch[512];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(scratch, sizeof(scratch), format, arguments);
    va_end(arguments);
    toolkit_menu_write(writer, scratch);
}

/* Escape a QSC string literal the way the mod-base generator does. */
static void toolkit_menu_write_quoted(ToolkitMenuWriter *writer, const char *text)
{
    toolkit_menu_write(writer, "\"");
    for (const char *cursor = text ? text : ""; *cursor; cursor++) {
        if (*cursor == '\\' || *cursor == '"')
            toolkit_menu_write(writer, "\\");
        char glyph[2] = { *cursor, '\0' };
        toolkit_menu_write(writer, glyph);
    }
    toolkit_menu_write(writer, "\"");
}

static void toolkit_menu_write_quoted_format(ToolkitMenuWriter *writer, const char *format, ...)
{
    char scratch[256];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(scratch, sizeof(scratch), format, arguments);
    va_end(arguments);
    toolkit_menu_write_quoted(writer, scratch);
}

/* The action string a MenuText click runs.  The navigation ids use the retail
 * script symbols directly (they are registered with the live MenuManager
 * context by MenuManager_Create); the effect ids go through our runtime
 * callback so the flags change inside our own code. */
static void toolkit_menu_action_script(int action_id, char *buffer, size_t size)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
        snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                 TOOLKIT_MENU_OVERLAY_SCREEN_ID);
        break;
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
        snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                 TOOLKIT_MENU_CONSOLE_SCREEN_ID);
        break;
    case TOOLKIT_MENU_ACTION_BACK:
        snprintf(buffer, size, "MenuManager_RequestScreen(%d, FALSE)",
                 TOOLKIT_MENU_ROOT_SCREEN_ID);
        break;
    case TOOLKIT_MENU_ACTION_RESUME:
        /* Same close shape as the mod-base "Okay" button: run the callback and
         * leave to the retail in-game screen with reason 9 (idle). */
        snprintf(buffer, size, "IGI_RM_Action(%d) - MenuManager_LeaveMenus(%d, 9)", action_id,
                 TOOLKIT_MENU_IN_GAME_SCREEN_ID);
        break;
    default:
        snprintf(buffer, size, "IGI_RM_Action(%d)", action_id);
        break;
    }
}

static void toolkit_menu_write_declarations(ToolkitMenuWriter *writer)
{
    /* The parameter declaration prologue is verbatim from the known-good
     * mod-base script (src/ui/menu_script.cpp); the InputBox rows are the
     * retail "String Length" / "On Modify Script" / "Hide Input" trio. */
    toolkit_menu_write(writer,
        "Task_DeclareParameters(\"MenuScreen\", \"Background\", \"String32\", \"Frame x0\", "
        "\"Int32\", \"Frame y0\", \"Int32\", \"Frame x1\", \"Int32\", \"Frame y1\", \"Int32\", "
        "\"On Press Escape\", \"VarString\", \"On Init Data\", \"VarString\", \"On Change "
        "Data\", \"VarString\");\n"
        "Task_DeclareParameters(\"MenuFrame\", \"Sprite Resource\", \"String32\", \"X-Pos\", "
        "\"Int32\", \"Y-Pos\", \"Int32\", \"Width\", \"Int32\", \"Height\", \"Int32\", "
        "\"LineUpMode\", \"Int32\", \"X-Spacing\", \"Int16\", \"Y-Spacing\", \"Int16\", \"Is "
        "Selectable\", \"bool8\");\n"
        "Task_DeclareParameters(\"MenuText\", \"Text Resource\", \"String32\", \"Font "
        "Resource\", \"String32\", \"ColourIndex\", \"Int32\", \"On Click Script\", "
        "\"VarString\", \"Click Sound Resource\", \"String32\");\n"
        "Task_DeclareParameters(\"ToggleBox\", \"Get Data Script\", \"VarString\", \"Set Data "
        "Script\", \"VarString\");\n"
        "Task_DeclareParameters(\"ListBox\", \"Sprite Resource\", \"String32\", \"Font "
        "Resource\", \"String32\", \"Width\", \"Int32\", \"Collect Items Script\", "
        "\"VarString\", \"Get Data Script\", \"VarString\", \"Set Data Script\", \"VarString\", "
        "\"Modify Data Script\", \"VarString\");\n"
        "Task_DeclareParameters(\"InputBox\", \"Width\", \"Int32\", \"String Length\", "
        "\"Int32\", \"Get Data Script\", \"VarString\", \"Set Data Script\", \"VarString\", "
        "\"On Modify Script\", \"VarString\", \"Hide Input\", \"bool8\");\n");
}

static void toolkit_menu_write_row(ToolkitMenuWriter *writer, const ToolkitMenuScreen *screen,
                                   const ToolkitMenuRow *row, int row_index, int y)
{
    const int screen_x = screen->frame_x;
    const int screen_width = screen->frame_width;
    toolkit_menu_write_format(writer,
                              "Task_New(-1, \"MenuFrame\", \"row_%d\", \"\", %d, %d, %d, %d, 8, "
                              "20, 4, ",
                              row_index, screen_x, y, screen_width, TOOLKIT_MENU_ROW_HEIGHT);
    if (row->kind == TOOLKIT_MENU_ROW_ACTION) {
        char action_script[192];
        toolkit_menu_action_script(row->identifier, action_script, sizeof(action_script));
        toolkit_menu_write(writer, "FALSE, Task_New(-1, \"MenuText\", \"\", ");
        toolkit_menu_write_quoted(writer, row->label);
        toolkit_menu_write_format(writer, ", \"%s\", 2, ", TOOLKIT_MENU_FONT);
        toolkit_menu_write_quoted(writer, action_script);
        toolkit_menu_write(writer, ", \"\"))");
        return;
    }
    toolkit_menu_write(writer, "TRUE, Task_New(-1, \"MenuText\", \"\", ");
    toolkit_menu_write_quoted(writer, row->label);
    toolkit_menu_write_format(writer, ", \"%s\", 2, \"\", \"\")", TOOLKIT_MENU_FONT);
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE) {
        toolkit_menu_write_format(writer, ", Task_New(%d, \"ToggleBox\", \"\", ", row->widget_id);
        toolkit_menu_write_quoted_format(writer, "IGI_RM_GetToggle(%d)", row->identifier);
        toolkit_menu_write(writer, ", ");
        toolkit_menu_write_quoted_format(writer, "IGI_RM_SetToggle(%d,this.isOn)",
                                         row->identifier);
        toolkit_menu_write(writer, ")");
    } else if (row->kind == TOOLKIT_MENU_ROW_LIST) {
        toolkit_menu_write_format(writer,
                                  ", Task_New(%d, \"ListBox\", \"\", \"slide\", \"%s\", 140, ",
                                  row->widget_id, TOOLKIT_MENU_LIST_FONT);
        toolkit_menu_write_quoted_format(writer, "IGI_RM_FillList(%d)", row->identifier);
        toolkit_menu_write(writer, ", ");
        toolkit_menu_write_quoted_format(writer, "IGI_RM_GetList(%d)", row->identifier);
        toolkit_menu_write(writer, ", ");
        toolkit_menu_write_quoted_format(writer, "IGI_RM_SetList(%d,this.nActiveID)",
                                         row->identifier);
        toolkit_menu_write(writer, ", ");
        toolkit_menu_write_quoted_format(writer, "IGI_RM_SetList(%d,this.nActiveID)",
                                         row->identifier);
        toolkit_menu_write(writer, ")");
    } else if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
        toolkit_menu_write_format(writer, ", Task_New(%d, \"InputBox\", \"\", 240, 64, \"\", \"\", ",
                                  row->widget_id);
        toolkit_menu_write_quoted_format(writer, "IGI_RM_SubmitInput(%d,this.zData)",
                                         row->identifier);
        toolkit_menu_write(writer, ", FALSE)");
    }
    toolkit_menu_write(writer, ")");
}

static void toolkit_menu_write_screen(ToolkitMenuWriter *writer, const ToolkitMenuScreen *screen)
{
    const int x0 = screen->frame_x;
    const int y0 = screen->frame_y;
    const int width = screen->frame_width;
    const int height = (screen->row_count + 2) * TOOLKIT_MENU_ROW_PITCH + 8;
    const int x1 = x0 + width;
    const int y1 = y0 + height;
    char escape_script[192];
    toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESUME, escape_script, sizeof(escape_script));

    toolkit_menu_write_format(writer, "Task_New(%d, \"MenuScreen\", ", screen->screen_id);
    toolkit_menu_write_quoted(writer, screen->title);
    toolkit_menu_write(writer, ", \"\", ");
    toolkit_menu_write_format(writer, "%d, %d, %d, %d, ", x0, y0, x1, y1);
    toolkit_menu_write_quoted(writer, escape_script);
    toolkit_menu_write_format(writer,
                              ", \"\", \"\", Task_New(-1, \"MenuFrame\", \"\", \"\", %d, %d, %d, "
                              "%d, 1, 4, 4, FALSE, Task_New(-1, \"MenuText\", \"title\", ",
                              x0, y0, width, height);
    toolkit_menu_write_quoted(writer, screen->title);
    toolkit_menu_write_format(writer, ", \"%s\", 2, \"\", \"\")", TOOLKIT_MENU_FONT);

    int row_y = y0 + TOOLKIT_MENU_ROW_PITCH;
    for (int row_index = 0; row_index < screen->row_count; row_index++) {
        toolkit_menu_write(writer, ", ");
        toolkit_menu_write_row(writer, screen, &screen->rows[row_index], row_index, row_y);
        row_y += TOOLKIT_MENU_ROW_PITCH;
    }
    /* The close row sits after the last control row.  Selectable = FALSE so the
     * MenuText click runs (MenuManager_AddItems stops at a selectable window). */
    char resume_script[192];
    toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESUME, resume_script, sizeof(resume_script));
    toolkit_menu_write_format(writer,
                              ", Task_New(-1, \"MenuFrame\", \"CloseFrame\", \"\", %d, %d, %d, "
                              "%d, 8, 20, 4, FALSE, Task_New(-1, \"MenuText\", \"resume\", "
                              "\"Close\", \"%s\", 2, ",
                              x0, row_y, width, TOOLKIT_MENU_ROW_HEIGHT, TOOLKIT_MENU_FONT);
    toolkit_menu_write_quoted(writer, resume_script);
    toolkit_menu_write(writer, ", \"menu_ok\"))");
    toolkit_menu_write(writer, "));\n");
}

int toolkit_menu_build_script(char *buffer, size_t size)
{
    if (!buffer || size == 0)
        return -1;
    buffer[0] = '\0';
    ToolkitMenuWriter writer = { buffer, size, 0, 0 };
    toolkit_menu_write_declarations(&writer);
    for (int index = 0; index < toolkit_menu_screen_count; index++) {
        toolkit_menu_write_screen(&writer, &toolkit_menu_screens[index]);
    }
    if (writer.overflow)
        return -1;
    return (int)writer.used;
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

int toolkit_menu_set_toggle(int toggle_id, int enabled)
{
    switch (toggle_id) {
    case TOOLKIT_MENU_TOGGLE_GOD:
        toolkit_cheat_god(enabled ? 1 : 0);
        return 1;
    case TOOLKIT_MENU_TOGGLE_AMMO:
        toolkit_cheat_ammo(enabled ? 1 : 0);
        return 1;
    case TOOLKIT_MENU_TOGGLE_SLOW:
        toolkit_cheat_slow(enabled ? TOOLKIT_MENU_SLOW_MOTION_PERCENT : 100);
        return 1;
    default:
        return 0;
    }
}

void toolkit_menu_set_teleport_target(double x, double y, double z)
{
    toolkit_menu_teleport_x = x;
    toolkit_menu_teleport_y = y;
    toolkit_menu_teleport_z = z;
    toolkit_menu_teleport_valid = 1;
}

void toolkit_menu_set_weapon_grant(int weapon_id, int amount)
{
    toolkit_menu_weapon_id = weapon_id;
    toolkit_menu_weapon_amount = amount > 0 ? amount : 1;
}

int toolkit_menu_run_action(int action_id)
{
    switch (action_id) {
    case TOOLKIT_MENU_ACTION_TELEPORT:
        if (!toolkit_menu_teleport_valid)
            return 0;
        toolkit_cheat_teleport(toolkit_menu_teleport_x, toolkit_menu_teleport_y,
                               toolkit_menu_teleport_z);
        return 1;
    case TOOLKIT_MENU_ACTION_WEAPON:
        toolkit_cheat_weapon(toolkit_menu_weapon_id, toolkit_menu_weapon_amount);
        return 1;
    case TOOLKIT_MENU_ACTION_OPEN_OVERLAY:
    case TOOLKIT_MENU_ACTION_OPEN_CONSOLE:
    case TOOLKIT_MENU_ACTION_BACK: {
        int target = TOOLKIT_MENU_ROOT_SCREEN_ID;
        if (action_id == TOOLKIT_MENU_ACTION_OPEN_OVERLAY)
            target = TOOLKIT_MENU_OVERLAY_SCREEN_ID;
        else if (action_id == TOOLKIT_MENU_ACTION_OPEN_CONSOLE)
            target = TOOLKIT_MENU_CONSOLE_SCREEN_ID;
        if (toolkit_menu_request_handler)
            toolkit_menu_request_handler(target);
        return 1;
    }
    case TOOLKIT_MENU_ACTION_RESUME:
        if (toolkit_menu_leave_handler)
            toolkit_menu_leave_handler();
        return 1;
    default:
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
    ToolkitMenuScreen *root = toolkit_menu_create_screen(TOOLKIT_MENU_ROOT_SCREEN_ID,
                                                         "Reversed Mods");
    if (root) {
        toolkit_menu_add_toggle(root, "God Mode", TOOLKIT_MENU_TOGGLE_GOD);
        toolkit_menu_add_toggle(root, "Unlimited Ammo", TOOLKIT_MENU_TOGGLE_AMMO);
        toolkit_menu_add_toggle(root, "Slow Motion", TOOLKIT_MENU_TOGGLE_SLOW);
        toolkit_menu_add_action(root, "Teleport", TOOLKIT_MENU_ACTION_TELEPORT);
        toolkit_menu_add_action(root, "Weapon", TOOLKIT_MENU_ACTION_WEAPON);
        toolkit_menu_add_action(root, "Debug Overlay", TOOLKIT_MENU_ACTION_OPEN_OVERLAY);
        toolkit_menu_add_action(root, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(root, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *overlay = toolkit_menu_create_screen(TOOLKIT_MENU_OVERLAY_SCREEN_ID,
                                                            "Debug Overlay");
    if (overlay) {
        toolkit_menu_add_list(overlay, "Overlay", TOOLKIT_MENU_LIST_OVERLAY);
        toolkit_menu_add_action(overlay, "Console", TOOLKIT_MENU_ACTION_OPEN_CONSOLE);
        toolkit_menu_add_action(overlay, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(overlay, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }

    ToolkitMenuScreen *console = toolkit_menu_create_screen(TOOLKIT_MENU_CONSOLE_SCREEN_ID,
                                                            "Console");
    if (console) {
        toolkit_menu_add_list(console, "Output", TOOLKIT_MENU_LIST_CONSOLE);
        toolkit_menu_add_input(console, "Command", TOOLKIT_MENU_INPUT_CONSOLE);
        toolkit_menu_add_action(console, "Debug Overlay", TOOLKIT_MENU_ACTION_OPEN_OVERLAY);
        toolkit_menu_add_action(console, "Back", TOOLKIT_MENU_ACTION_BACK);
        toolkit_menu_add_action(console, "Resume", TOOLKIT_MENU_ACTION_RESUME);
    }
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
