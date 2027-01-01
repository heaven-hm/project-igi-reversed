/* Reversed Mods - Code below here updated to add mods to original game: live MenuManager bridge.
 *
 * Host bridge between the Reversed Mods menu model and the game's own menu
 * system.  The MenuScreen / MenuFrame / MenuText / ToggleBox / ListBox /
 * InputBox tasks are created in C with the game's Task_New and the widget
 * parameter tables, in the same nesting and layout as project-igi-mod-base
 * (src/ui/menu_script.cpp): one MenuScreen covering the page rect, one
 * non-selectable MenuFrame holding the title, the row frames and a
 * ControlsFrame with Okay / Cancel, and each row frame holding its MenuText
 * label plus the toggle / list / input widget.  The screens are requested and
 * left through the recovered MenuManager natives called by symbol.
 */
#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "runtime.h"
#include "toolkit_task.h"
#if defined(IGI_MODS_ADVANCED)
#include "toolkit_menu_weapons.h"
#endif
#include "../../src/menu/menu.h"
#include "../../src/qtask/qtask.h"
#include "../../src/script/script.h"
#include "../../src/core/core.h"
#include "../../src/varstring/varstring.h"
#include "../../src/mem/mem.h"
#include "../../src/toolkit_guest.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int toolkit_shutting_down(void) { return 0; }
__attribute__((weak)) void toolkit_console_level_tick(void) {}
#endif

#define TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE 9u
/* MenuManager state 2 is the live menu; state 3 is MenuManager_Pause, which an
 * activated InputBox sets while it reads typed keys, so both are active pages. */
#define TOOLKIT_MENU_PAGE_ACTIVE_STATE(state) ((state) == 2u || (state) == 3u)
#define TOOLKIT_MENU_TASK_MANAGER_OFFSET 0x44u
#define TOOLKIT_MENU_EXPRESSION_POOL 65536u
#define TOOLKIT_MENU_EXPRESSION_BYTES 40u
#define TOOLKIT_MENU_ROW_HEIGHT 25
#define TOOLKIT_MENU_TITLE_HEIGHT 20
#define TOOLKIT_MENU_ROW_SPACING 1
#define TOOLKIT_MENU_ROW_PITCH (TOOLKIT_MENU_ROW_HEIGHT + TOOLKIT_MENU_ROW_SPACING)
#define TOOLKIT_MENU_INPUT_VALUE_CHARS 80
#define TOOLKIT_MENU_STRIP_VALUE_CHARS 32
#define TOOLKIT_MENU_HISTORY_LINES (TOOLKIT_CONSOLE_LINES - 1)
#define TOOLKIT_MENU_WIDGET_ID_MIN 2100
#define TOOLKIT_MENU_WIDGET_ID_MAX 2999

static int toolkit_menu_script_ready;
static int toolkit_menu_callbacks_registered;
static uint32_t toolkit_menu_bound_manager;
static int toolkit_menu_pending_screen;
static int toolkit_menu_pending_close;
static int toolkit_menu_refresh_widget;
static int toolkit_menu_last_screen;
static int toolkit_menu_driving;
static uint32_t toolkit_menu_drive_at;
static uint16_t toolkit_menu_list_box_type;
static uint16_t toolkit_menu_toggle_box_type;
static int toolkit_menu_pause_owned;
static void toolkit_menu_apply_fps_limit(int fps);
static void toolkit_menu_reset_live_fields(void);
static int toolkit_menu_prefill_screen;
static int toolkit_menu_player_weapon_sync_pending;
static int toolkit_menu_state_readout_pending;
static int32_t toolkit_menu_pointer_x;
static int32_t toolkit_menu_pointer_y;
static int toolkit_menu_pointer_click_pending;
static uint32_t toolkit_menu_screen_tasks[TOOLKIT_MENU_SCREEN_SLOTS];
static uint32_t toolkit_menu_row_labels[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_row_frames[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_row_widgets[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_strip_down[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_strip_up[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_strip_value[TOOLKIT_MENU_SCREEN_SLOTS][TOOLKIT_MENU_MAX_ROWS];
static uint32_t toolkit_menu_strip_node[TOOLKIT_MENU_STRIP_COUNT];
static char toolkit_menu_strip_shown[TOOLKIT_MENU_STRIP_COUNT][TOOLKIT_MENU_STRIP_VALUE_CHARS];
static uint32_t toolkit_menu_screen_containers[TOOLKIT_MENU_SCREEN_SLOTS];
static uint32_t toolkit_menu_screen_titles[TOOLKIT_MENU_SCREEN_SLOTS];
static uint32_t toolkit_menu_resource_nodes[64];
static int toolkit_menu_resource_node_count;
static int toolkit_menu_cleanup_pending;
static void toolkit_menu_cleanup(uint32_t manager);
static void toolkit_menu_delete_task(uint32_t task);
static void toolkit_menu_discard_build(uint32_t manager);
static int toolkit_menu_screen_ids_chosen;
static int toolkit_menu_widget_ids_chosen;
static int toolkit_menu_has_list(int screen_id);
static void toolkit_menu_refresh_lists(int screen_id, int include_static);
static void toolkit_menu_set_input_text(int screen_id, int input_id, const char *text);

extern uint32_t win32_tick_count(void);

/* Every Reversed Mods page id, in the slot order toolkit_menu_screen_index
 * uses.  The advanced edition adds the Weapons and Player Controls pages. */
static void toolkit_menu_page_ids(int *ids)
{
    ids[0] = toolkit_menu_root_screen_id();
    ids[1] = toolkit_menu_overlay_screen_id();
    ids[2] = toolkit_menu_console_screen_id();
    ids[3] = toolkit_menu_experimental_screen_id();
#if defined(IGI_MODS_ADVANCED)
    ids[4] = toolkit_menu_weapons_screen_id();
    ids[5] = toolkit_menu_player_screen_id();
#endif
}


static uint32_t toolkit_menu_guest_string_alloc(const char *text)
{
    static uint32_t buffer;
    if (!buffer)
        buffer = scratch_alloc_permanent(256u, 1);
    if (!buffer)
        return 0;
    const char *value = text ? text : "";
    uint32_t length = (uint32_t)strlen(value) + 1u;
    if (length > 256u)
        length = 256u;
    if (!Guest_MemoryWriteString(buffer, length, value))
        return 0;
    return buffer;
}

static uint32_t toolkit_menu_read_u32(uint32_t address)
{
    uint32_t value = 0u;
    Guest_MemoryReadU32(address, &value);
    return value;
}

static int toolkit_menu_script_arg_int(uint32_t script_args, int index)
{
    return Script_GetArgInt((ScriptArgs *)(uintptr_t)script_args, index);
}

static int toolkit_menu_script_arg_string(uint32_t script_args, int index, char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    if (!script_args)
        return 0;
    static uint32_t buffer;
    static size_t buffer_size;
    if (buffer_size < size) {
        buffer = scratch_alloc_permanent((uint32_t)size, 1);
        buffer_size = buffer ? size : 0u;
    }
    if (!buffer)
        return 0;
    Script_GetArgString((int32_t)script_args, index, buffer, (uint32_t)size);
    Guest_MemoryReadString(buffer, out, size);
    return 1;
}

/* ---- live game lookups --------------------------------------------------- */

static uint32_t toolkit_menu_live_manager(void)
{
    uint32_t root = Guest_GameRoot();
    if (!root)
        return 0;
    uint32_t children = 0u;
    if (!Guest_MemoryReadU32(root + 8u, &children) || !children)
        return 0;
    uint16_t manager_type = MenuManager_GetType();
    if (!manager_type)
        return 0;
    return igi_guest_addr(Task_FindChild((Task *)(uintptr_t)root, manager_type));
}

static uint32_t toolkit_menu_task_by_id(int task_id)
{
    return igi_guest_addr(Task_FindById(task_id));
}

/* Screen and widget ids are chosen against the live task table, so a page
 * built for a new MenuManager must not reuse the ids of the old manager's
 * screens. */
static void toolkit_menu_reset_ids(void)
{
    toolkit_menu_screen_ids_chosen = 0;
    toolkit_menu_widget_ids_chosen = 0;
}

/* A screen task belongs to the manager only when Task_FindById resolves to the
 * task we built for it and that task still carries our manager pointer. */
static int toolkit_menu_owns_screen(uint32_t manager, int screen_id)
{
    uint32_t task = toolkit_menu_task_by_id(screen_id);
    if (!task || !manager)
        return 0;
    int ours = 0;
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++)
        if (toolkit_menu_screen_tasks[index] == task)
            ours = 1;
    if (!ours)
        return 0;
    uint32_t bound = 0u;
    return Guest_MemoryReadU32(task + TOOLKIT_MENU_TASK_MANAGER_OFFSET, &bound) && bound == manager;
}

static uint32_t toolkit_menu_call_symbol(const char *name, int argument_count,
                                         const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    if (!address)
        return 0u;
    return guest_call(rt_current_ctx(), address, argument_count, arguments);
}

/* ---- synthetic ScriptArgs for the MenuManager command natives ------------ */

static int toolkit_menu_write_int_expr(uint32_t expression, int value)
{
    if (!Guest_MemoryFill(expression, TOOLKIT_MENU_EXPRESSION_BYTES, 0))
        return 0;
    return Guest_MemoryWriteU8(expression, 1u) &&
           Guest_MemoryWriteU8(expression + 1u, 0u) &&
           Guest_MemoryWriteU32(expression + 8u, (uint32_t)value);
}

static uint32_t toolkit_menu_build_script_args(int first, int second)
{
    static uint32_t block;
    if (!block)
        block = scratch_alloc_permanent(100u, 4);
    if (!block)
        return 0;
    uint32_t expression_zero = block;
    uint32_t expression_one = block + TOOLKIT_MENU_EXPRESSION_BYTES;
    uint32_t script_args = block + 2u * TOOLKIT_MENU_EXPRESSION_BYTES;
    uint32_t argument_list = script_args + 12u;
    if (!toolkit_menu_write_int_expr(expression_zero, first) ||
        !toolkit_menu_write_int_expr(expression_one, second) ||
        !Guest_MemoryWriteU32(argument_list, expression_zero) ||
        !Guest_MemoryWriteU32(argument_list + 4u, expression_one) ||
        !Guest_MemoryWriteU32(script_args, 2u) ||
        !Guest_MemoryWriteU32(script_args + 4u, 0u) ||
        !Guest_MemoryWriteU32(script_args + 8u, argument_list))
        return 0;
    return script_args;
}

static uint32_t toolkit_menu_script_value_out(void)
{
    static uint32_t value;
    if (!value)
        value = scratch_alloc_permanent(24u, 4);
    return value;
}

static int toolkit_menu_screen_of_manager(uint32_t manager)
{
    if (!manager)
        return 0;
    uint32_t screen = 0u;
    uint32_t state = 0u;
    if (!Guest_MenuManagerScreenState(manager, &screen, &state))
        return 0;
    if (state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE)
        return 0;
    return (int)screen;
}

int toolkit_menu_active_screen(void)
{
    if (toolkit_menu_bound_manager)
        return toolkit_menu_screen_of_manager(toolkit_menu_bound_manager);
    return toolkit_menu_screen_of_manager(toolkit_menu_live_manager());
}

static int toolkit_menu_switch_screen(int screen_id);

int toolkit_menu_request(int screen_id)
{
    if (screen_id <= 0)
        return 0;
    uint32_t manager = toolkit_menu_live_manager();
    if (!manager || !toolkit_menu_owns_screen(manager, screen_id)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-menu: screen %d is not ours on manager %08X", screen_id,
                       manager);
        return 0;
    }
    /* Open directly from the idle state; RequestScreen is the in-menu
     * transition and has no fade context to advance from state 6. */
    if (!Guest_MenuManagerSetScreenState(manager, (uint32_t)screen_id, 1u))
        return 0;
    toolkit_menu_refresh_widget = 0;
    return 1;
}

/* 1 when the screen is one of the Reversed Mods pages, not a retail screen. */
static int toolkit_menu_is_our_screen(int screen_id)
{
    if (screen_id <= 0)
        return 0;
    int page_ids[TOOLKIT_MENU_SCREEN_SLOTS];
    toolkit_menu_page_ids(page_ids);
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++)
        if (page_ids[index] == screen_id)
            return 1;
    return 0;
}

/* The pending request is set before the free screen ids are chosen, so a
 * request for a default page id is remapped to the id we actually picked. */
static int toolkit_menu_resolve_screen_id(int screen_id)
{
    if (toolkit_menu_is_our_screen(screen_id))
        return screen_id;
    int page_ids[TOOLKIT_MENU_SCREEN_SLOTS];
    toolkit_menu_page_ids(page_ids);
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++)
        if (screen_id == TOOLKIT_MENU_SCREEN_ID_MIN + index)
            return page_ids[index];
    return screen_id;
}

static int toolkit_menu_switch_screen(int screen_id)
{
    uint32_t manager = toolkit_menu_live_manager();
    if (!manager || !toolkit_menu_owns_screen(manager, screen_id))
        return 0;
    uint32_t script_args = toolkit_menu_build_script_args(screen_id, 0);
    uint32_t result = toolkit_menu_script_value_out();
    if (!script_args || !result)
        return 0;
    MenuManager_RequestScreen((ScriptValue *)(uintptr_t)result,
                              (MenuManager *)(uintptr_t)manager,
                              (void *)(uintptr_t)script_args);
    toolkit_menu_refresh_widget = 0;
    return 1;
}

int toolkit_menu_leave(int return_screen_id, int reason)
{
    uint32_t manager = toolkit_menu_live_manager();
    if (!manager)
        return 0;
    uint32_t script_args = toolkit_menu_build_script_args(return_screen_id, reason);
    uint32_t result = toolkit_menu_script_value_out();
    if (!script_args || !result)
        return 0;
    MenuManager_LeaveMenus((ScriptValue *)(uintptr_t)result,
                           (MenuManager *)(uintptr_t)manager,
                           (void *)(uintptr_t)script_args);
    toolkit_menu_refresh_widget = 0;
    return 1;
}

/* ---- script callback functions (registered with the game script engine) --- */

static void toolkit_menu_write_script_result(uint32_t out_address, int value)
{
    if (!Guest_MemoryFill(out_address, 24u, 0))
        return;
    double real_value = (double)value;
    static uint32_t empty_text;
    if (!empty_text) {
        empty_text = scratch_alloc_permanent(1u, 1);
        if (empty_text)
            Guest_MemoryWriteU8(empty_text, 0u);
    }
    Guest_MemoryWriteU32(out_address, (uint32_t)value);
    Guest_MemoryWriteBytes(out_address + 8u, &real_value, 8u);
    Guest_MemoryWriteU32(out_address + 16u, empty_text);
}

static void toolkit_menu_prolog(Ctx *context, uint32_t *out, uint32_t *data, uint32_t *args)
{
    *out = 0u;
    *data = 0u;
    *args = 0u;
    if (!Guest_MemoryRangeValid(context->r[4], 16u))
        return;
    Guest_MemoryReadU32(context->r[4] + 4u, out);
    Guest_MemoryReadU32(context->r[4] + 8u, data);
    Guest_MemoryReadU32(context->r[4] + 12u, args);
}

static void toolkit_menu_epilog(Ctx *context, uint32_t out, int value)
{
    toolkit_menu_write_script_result(out, value);
    context->r[0] = out;
    context->r[4] += 4u;
}

static void toolkit_menu_script_action(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int action_id = toolkit_menu_script_arg_int(args, 0);
    int result = toolkit_menu_run_action(action_id);
    toolkit_menu_epilog(context, out, result);
}

static void toolkit_menu_script_get_toggle(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int toggle_id = toolkit_menu_script_arg_int(args, 0);
    toolkit_menu_epilog(context, out, toolkit_menu_toggle_value(toggle_id));
}

static void toolkit_menu_script_set_toggle(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int toggle_id = toolkit_menu_script_arg_int(args, 0);
    int enabled = toolkit_menu_script_arg_int(args, 1);
    int result = toolkit_menu_set_toggle(toggle_id, enabled);
    toolkit_menu_epilog(context, out, result);
}

typedef struct ToolkitMenuAddItemContext {
    uint32_t guest_buffer;
} ToolkitMenuAddItemContext;

static void toolkit_menu_add_list_item(void *user_context, const char *label, int id)
{
    (void)user_context;
    if (!label)
        return;
    uint32_t guest_text = toolkit_menu_guest_string_alloc(label);
    if (!guest_text)
        return;
    ListBox_AddItem((const char *)(uintptr_t)guest_text, id);
}

static void toolkit_menu_script_fill_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int list_id = toolkit_menu_script_arg_int(args, 0);
    ToolkitMenuAddItemContext item_context = { 0 };
    toolkit_menu_fill_list(list_id, toolkit_menu_add_list_item, &item_context);
    toolkit_menu_epilog(context, out, 1);
}

static void toolkit_menu_script_get_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int list_id = toolkit_menu_script_arg_int(args, 0);
    (void)list_id;
    toolkit_menu_epilog(context, out, 0);
}

static void toolkit_menu_script_set_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    toolkit_menu_epilog(context, out, 0);
}

static uint32_t toolkit_menu_input_task(int screen_id, int input_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return 0;
    for (int index = 0; index < screen->row_count; index++)
        if (screen->rows[index].kind == TOOLKIT_MENU_ROW_INPUT &&
            screen->rows[index].identifier == input_id)
            return toolkit_menu_task_by_id(screen->rows[index].widget_id);
    return 0;
}

static int toolkit_menu_input_text(int screen_id, int input_id, char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    uint32_t task = toolkit_menu_input_task(screen_id, input_id);
    if (!task)
        return 0;
    return Guest_TaskNameRead(task, out, size);
}

static void toolkit_menu_input_clear(int screen_id, int input_id)
{
    uint32_t task = toolkit_menu_input_task(screen_id, input_id);
    if (task)
        Guest_TaskNameClear(task);
}

static void toolkit_menu_focus_input_task(uint32_t task)
{
    if (!task)
        return;
    uint32_t activate_arguments[1] = { task };
    toolkit_menu_call_symbol("InputBox_Activate", 1, activate_arguments);
    char current[TOOLKIT_CONSOLE_INPUT_CHARS];
    current[0] = '\0';
    Guest_TaskNameRead(task, current, sizeof(current));
    Guest_MemoryWriteU8(task + 0x195u, 1u);
    Guest_MemoryWriteU32(task + 0x1a0u, (uint32_t)strlen(current));
    uint32_t manager = toolkit_menu_live_manager();
    if (manager) {
        uint32_t pause_arguments[1] = { manager };
        toolkit_menu_call_symbol("MenuManager_Pause", 1, pause_arguments);
    }
}

static void toolkit_menu_focus_input(int screen_id, int input_id)
{
    toolkit_menu_focus_input_task(toolkit_menu_input_task(screen_id, input_id));
}

/* The game's InputBox draws its blinking caret only after the row is
 * activated; ~ opens the console page, so activate its command box here and
 * place the caret at the end of the text. */
static void toolkit_menu_focus_console_input(void)
{
    toolkit_menu_focus_input_task(toolkit_menu_input_task(
        toolkit_menu_console_screen_id(), TOOLKIT_MENU_INPUT_CONSOLE));
}

static void toolkit_menu_console_history_reset(void);

static void toolkit_menu_script_focus_input(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int input_id = toolkit_menu_script_arg_int(args, 0);
    int screen_id = toolkit_menu_input_screen(input_id);
    if (!screen_id)
        screen_id = toolkit_menu_root_screen_id();
    toolkit_menu_focus_input(screen_id, input_id);
    toolkit_menu_epilog(context, out, 1);
}

static int toolkit_menu_console_history_index = -1;
static char toolkit_menu_console_history_recalled[TOOLKIT_CONSOLE_INPUT_CHARS];

static void toolkit_menu_console_history_reset(void)
{
    toolkit_menu_console_history_index = -1;
    toolkit_menu_console_history_recalled[0] = '\0';
}

/* Up/Down in the console InputBox recall submitted commands newest-first,
 * replacing the box text and putting the caret at the end. */
static void toolkit_menu_console_history_key(int direction)
{
    uint32_t task = toolkit_menu_input_task(toolkit_menu_console_screen_id(),
                                            TOOLKIT_MENU_INPUT_CONSOLE);
    if (!task)
        return;
    char current[TOOLKIT_CONSOLE_INPUT_CHARS];
    current[0] = '\0';
    Guest_TaskNameRead(task, current, sizeof(current));
    if (strcmp(current, toolkit_menu_console_history_recalled) != 0)
        toolkit_menu_console_history_index = -1;
    char recalled[TOOLKIT_CONSOLE_INPUT_CHARS];
    if (!toolkit_console_history_walk(&toolkit_menu_console_history_index, direction, recalled,
                                      sizeof(recalled)))
        return;
    Guest_TaskNameWrite(task, recalled);
    Guest_MemoryWriteU32(task + 0x1a0u, (uint32_t)strlen(recalled));
    snprintf(toolkit_menu_console_history_recalled,
             sizeof(toolkit_menu_console_history_recalled), "%s", recalled);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: console history recall \"%s\"",
                   recalled);
}

static void toolkit_menu_clear_console_input(void)
{
    uint32_t task = toolkit_menu_input_task(toolkit_menu_console_screen_id(),
                                            TOOLKIT_MENU_INPUT_CONSOLE);
    if (!task)
        return;
    Guest_TaskNameWrite(task, "");
    Guest_MemoryWriteU32(task + 0x1a0u, 0u);
}

static void toolkit_menu_submit_console_input(void)
{
    uint32_t task = toolkit_menu_input_task(toolkit_menu_console_screen_id(),
                                            TOOLKIT_MENU_INPUT_CONSOLE);
    if (!task)
        return;
    char line[TOOLKIT_CONSOLE_INPUT_CHARS];
    if (!toolkit_menu_input_text(toolkit_menu_console_screen_id(), TOOLKIT_MENU_INPUT_CONSOLE,
                                 line, sizeof(line)) ||
        !line[0])
        return;
    toolkit_console_submit_line(line);
    toolkit_menu_clear_console_input();
    toolkit_menu_console_history_reset();
    toolkit_menu_focus_console_input();
}

static int toolkit_menu_parse_ammo_amount(const char *text)
{
    if (!text)
        return 0;
    while (*text == ' ' || *text == '\t')
        text++;
    char *end = NULL;
    long amount = strtol(text, &end, 10);
    if (end == text)
        return 0;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end || amount <= 0 || amount > 9999)
        return 0;
    return (int)amount;
}

static void toolkit_menu_script_submit_input(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int input_id = toolkit_menu_script_arg_int(args, 0);
    char line[TOOLKIT_CONSOLE_INPUT_CHARS];
    toolkit_menu_script_arg_string(args, 1, line, sizeof(line));
    int screen_id = toolkit_menu_input_screen(input_id);
    if (!screen_id)
        screen_id = toolkit_menu_root_screen_id();
    char row_text[TOOLKIT_CONSOLE_INPUT_CHARS] = { 0 };
    if (toolkit_menu_input_text(screen_id, input_id, row_text, sizeof(row_text)) && row_text[0])
        snprintf(line, sizeof(line), "%s", row_text);
    int result = 0;
    if (input_id == TOOLKIT_MENU_INPUT_CONSOLE) {
        result = toolkit_console_submit_line(line) >= 0 ? 1 : 0;
        toolkit_menu_clear_console_input();
        toolkit_menu_focus_console_input();
        toolkit_menu_refresh_widget = 0;
    } else if (input_id >= TOOLKIT_MENU_INPUT_TELEPORT_X &&
               input_id <= TOOLKIT_MENU_INPUT_TELEPORT_Z) {
        result = toolkit_menu_set_teleport_axis_text(input_id - TOOLKIT_MENU_INPUT_TELEPORT_X,
                                                     line);
        if (result)
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: teleport %c set",
                           "XYZ"[input_id - TOOLKIT_MENU_INPUT_TELEPORT_X]);
    } else if (input_id == TOOLKIT_MENU_INPUT_WEAPON_AMMO) {
        int amount = toolkit_menu_parse_ammo_amount(line);
        if (amount > 0) {
            toolkit_menu_set_weapon_grant(toolkit_menu_selected_weapon_id(), amount);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: weapon ammo %d", amount);
            result = 1;
        }
    } else if (input_id == TOOLKIT_MENU_INPUT_JUMP || input_id == TOOLKIT_MENU_INPUT_SPEED) {
        result = toolkit_menu_set_mod_value_text(input_id, line);
        if (result) {
            char display[32];
            double value = input_id == TOOLKIT_MENU_INPUT_JUMP ? toolkit_cheat_jump_value()
                                                               : toolkit_cheat_speed_value();
            snprintf(display, sizeof(display), "%g", value);
            toolkit_menu_set_input_text(screen_id, input_id, display);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: %s %s",
                           input_id == TOOLKIT_MENU_INPUT_JUMP ? "jump" : "speed", display);
        }
#if defined(IGI_MODS_ADVANCED)
    } else if (input_id == TOOLKIT_MENU_INPUT_WEAPONS_AMMO) {
        int amount = toolkit_menu_parse_ammo_amount(line);
        if (amount > 0) {
            toolkit_menu_set_weapon_grant(toolkit_menu_selected_weapon_id(), amount);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: weapons ammo %d", amount);
            result = 1;
        }
    } else if (input_id >= TOOLKIT_MENU_INPUT_MOVE_SPEED &&
               input_id <= TOOLKIT_MENU_INPUT_FENCE_DAMAGE) {
        result = toolkit_menu_set_player_param_text(input_id - TOOLKIT_MENU_INPUT_MOVE_SPEED,
                                                    line);
#endif
    }
    toolkit_menu_epilog(context, out, result);
}

static int toolkit_menu_register_callbacks(void)
{
    if (toolkit_menu_callbacks_registered)
        return 1;
    static const struct {
        const char *name;
        GuestFn handler;
        uint32_t argument_count;
        int int_function;
    } callbacks[] = {
        { "IGI_RM_Action", toolkit_menu_script_action, 1u, 0 },
        { "IGI_RM_GetToggle", toolkit_menu_script_get_toggle, 1u, 1 },
        { "IGI_RM_SetToggle", toolkit_menu_script_set_toggle, 2u, 0 },
        { "IGI_RM_FillList", toolkit_menu_script_fill_list, 1u, 0 },
        { "IGI_RM_GetList", toolkit_menu_script_get_list, 1u, 1 },
        { "IGI_RM_SetList", toolkit_menu_script_set_list, 2u, 0 },
        { "IGI_RM_FocusInput", toolkit_menu_script_focus_input, 1u, 0 },
        { "IGI_RM_SubmitInput", toolkit_menu_script_submit_input, 1u, 0 },
    };
    for (size_t index = 0; index < sizeof(callbacks) / sizeof(callbacks[0]); index++) {
        uint32_t name_address = scratch_strdup_permanent(callbacks[index].name);
        uint32_t thunk = thunk_register(callbacks[index].handler, callbacks[index].name);
        if (!name_address || !thunk)
            return 0;
        const char *register_name = callbacks[index].int_function ? "Script_RegisterIntFunction"
                                                                 : "Script_RegisterFunction";
        uint32_t register_arguments[4] = { name_address, thunk, 0u,
                                           callbacks[index].argument_count };
        if (!src_symbol_address(register_name))
            return 0;
        toolkit_menu_call_symbol(register_name, 4, register_arguments);
    }
    toolkit_menu_callbacks_registered = 1;
    return 1;
}

/* ---- C menu construction ------------------------------------------------ */

static uint32_t toolkit_menu_expression_pool;
static uint32_t toolkit_menu_expression_used;
static uint32_t toolkit_menu_build_manager;
static uint32_t toolkit_menu_varstrings[64];
static int toolkit_menu_varstring_count;
static uint32_t toolkit_menu_input_value_node[TOOLKIT_MENU_INPUT_COUNT];
static uint32_t toolkit_menu_input_value_text[TOOLKIT_MENU_INPUT_COUNT];
static char toolkit_menu_input_value_shown[TOOLKIT_MENU_INPUT_COUNT][TOOLKIT_MENU_INPUT_VALUE_CHARS];
static uint32_t toolkit_menu_history_node[TOOLKIT_MENU_HISTORY_LINES];
static uint32_t toolkit_menu_history_label[TOOLKIT_MENU_HISTORY_LINES];
static char toolkit_menu_history_shown[TOOLKIT_MENU_HISTORY_LINES][TOOLKIT_CONSOLE_CHARS];

static void toolkit_menu_input_value_key(int input_id, char *key, size_t size)
{
    snprintf(key, size, "rm input value %d", input_id);
}

static uint32_t toolkit_menu_pool_alloc(uint32_t size)
{
    if (!toolkit_menu_expression_pool)
        toolkit_menu_expression_pool =
            scratch_alloc_permanent(TOOLKIT_MENU_EXPRESSION_POOL, 4);
    if (!toolkit_menu_expression_pool)
        return 0;
    size = (size + 3u) & ~3u;
    if (toolkit_menu_expression_used + size > TOOLKIT_MENU_EXPRESSION_POOL)
        return 0;
    uint32_t address = toolkit_menu_expression_pool + toolkit_menu_expression_used;
    toolkit_menu_expression_used += size;
    Guest_MemoryFill(address, size, 0);
    return address;
}

static uint32_t toolkit_menu_pool_string(const char *text)
{
    const char *value = text ? text : "";
    uint32_t length = (uint32_t)strlen(value) + 1u;
    uint32_t address = toolkit_menu_pool_alloc(length);
    if (address)
        Guest_MemoryWriteString(address, length, value);
    return address;
}

/* Expr objects for the script expression evaluator: byte 0 is the kind (1 int,
 * 2 string), byte 1 the operator class (0 = constant), the value/pointer at
 * +8 (src/script/Expr_EvalInt.c, Expr_EvalString.c). */
static uint32_t toolkit_menu_expression_int(int value)
{
    uint32_t expression = toolkit_menu_pool_alloc(TOOLKIT_MENU_EXPRESSION_BYTES);
    if (!expression)
        return 0;
    Guest_MemoryWriteU8(expression, 1u);
    Guest_MemoryWriteU32(expression + 8u, (uint32_t)value);
    return expression;
}

static uint32_t toolkit_menu_expression_string(const char *text)
{
    uint32_t expression = toolkit_menu_pool_alloc(TOOLKIT_MENU_EXPRESSION_BYTES);
    if (!expression)
        return 0;
    uint32_t pointer = toolkit_menu_pool_string(text);
    if (!pointer)
        return 0;
    Guest_MemoryWriteU8(expression, 2u);
    Guest_MemoryWriteU32(expression + 8u, pointer);
    return expression;
}

/* Parameter slots of the retail menu widgets.  The offsets come from each
 * widget's ParamTable (globalData_0057bbc4..0057bc10); values are written
 * directly into the task fields so no script expression has to resolve
 * strings through the resource manager. */
enum {
    TOOLKIT_MENU_PARAM_STRING32 = 0,
    TOOLKIT_MENU_PARAM_INT = 1,
    TOOLKIT_MENU_PARAM_INT16 = 2,
    TOOLKIT_MENU_PARAM_BOOL8 = 3,
    TOOLKIT_MENU_PARAM_VARSTRING = 4
};

static uint32_t toolkit_menu_param_table(const char *type_name)
{
    uint32_t table = 0u;
    if (strcmp(type_name, "MenuScreen") == 0)
        MenuScreen_GetParams(NULL, (void **)&table);
    else if (strcmp(type_name, "MenuFrame") == 0)
        MenuFrame_GetParams(NULL, (void **)&table);
    else if (strcmp(type_name, "MenuText") == 0)
        MenuText_GetParams(NULL, (void **)&table);
    else if (strcmp(type_name, "ToggleBox") == 0)
        ToggleBox_GetParams(NULL, (void **)&table);
    else if (strcmp(type_name, "ListBox") == 0)
        ListBox_GetParams(NULL, (void **)&table);
    else if (strcmp(type_name, "InputBox") == 0)
        InputBox_GetParams(NULL, (void **)&table);
    return table;
}

static int toolkit_menu_param_kinds(const char *type_name, int *kinds, int max)
{
    static const int screen_kinds[] = { 0, 1, 1, 1, 1, 4, 4, 4 };
    static const int frame_kinds[] = { 0, 1, 1, 1, 1, 1, 2, 2, 3 };
    static const int text_kinds[] = { 0, 0, 1, 4, 0 };
    static const int toggle_kinds[] = { 4, 4 };
    static const int list_kinds[] = { 0, 0, 1, 4, 4, 4, 4 };
    static const int input_kinds[] = { 1, 1, 4, 4, 4, 3 };
    const int *source = NULL;
    int count = 0;
    if (strcmp(type_name, "MenuScreen") == 0) {
        source = screen_kinds; count = 8;
    } else if (strcmp(type_name, "MenuFrame") == 0) {
        source = frame_kinds; count = 9;
    } else if (strcmp(type_name, "MenuText") == 0) {
        source = text_kinds; count = 5;
    } else if (strcmp(type_name, "ToggleBox") == 0) {
        source = toggle_kinds; count = 2;
    } else if (strcmp(type_name, "ListBox") == 0) {
        source = list_kinds; count = 7;
    } else if (strcmp(type_name, "InputBox") == 0) {
        source = input_kinds; count = 6;
    }
    if (!source || count > max)
        return 0;
    for (int index = 0; index < count; index++)
        kinds[index] = source[index];
    return count;
}

static uint32_t toolkit_menu_expression_guest_string(uint32_t expression)
{
    uint32_t value = 0u;
    if (!expression || !Guest_MemoryReadU32(expression + 8u, &value))
        return 0u;
    return value;
}

static uint32_t toolkit_menu_task_new(uint32_t parent, int task_id, const char *type_name,
                                      const char *debug_name, const uint32_t *parameters,
                                      int parameter_count)
{
    (void)debug_name;
    uint32_t name_address = toolkit_menu_pool_string(type_name);
    if (!name_address)
        return 0;
    uint16_t type = TaskType_Find((const char *)(uintptr_t)name_address);
    if (strcmp(type_name, "ListBox") == 0)
        toolkit_menu_list_box_type = type;
    else if (strcmp(type_name, "ToggleBox") == 0)
        toolkit_menu_toggle_box_type = type;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-menu: create %s type %u parent %08X id %d", type_name, type, parent,
                   task_id);
    if (!type)
        return 0;
    uint32_t head_arguments[3] = { parent, type, 0u };
    uint32_t task = toolkit_menu_call_symbol("Task_NewHead", 3, head_arguments);
    if (!task)
        return 0;
    if (task_id >= 0) {
        if (!Task_FindById(task_id))
            Level_SetTaskId(task_id, (void *)(uintptr_t)task);
        uint32_t mapped = igi_guest_addr(Task_FindById(task_id));
        if (mapped != task) {
            /* The level task id table is shared with the mission's own tasks.
             * A widget whose id was taken is unreachable and would be orphaned
             * by the next rebuild, so the build fails and the caller picks
             * fresh ids instead of leaking a new screen set every frame. */
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: id %d is held by another task (%08X, wanted %08X)",
                           task_id, mapped, task);
            toolkit_menu_delete_task(task);
            return 0;
        }
    }
    if (task && toolkit_menu_build_manager)
        Guest_MemoryWriteU32(task + TOOLKIT_MENU_TASK_MANAGER_OFFSET, toolkit_menu_build_manager);
    uint32_t table = toolkit_menu_param_table(type_name);
    int kinds[16];
    int kind_count = toolkit_menu_param_kinds(type_name, kinds, 16);
    uint32_t param_table_bytes[3];
    if (table && kind_count > 0 &&
        Guest_MemoryReadBytes(table, param_table_bytes, 12u)) {
        int entry_count = (int)param_table_bytes[0];
        uint32_t entries = param_table_bytes[2];
        for (int index = 0; index < parameter_count && index < kind_count && index < entry_count;
             index++) {
            uint32_t entry_offset = 0u;
            if (!entries ||
                !Guest_MemoryReadU32(entries + (uint32_t)index * 16u, &entry_offset))
                continue;
            uint32_t field = task + entry_offset;
            uint32_t expression = parameters[index];
            if (!expression || !Guest_MemoryRangeValid(expression, 12u))
                continue;
            uint32_t expression_value = 0u;
            if (!Guest_MemoryReadU32(expression + 8u, &expression_value))
                continue;
            switch (kinds[index]) {
            case TOOLKIT_MENU_PARAM_STRING32: {
                uint32_t text = toolkit_menu_expression_guest_string(expression);
                if (text)
                    Guest_MemoryCopyString(field, 32u, text);
                break;
            }
            case TOOLKIT_MENU_PARAM_INT:
                Guest_MemoryWriteU32(field, expression_value);
                break;
            case TOOLKIT_MENU_PARAM_INT16:
                Guest_MemoryWriteU16(field, (uint16_t)expression_value);
                break;
            case TOOLKIT_MENU_PARAM_BOOL8:
                Guest_MemoryWriteU8(field, (uint8_t)expression_value);
                break;
            case TOOLKIT_MENU_PARAM_VARSTRING: {
                uint32_t text = toolkit_menu_expression_guest_string(expression);
                char text_buffer[256];
                if (!text || !Guest_MemoryReadString(text, text_buffer, sizeof(text_buffer)))
                    break;
                uint32_t length = (uint32_t)strlen(text_buffer) + 1u;
                uint32_t mem_arguments[2] = { (uint32_t)length, 4u };
                uint32_t allocated = toolkit_menu_call_symbol("Mem_Alloc", 2, mem_arguments);
                if (!allocated)
                    break;
                Guest_MemoryWriteString(allocated, length, text_buffer);
                VarString_Init((void *)(uintptr_t)field);
                Guest_MemoryWriteU32(field, allocated);
                if (toolkit_menu_varstring_count < 64)
                    toolkit_menu_varstrings[toolkit_menu_varstring_count++] = field;
                break;
            }
            default:
                break;
            }
        }
    }
    /* ToggleBox and ListBox copy the manager pointer into their internal
     * windows while creating them, before the create handler receives the
     * bound manager; bind those windows here as well. */
    static const struct {
        const char *type;
        uint32_t child_offsets[2];
    } sub_windows[] = {
        { "ToggleBox", { 0x94u, 0x98u } },
        { "ListBox", { 0xd4u, 0xd8u } }
    };
    for (size_t index = 0; index < sizeof(sub_windows) / sizeof(sub_windows[0]); index++) {
        if (strcmp(type_name, sub_windows[index].type) != 0)
            continue;
        for (int child = 0; child < 2; child++) {
            uint32_t window = 0u;
            if (Guest_MemoryReadU32(task + sub_windows[index].child_offsets[child], &window) &&
                window)
                Guest_MemoryWriteU32(window + TOOLKIT_MENU_TASK_MANAGER_OFFSET,
                                     toolkit_menu_build_manager);
        }
    }
    return task;
}

static void toolkit_menu_task_changed(uint32_t task)
{
    if (!task)
        return;
    uint8_t changed_event = Param_GetChangedEvent();
    static uint32_t changed_flag;
    if (!changed_flag)
        changed_flag = scratch_alloc_permanent(1u, 1);
    if (changed_flag)
        Guest_MemoryWriteU8(changed_flag, 1u);
    Task_Broadcast((void *)(uintptr_t)task, changed_event,
                   changed_flag ? (void *)(uintptr_t)changed_flag : NULL);
}

/* The resource manager prefixes resolved strings (and the placeholder it
 * hands back for an unknown key) with "RM:"; the menu always shows the plain
 * label. */
static const char *toolkit_menu_visible_label(const char *label)
{
    if (label && strncmp(label, "RM:", 3) == 0)
        return label + 3;
    return label ? label : "";
}

static uint32_t toolkit_menu_build_text(uint32_t parent, const char *debug_name, const char *label,
                                        const char *click_script, const char *sound)
{
    uint32_t parameters[5] = {
        toolkit_menu_expression_string(toolkit_menu_visible_label(label)),
        toolkit_menu_expression_string(Guest_MenuFontName(0)),
        toolkit_menu_expression_int(2),
        toolkit_menu_expression_string(click_script),
        toolkit_menu_expression_string(sound)
    };
    for (int index = 0; index < 5; index++)
        if (!parameters[index])
            return 0;
    uint32_t text = toolkit_menu_task_new(parent, -1, "MenuText", debug_name, parameters, 5);
    if (text) {
        /* MenuText has no Changed handler to bind its On Click Script VarString
         * (MenuText_Create initialises it at +0x11C); bind it here so the click
         * expression is live and MenuText_LoadParameters' HasExpr test passes. */
        uint32_t bind_arguments[2] = { text + 0x11cu, text };
        toolkit_menu_call_symbol("VarString_Bind", 2, bind_arguments);
        toolkit_menu_task_changed(text);
        uint32_t frame_x = 0u, frame_y = 0u;
        Guest_MemoryReadU32(parent + 0x20u, &frame_x);
        Guest_MemoryReadU32(parent + 0x24u, &frame_y);
        Guest_MemoryWriteU32(text + 0x20u, frame_x + 12u);
        Guest_MemoryWriteU32(text + 0x24u, frame_y + 3u);
        /* The first pass runs the UpdateText handler that creates the Text
         * object; its size is only measured by the second pass. */
        uint32_t update_arguments[1] = { text };
        toolkit_menu_call_symbol("MenuText_UpdateText", 1, update_arguments);
        toolkit_menu_call_symbol("MenuText_UpdateText", 1, update_arguments);
    }
    return text;
}

static uint32_t toolkit_menu_build_frame(uint32_t parent, const char *debug_name, int x, int y,
                                         int width, int height, int line_up_mode, int selectable)
{
    uint32_t parameters[9] = {
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_int(x),
        toolkit_menu_expression_int(y),
        toolkit_menu_expression_int(width),
        toolkit_menu_expression_int(height),
        toolkit_menu_expression_int(line_up_mode),
        toolkit_menu_expression_int(4),
        toolkit_menu_expression_int(4),
        toolkit_menu_expression_int(selectable)
    };
    for (int index = 0; index < 9; index++)
        if (!parameters[index])
            return 0;
    uint32_t frame = toolkit_menu_task_new(parent, -1, "MenuFrame", debug_name, parameters, 9);
    if (frame)
        toolkit_menu_task_changed(frame);
    return frame;
}

static void toolkit_menu_place_widget(uint32_t widget, int x, int y)
{
    if (!widget || !Guest_MemoryRangeValid(widget + 0x20u, 8u))
        return;
    Guest_MemoryWriteU32(widget + 0x20u, (uint32_t)x);
    Guest_MemoryWriteU32(widget + 0x24u, (uint32_t)y);
}

static void toolkit_menu_row_key(const char *label, char *key, size_t size)
{
    size_t used = (size_t)snprintf(key, size, "reversed ");
    for (const char *cursor = label ? label : ""; *cursor && used + 1u < size; cursor++)
        key[used++] = (char)tolower((unsigned char)*cursor);
    if (used < size)
        key[used] = '\0';
}

int toolkit_menu_bind_script_field(uint32_t field, uint32_t task, const char *text)
{
    if (!field || !task || !Guest_MemoryRangeValid(task, 4u) ||
        !Guest_MemoryRangeValid(field, 0x50u) || field < task ||
        field - task > 0x1000u)
        return 0;
    VarString_Init((void *)(uintptr_t)field);
    if (text && *text) {
        uint32_t length = (uint32_t)strlen(text) + 1u;
        uint32_t memory_arguments[2] = { length, 4u };
        uint32_t allocated = toolkit_menu_call_symbol("Mem_Alloc", 2, memory_arguments);
        if (allocated) {
            Guest_MemoryWriteString(allocated, length, text);
            Guest_MemoryWriteU32(field, allocated);
        }
    }
    VarString_Bind((void *)(uintptr_t)field, (void *)(uintptr_t)task);
    return 1;
}

static int toolkit_menu_screen_index(int screen_id)
{
    if (screen_id == toolkit_menu_root_screen_id())
        return 0;
    if (screen_id == toolkit_menu_overlay_screen_id())
        return 1;
    if (screen_id == toolkit_menu_console_screen_id())
        return 2;
    if (screen_id == toolkit_menu_experimental_screen_id())
        return 3;
#if defined(IGI_MODS_ADVANCED)
    if (screen_id == toolkit_menu_weapons_screen_id())
        return 4;
    if (screen_id == toolkit_menu_player_screen_id())
        return 5;
#endif
    return -1;
}

static void toolkit_menu_hide_input_text(uint32_t input_box)
{
    uint32_t native_text = toolkit_menu_read_u32(input_box + 0x19cu);
    if (!native_text)
        return;
    uint32_t arguments[1] = { native_text };
    toolkit_menu_call_symbol("Text_Free", 1, arguments);
    Guest_MemoryWriteU32(input_box + 0x19cu, 0u);
}

static uint32_t toolkit_menu_build_row(uint32_t container, const ToolkitMenuScreen *screen,
                                       const ToolkitMenuRow *row, int row_index)
{
    int x = screen->frame_x;
    int y = screen->frame_y + TOOLKIT_MENU_TITLE_HEIGHT + row_index * TOOLKIT_MENU_ROW_PITCH;
    char script[192];
    char key[TOOLKIT_MENU_LABEL_CHARS + 16];
    toolkit_menu_row_key(row->label, key, sizeof(key));
    if (row->kind == TOOLKIT_MENU_ROW_ACTION)
        toolkit_menu_action_script(row->identifier, script, sizeof(script));
    else if (row->kind == TOOLKIT_MENU_ROW_TOGGLE)
        toolkit_menu_action_script(TOOLKIT_MENU_ACTION_TOGGLE_BASE + row->identifier, script,
                                   sizeof(script));
    else if (row->kind == TOOLKIT_MENU_ROW_INPUT)
        snprintf(script, sizeof(script), "IGI_RM_FocusInput(%d)", row->identifier);
    else
        script[0] = '\0';
    int selectable = row->kind == TOOLKIT_MENU_ROW_LABEL ? 0 : 1;
    uint32_t frame = toolkit_menu_build_frame(container, key, x, y, screen->frame_width,
                                             TOOLKIT_MENU_ROW_HEIGHT, 0, selectable);
    if (!frame)
        return 0;
    uint32_t label_task = toolkit_menu_build_text(frame, key, row->label, script, "");
    if (!label_task)
        return 0;
    int screen_slot = toolkit_menu_screen_index(screen->screen_id);
    if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS) {
        toolkit_menu_row_labels[screen_slot][row_index] = label_task;
        toolkit_menu_row_frames[screen_slot][row_index] = frame;
    }
    if (screen->screen_id == toolkit_menu_console_screen_id() &&
        row->kind == TOOLKIT_MENU_ROW_LABEL && row->identifier >= 0 &&
        row->identifier < TOOLKIT_MENU_HISTORY_LINES)
        toolkit_menu_history_label[row->identifier] = label_task;
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE) {
        char get_script[64];
        char set_script[96];
        snprintf(get_script, sizeof(get_script), "IGI_RM_GetToggle(%d)", row->identifier);
        snprintf(set_script, sizeof(set_script), "IGI_RM_SetToggle(%d,this.isOn)", row->identifier);
        uint32_t toggle_parameters[2] = { toolkit_menu_expression_string(get_script),
                                          toolkit_menu_expression_string(set_script) };
        uint32_t toggle = toolkit_menu_task_new(frame, row->widget_id, "ToggleBox", key,
                                                toggle_parameters, 2);
        toolkit_menu_task_changed(toggle);
        toolkit_menu_place_widget(toggle, screen->frame_x + screen->frame_width - 56, y + 5);
        if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
            toolkit_menu_row_widgets[screen_slot][row_index] = toggle;
    } else if (row->kind == TOOLKIT_MENU_ROW_LIST) {
        uint32_t list_parameters[7] = {
            toolkit_menu_expression_string("slide"),
            toolkit_menu_expression_string(Guest_MenuFontName(1)),
            toolkit_menu_expression_int(140),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string("")
        };
        uint32_t list_box = toolkit_menu_task_new(frame, row->widget_id, "ListBox", key,
                                                  list_parameters, 7);
        toolkit_menu_task_changed(list_box);
        toolkit_menu_place_widget(list_box, screen->frame_x + screen->frame_width - 170, y + 4);
        if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
            toolkit_menu_row_widgets[screen_slot][row_index] = list_box;
    } else if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
        char submit_script[96];
        snprintf(submit_script, sizeof(submit_script), "IGI_RM_SubmitInput(%d)",
                 row->identifier);
        uint32_t input_parameters[6] = {
            toolkit_menu_expression_int(200),
            toolkit_menu_expression_int(64),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(submit_script),
            toolkit_menu_expression_int(0)
        };
        uint32_t input_box = toolkit_menu_task_new(frame, row->widget_id, "InputBox", key,
                                                   input_parameters, 6);
        toolkit_menu_task_changed(input_box);
        toolkit_menu_hide_input_text(input_box);
        toolkit_menu_place_widget(input_box, screen->frame_x + 140, y + 3);
        if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
            toolkit_menu_row_widgets[screen_slot][row_index] = input_box;
        /* MenuWindow_Draw draws a parent's children in creation order, and the
         * InputBox paints its own box background; the mirror is created after
         * the InputBox so the live text and caret draw on top of the box. */
        uint32_t value_text = 0u;
        if (row->identifier >= 0 && row->identifier < TOOLKIT_MENU_INPUT_COUNT) {
            char value_key[32];
            toolkit_menu_input_value_key(row->identifier, value_key, sizeof(value_key));
            value_text = toolkit_menu_build_text(frame, "value", value_key, "", "");
            if (value_text) {
                toolkit_menu_place_widget(value_text, screen->frame_x + 142, y + 5);
                toolkit_menu_input_value_text[row->identifier] = value_text;
            }
        }
    } else if (row->kind == TOOLKIT_MENU_ROW_STRIP) {
        char down_script[64];
        char up_script[64];
        int down_action = row->identifier == TOOLKIT_MENU_STRIP_FPS
                              ? TOOLKIT_MENU_ACTION_FPS_DOWN
                              : row->identifier == TOOLKIT_MENU_STRIP_WEATHER
                                    ? TOOLKIT_MENU_ACTION_WEATHER_DOWN
                                    : row->identifier == TOOLKIT_MENU_STRIP_OVERLAY_MODE
                                          ? TOOLKIT_MENU_ACTION_OVERLAY_MODE_DOWN
                                          : TOOLKIT_MENU_ACTION_SLOW_DOWN;
        int up_action = row->identifier == TOOLKIT_MENU_STRIP_FPS
                            ? TOOLKIT_MENU_ACTION_FPS_UP
                            : row->identifier == TOOLKIT_MENU_STRIP_WEATHER
                                  ? TOOLKIT_MENU_ACTION_WEATHER_UP
                                  : row->identifier == TOOLKIT_MENU_STRIP_OVERLAY_MODE
                                        ? TOOLKIT_MENU_ACTION_OVERLAY_MODE_UP
                                        : TOOLKIT_MENU_ACTION_SLOW_UP;
        snprintf(down_script, sizeof(down_script), "IGI_RM_Action(%d)", down_action);
        snprintf(up_script, sizeof(up_script), "IGI_RM_Action(%d)", up_action);
        uint32_t down = toolkit_menu_build_text(frame, "strip down", "rm strip left",
                                                down_script, "");
        char value_key[32];
        snprintf(value_key, sizeof(value_key), "rm strip value %d", row->identifier);
        uint32_t value = toolkit_menu_build_text(frame, "strip value", value_key, "", "");
        uint32_t up = toolkit_menu_build_text(frame, "strip up", "rm strip right",
                                              up_script, "");
        if (down) {
            toolkit_menu_place_widget(down, screen->frame_x + screen->frame_width - 150,
                                      y + 3);
            if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
                toolkit_menu_strip_down[screen_slot][row_index] = down;
        }
        if (value) {
            toolkit_menu_place_widget(value, screen->frame_x + screen->frame_width - 122,
                                      y + 3);
            if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
                toolkit_menu_strip_value[screen_slot][row_index] = value;
        }
        if (up) {
            toolkit_menu_place_widget(up, screen->frame_x + screen->frame_width - 58, y + 3);
            if (screen_slot >= 0 && row_index < TOOLKIT_MENU_MAX_ROWS)
                toolkit_menu_strip_up[screen_slot][row_index] = up;
        }
    }
    return 1;
}

static int toolkit_menu_build_rows(uint32_t container, const ToolkitMenuScreen *screen)
{
    for (int index = screen->row_count - 1; index >= 0; index--)
        if (!toolkit_menu_build_row(container, screen, &screen->rows[index], index)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: row %d on screen %d could not be created", index,
                           screen->screen_id);
            return 0;
        }
    return 1;
}

static int toolkit_menu_pick_screen_ids(void);
static int toolkit_menu_pick_widget_ids(void);

static uint32_t toolkit_menu_build_screen(const ToolkitMenuScreen *screen)
{
    int x0 = screen->frame_x;
    int y0 = screen->frame_y;
    int width = screen->frame_width;
    int height = (screen->row_count + 1) * TOOLKIT_MENU_ROW_PITCH + TOOLKIT_MENU_TITLE_HEIGHT + 12;
    uint32_t parameters[8] = {
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_int(x0),
        toolkit_menu_expression_int(y0),
        toolkit_menu_expression_int(x0 + width),
        toolkit_menu_expression_int(y0 + height),
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_string("")
    };
    for (int index = 0; index < 8; index++)
        if (!parameters[index])
            return 0;
    uint32_t screen_task = toolkit_menu_task_new(toolkit_menu_build_manager,
                                                 screen->screen_id, "MenuScreen",
                                                 "reversed screen", parameters, 8);
    if (!screen_task)
        return 0;
    toolkit_menu_task_changed(screen_task);
    uint32_t container = toolkit_menu_build_frame(screen_task, "reversed container", x0, y0,
                                                  width, height, 0, 0);
    if (!container)
        return 0;
    int screen_slot = toolkit_menu_screen_index(screen->screen_id);
    if (screen_slot >= 0)
        toolkit_menu_screen_containers[screen_slot] = container;
    if (!toolkit_menu_build_rows(container, screen))
        return 0;
    uint32_t title = toolkit_menu_build_text(container, "reversed title", screen->title, "", "");
    if (!title)
        return 0;
    toolkit_menu_place_widget(title, x0 + 8, y0 + 4);
    if (screen_slot >= 0)
        toolkit_menu_screen_titles[screen_slot] = title;
    return screen_task;
}

static int toolkit_menu_pick_screen_ids(void)
{
    if (toolkit_menu_screen_ids_chosen)
        return 1;
    int chosen[TOOLKIT_MENU_SCREEN_SLOTS] = { 0 };
    /* The built-in pages sit on MIN..MIN+SLOTS-1 until they are remapped.  A
     * root id landing on one of those (e.g. the Save Game default)
     * would make F8 open that page instead of the Reversed Mods root; only the
     * root's own default MIN is safe to reuse. */
    const int default_block_end = TOOLKIT_MENU_SCREEN_ID_MIN + TOOLKIT_MENU_SCREEN_SLOTS;
    for (int id = TOOLKIT_MENU_SCREEN_ID_MIN; id <= TOOLKIT_MENU_SCREEN_ID_MAX && !chosen[0]; id++) {
        if (id != TOOLKIT_MENU_SCREEN_ID_MIN && id < default_block_end)
            continue;
        if (!Task_FindById(id))
            chosen[0] = id;
    }
    int filled = 1;
    for (int id = TOOLKIT_MENU_SCREEN_ID_MAX;
         id >= TOOLKIT_MENU_SCREEN_ID_MIN && filled < TOOLKIT_MENU_SCREEN_SLOTS; id--) {
        if (id < default_block_end || id == chosen[0] || Task_FindById(id))
            continue;
        chosen[filled++] = id;
    }
    if (chosen[0] && filled == TOOLKIT_MENU_SCREEN_SLOTS) {
        /* Detach the non-root pages from their default ids before assigning the
         * fresh ones, so a fresh id equal to a default cannot resolve to the
         * wrong screen. */
        toolkit_menu_set_experimental_screen_id(chosen[3]);
#if defined(IGI_MODS_ADVANCED)
        toolkit_menu_set_advanced_screen_ids(chosen[4], chosen[5]);
#endif
        toolkit_menu_set_screen_ids(chosen[0], chosen[1], chosen[2]);
#if defined(IGI_MODS_ADVANCED)
        toolkit_menu_set_advanced_screen_ids(chosen[4], chosen[5]);
#endif
        toolkit_menu_screen_ids_chosen = 1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-menu: screen ids root %d overlay %d console %d experimental %d",
                       chosen[0], chosen[1], chosen[2], chosen[3]);
        return 1;
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                   "toolkit-menu: no free screen id left in %d..%d", TOOLKIT_MENU_SCREEN_ID_MIN,
                   TOOLKIT_MENU_SCREEN_ID_MAX);
    return 0;
}

/* Screen ids are chosen from a free range, but widgets need their own free
 * ids too: a row id that collides with a retail task maps our script lookups
 * to that other task. */
static int toolkit_menu_pick_widget_ids(void)
{
    if (toolkit_menu_widget_ids_chosen)
        return 1;
    int next = TOOLKIT_MENU_WIDGET_ID_MIN;
    int screen_ids[TOOLKIT_MENU_SCREEN_SLOTS];
    toolkit_menu_page_ids(screen_ids);
    for (int screen_index = 0; screen_index < TOOLKIT_MENU_SCREEN_SLOTS; screen_index++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_ids[screen_index]);
        if (!screen)
            continue;
        for (int row_index = 0; row_index < screen->row_count; row_index++) {
            while (next <= TOOLKIT_MENU_WIDGET_ID_MAX && Task_FindById(next) != NULL)
                next++;
            if (next > TOOLKIT_MENU_WIDGET_ID_MAX) {
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-menu: no free widget id left");
                return 0;
            }
            screen->rows[row_index].widget_id = next++;
        }
    }
    toolkit_menu_widget_ids_chosen = 1;
    return 1;
}

static uint32_t toolkit_menu_register_string(uint32_t manager, const char *label)
{
    if (!manager || !label || !*label)
        return 0u;
    uint32_t mem_arguments[2] = { 0x88u, 4u };
    uint32_t node = toolkit_menu_call_symbol("Mem_Alloc", 2, mem_arguments);
    if (!node || !Guest_MemoryRangeValid(manager + 0x260u, 4u))
        return 0u;
    Guest_MemoryFill(node, 0x88u, 0u);
    uint32_t language_index = toolkit_menu_read_u32(manager + 0x27e4u);
    uint32_t language_arguments[1] = { language_index };
    uint32_t language_pointer = toolkit_menu_call_symbol("Config_GetLanguageName", 1,
                                                         language_arguments);
    char language_name[128];
    if (!language_pointer ||
        !Guest_MemoryReadString(language_pointer, language_name, sizeof(language_name)) ||
        !language_name[0])
        snprintf(language_name, sizeof(language_name), "menusystem/language");
    char resource_key[160];
    snprintf(resource_key, sizeof(resource_key), "LOCAL:%s/%s", language_name, label);
    uint32_t previous = toolkit_menu_read_u32(manager + 0x260u);
    Guest_MemoryWriteString(node, 0x40u, resource_key);
    Guest_MemoryWriteString(node + 0x40u, 0x44u, label);
    Guest_MemoryWriteU32(node + 0x84u, previous);
    Guest_MemoryWriteU32(manager + 0x260u, node);
    if (toolkit_menu_resource_node_count < 64)
        toolkit_menu_resource_nodes[toolkit_menu_resource_node_count++] = node;
    return node;
}

static void toolkit_menu_register_strings(uint32_t manager, const ToolkitMenuScreen *screen)
{
    if (!screen)
        return;
    toolkit_menu_register_string(manager, screen->title);
    for (int index = 0; index < screen->row_count; index++) {
        const ToolkitMenuRow *row = &screen->rows[index];
        if (screen->screen_id == toolkit_menu_console_screen_id() &&
            row->kind == TOOLKIT_MENU_ROW_LABEL && row->identifier >= 0 &&
            row->identifier < TOOLKIT_MENU_HISTORY_LINES)
            continue;
        toolkit_menu_register_string(manager, row->label);
    }
}

static void toolkit_menu_register_input_values(uint32_t manager)
{
    memset(toolkit_menu_input_value_node, 0, sizeof(toolkit_menu_input_value_node));
    memset(toolkit_menu_input_value_text, 0, sizeof(toolkit_menu_input_value_text));
    for (int input_id = 0; input_id < TOOLKIT_MENU_INPUT_COUNT; input_id++) {
        char key[32];
        toolkit_menu_input_value_key(input_id, key, sizeof(key));
        uint32_t node = toolkit_menu_register_string(manager, key);
        toolkit_menu_input_value_node[input_id] = node;
        if (node) {
            Guest_MemoryWriteString(node + 0x40u, 0x44u, "");
            toolkit_menu_input_value_shown[input_id][0] = '\0';
        }
    }
}

static void toolkit_menu_register_strip_values(uint32_t manager)
{
    memset(toolkit_menu_strip_node, 0, sizeof(toolkit_menu_strip_node));
    memset(toolkit_menu_strip_shown, 0, sizeof(toolkit_menu_strip_shown));
    uint32_t left = toolkit_menu_register_string(manager, "rm strip left");
    uint32_t right = toolkit_menu_register_string(manager, "rm strip right");
    if (left)
        Guest_MemoryWriteString(left + 0x40u, 0x44u, "<");
    if (right)
        Guest_MemoryWriteString(right + 0x40u, 0x44u, ">");
    for (int strip_id = 0; strip_id < TOOLKIT_MENU_STRIP_COUNT; strip_id++) {
        char key[32];
        snprintf(key, sizeof(key), "rm strip value %d", strip_id);
        uint32_t node = toolkit_menu_register_string(manager, key);
        toolkit_menu_strip_node[strip_id] = node;
        if (node)
            Guest_MemoryWriteString(node + 0x40u, 0x44u, "");
    }
}

static void toolkit_menu_register_console_history(uint32_t manager)
{
    memset(toolkit_menu_history_node, 0, sizeof(toolkit_menu_history_node));
    memset(toolkit_menu_history_label, 0, sizeof(toolkit_menu_history_label));
    memset(toolkit_menu_history_shown, 0, sizeof(toolkit_menu_history_shown));
    ToolkitMenuScreen *console = toolkit_menu_find_screen(toolkit_menu_console_screen_id());
    if (!console)
        return;
    for (int index = 0; index < console->row_count; index++) {
        const ToolkitMenuRow *row = &console->rows[index];
        if (row->kind != TOOLKIT_MENU_ROW_LABEL || row->identifier < 0 ||
            row->identifier >= TOOLKIT_MENU_HISTORY_LINES)
            continue;
        uint32_t node = toolkit_menu_register_string(manager, row->label);
        toolkit_menu_history_node[row->identifier] = node;
        if (node)
            Guest_MemoryWriteString(node + 0x40u, 0x44u, "");
    }
}

static int toolkit_menu_ensure_script(uint32_t manager)
{
    if (!manager)
        return 0;
    if (toolkit_menu_bound_manager && toolkit_menu_bound_manager != manager) {
        uint32_t stale_manager = toolkit_menu_bound_manager;
        toolkit_menu_cleanup_pending = 0;
        toolkit_menu_driving = 0;
        toolkit_menu_pause_owned = 0;
        toolkit_menu_cleanup(stale_manager);
        toolkit_menu_reset_ids();
    }
    if (!toolkit_menu_pick_screen_ids() || !toolkit_menu_pick_widget_ids())
        return 0;
    if (toolkit_menu_bound_manager == manager && toolkit_menu_script_ready) {
        int ids[3] = { toolkit_menu_root_screen_id(), toolkit_menu_overlay_screen_id(),
                       toolkit_menu_console_screen_id() };
        int alive = 1;
        for (int index = 0; index < 3; index++) {
            if (ids[index] && !toolkit_menu_owns_screen(manager, ids[index])) {
                alive = 0;
                break;
            }
        }
        if (alive)
            return 1;
        /* The new level's MenuManager reused the old manager's address while
         * the old screens were already freed: rebuild our pages for it. */
        toolkit_menu_cleanup(manager);
        toolkit_menu_reset_ids();
    }
    if (!toolkit_menu_register_callbacks())
        return 0;
    toolkit_menu_expression_used = 0;
    toolkit_menu_build_manager = manager;
    toolkit_menu_resource_node_count = 0;
    int screen_ids[TOOLKIT_MENU_SCREEN_SLOTS];
    toolkit_menu_page_ids(screen_ids);
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_ids[index]);
        if (screen)
            toolkit_menu_register_strings(manager, screen);
    }
    toolkit_menu_register_input_values(manager);
    toolkit_menu_register_strip_values(manager);
    toolkit_menu_register_console_history(manager);
    memset(toolkit_menu_row_labels, 0, sizeof(toolkit_menu_row_labels));
    memset(toolkit_menu_row_frames, 0, sizeof(toolkit_menu_row_frames));
    memset(toolkit_menu_strip_down, 0, sizeof(toolkit_menu_strip_down));
    memset(toolkit_menu_strip_up, 0, sizeof(toolkit_menu_strip_up));
    memset(toolkit_menu_strip_value, 0, sizeof(toolkit_menu_strip_value));
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++) {
        toolkit_menu_screen_tasks[index] = 0;
        int screen_id = screen_ids[index];
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
        if (!screen)
            continue;
        uint32_t built = toolkit_menu_build_screen(screen);
        if (!built) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: screen %d could not be built", screen_id);
            toolkit_menu_discard_build(manager);
            return 0;
        }
        toolkit_menu_screen_tasks[index] = built;
    }
    if (!toolkit_menu_owns_screen(manager, toolkit_menu_root_screen_id())) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-menu: screen task %d is not ours on manager %08X",
                       toolkit_menu_root_screen_id(), manager);
        toolkit_menu_discard_build(manager);
        return 0;
    }
    toolkit_menu_bound_manager = manager;
    toolkit_menu_script_ready = 1;
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_ids[index]);
        if (screen && toolkit_menu_has_list(screen->screen_id))
            toolkit_menu_refresh_lists(screen->screen_id, 1);
    }
    char seed[32];
    snprintf(seed, sizeof(seed), "%d", toolkit_menu_selected_weapon_amount());
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_WEAPON_AMMO, seed);
    snprintf(seed, sizeof(seed), "%g", toolkit_cheat_jump_value());
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_JUMP, seed);
    snprintf(seed, sizeof(seed), "%g", toolkit_cheat_speed_value());
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_SPEED, seed);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: menu screens built in the game MenuManager");
    return 1;
}

/* ---- page refresh and player tracking ------------------------------------ */

static void toolkit_menu_set_input_text(int screen_id, int input_id, const char *text)
{
    uint32_t task = toolkit_menu_input_task(screen_id, input_id);
    if (task && text)
        Guest_TaskNameWrite(task, text);
}

static int toolkit_menu_teleport_input_focused(void)
{
    uint32_t focused = toolkit_menu_read_u32(toolkit_menu_bound_manager + 0x38u);
    for (int input_id = TOOLKIT_MENU_INPUT_TELEPORT_X;
         input_id <= TOOLKIT_MENU_INPUT_TELEPORT_Z; input_id++) {
        uint32_t task = toolkit_menu_input_task(toolkit_menu_root_screen_id(), input_id);
        if (!task)
            continue;
        uint8_t editing = 0u;
        if (task == focused ||
            (Guest_MemoryReadU8(task + 0x195u, &editing) && editing != 0u))
            return 1;
    }
    return 0;
}

static void toolkit_menu_prefill_teleport_inputs(void)
{
    if (toolkit_menu_teleport_axis_entered())
        return;
    uint32_t player_index = 0u;
    uint32_t player = toolkit_menu_call_symbol("Game_GetPlayer", 1, &player_index);
    if (!player) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: teleport prefill has no player");
        return;
    }
    double x = 0.0, y = 0.0, z = 0.0;
    if (!Guest_HumanPosition(player, &x, &y, &z)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: teleport prefill cannot read player");
        return;
    }
    x *= TOOLKIT_POSITION_SCALE;
    y *= TOOLKIT_POSITION_SCALE;
    z *= TOOLKIT_POSITION_SCALE;
    char text[64];
    snprintf(text, sizeof(text), "%.3f", x);
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_TELEPORT_X, text);
    snprintf(text, sizeof(text), "%.3f", y);
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_TELEPORT_Y, text);
    snprintf(text, sizeof(text), "%.3f", z);
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_TELEPORT_Z, text);
    if (toolkit_menu_state_readout_pending) {
        toolkit_menu_state_readout_pending = 0;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-menu: restored position fields %.3f %.3f %.3f", x, y, z);
    }
}

static int toolkit_menu_player_current_weapon(void)
{
    uint32_t player_index = 0u;
    uint32_t player = toolkit_menu_call_symbol("Game_GetPlayer", 1, &player_index);
    if (!player)
        return 0;
    int32_t weapon_ids[3] = { 0, 0, 0 };
    int32_t loaded[3] = { 0, 0, 0 };
    if (Guest_HumanWeaponSlots(player, weapon_ids, loaded, 3) <= 0)
        return 0;
    if (weapon_ids[0] > 0)
        return (int)weapon_ids[0];
    for (int slot = 1; slot < 3; slot++)
        if (weapon_ids[slot] > 0)
            return (int)weapon_ids[slot];
    return 0;
}

void toolkit_menu_after_state_load(void)
{
    toolkit_menu_clear_teleport_state();
    toolkit_menu_prefill_screen = 0;
    toolkit_menu_player_weapon_sync_pending = 1;
    toolkit_menu_state_readout_pending = 1;
}

void toolkit_menu_refresh_teleport_inputs(void)
{
    for (int input_id = TOOLKIT_MENU_INPUT_TELEPORT_X;
         input_id <= TOOLKIT_MENU_INPUT_TELEPORT_Z; input_id++) {
        char text[64];
        if (toolkit_menu_input_text(toolkit_menu_root_screen_id(), input_id, text, sizeof(text)) &&
            text[0])
            toolkit_menu_set_teleport_axis_text(input_id - TOOLKIT_MENU_INPUT_TELEPORT_X, text);
    }
}

void toolkit_menu_refresh_weapon_ammo(void)
{
    char text[64];
    if (!toolkit_menu_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_WEAPON_AMMO,
                                 text, sizeof(text)) ||
        !text[0])
        return;
    int amount = toolkit_menu_parse_ammo_amount(text);
    if (amount > 0)
        toolkit_menu_set_weapon_grant(toolkit_menu_selected_weapon_id(), amount);
}

#if defined(IGI_MODS_ADVANCED)
/* Fill the Player Controls boxes from the live HumanPlayer parameters the
 * first time the page opens; once the owner typed a value the boxes hold the
 * owner's numbers, so re-opening never overwrites them. */
static void toolkit_menu_prefill_player_inputs(void)
{
    toolkit_menu_weapons_capture();
    for (int param = 0; param < TOOLKIT_WEAPONS_PARAM_COUNT; param++) {
        char text[32];
        snprintf(text, sizeof(text), "%.0f", toolkit_menu_weapons_player_display(param));
        toolkit_menu_set_input_text(toolkit_menu_player_screen_id(),
                                    TOOLKIT_MENU_INPUT_MOVE_SPEED + param, text);
    }
}
#endif


static void toolkit_menu_refresh_toggle_widgets(int screen_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return;
    for (int index = 0; index < screen->row_count; index++) {
        if (screen->rows[index].kind != TOOLKIT_MENU_ROW_TOGGLE)
            continue;
        uint32_t toggle = toolkit_menu_task_by_id(screen->rows[index].widget_id);
        if (!toggle || !Guest_MemoryRangeValid(toggle, 0x120u))
            continue;
        uint32_t manager = 0u;
        if (!Guest_MemoryReadU32(toggle + 0x44u, &manager) ||
            manager != toolkit_menu_bound_manager)
            continue;
        uint16_t task_type = (uint16_t)(toolkit_menu_read_u32(toggle + 0x1cu) & 0xffffu);
        if (!toolkit_menu_toggle_box_type || task_type != toolkit_menu_toggle_box_type)
            continue;
        uint32_t arguments[1] = { toggle };
        toolkit_menu_call_symbol("ToggleBox_Layout", 1, arguments);
    }
}

/* Delete one of our own tasks through the game's recovered Task_Delete entry
 * point.  Calling the catalog C implementation directly dereferences its
 * guest-memory child list as host pointers and faults as soon as the task has
 * children (CRASH on menu close/exit teardown). */
static void toolkit_menu_delete_task(uint32_t task)
{
    if (!task || !src_symbol_address("Task_Delete"))
        return;
    uint32_t arguments[1] = { task };
    toolkit_menu_call_symbol("Task_Delete", 1, arguments);
}

/* A failed build still owns the screens it created; the id table may not have
 * bound them (the id was taken), so the by-id check in toolkit_menu_cleanup
 * would leave them behind.  Delete them by the pointer this build created and
 * release the manager's registered string nodes with the same close path. */
static void toolkit_menu_discard_build(uint32_t manager)
{
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++) {
        uint32_t task = toolkit_menu_screen_tasks[index];
        if (task)
            toolkit_menu_delete_task(task);
        toolkit_menu_screen_tasks[index] = 0;
    }
    toolkit_menu_cleanup(manager);
    toolkit_menu_reset_ids();
}

static void toolkit_menu_cleanup(uint32_t manager)
{
    if (!manager)
        return;
    uint32_t live_manager = toolkit_menu_live_manager();
    int manager_live = live_manager && live_manager == manager;
    int screen_ids[TOOLKIT_MENU_SCREEN_SLOTS];
    toolkit_menu_page_ids(screen_ids);
    /* Delete our own screen tasks only after the manager is idle.  The old
     * copies kept their widget ids forever, so a reopen collided with the
     * stale tasks and a level change could draw a freed screen. */
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++) {
        uint32_t task = toolkit_menu_screen_tasks[index];
        if (!task)
            continue;
        if (manager_live && Guest_MemoryRangeValid(manager + 0x30u, 12u)) {
            uint32_t value = 0u;
            if (Guest_MemoryReadU32(manager + 0x30u, &value) && value == task)
                Guest_MemoryWriteU32(manager + 0x30u, 0u);
            if (Guest_MemoryReadU32(manager + 0x34u, &value) && value == task)
                Guest_MemoryWriteU32(manager + 0x34u, 0u);
            Guest_MemoryWriteU32(manager + 0x38u, 0u);
        }
        if (toolkit_menu_task_by_id(screen_ids[index]) == task)
            toolkit_menu_delete_task(task);
        toolkit_menu_screen_tasks[index] = 0;
    }
    memset(toolkit_menu_row_labels, 0, sizeof(toolkit_menu_row_labels));
    memset(toolkit_menu_row_frames, 0, sizeof(toolkit_menu_row_frames));
    memset(toolkit_menu_row_widgets, 0, sizeof(toolkit_menu_row_widgets));
    memset(toolkit_menu_strip_down, 0, sizeof(toolkit_menu_strip_down));
    memset(toolkit_menu_strip_up, 0, sizeof(toolkit_menu_strip_up));
    memset(toolkit_menu_strip_value, 0, sizeof(toolkit_menu_strip_value));
    memset(toolkit_menu_strip_node, 0, sizeof(toolkit_menu_strip_node));
    memset(toolkit_menu_strip_shown, 0, sizeof(toolkit_menu_strip_shown));
    memset(toolkit_menu_screen_containers, 0, sizeof(toolkit_menu_screen_containers));
    memset(toolkit_menu_screen_titles, 0, sizeof(toolkit_menu_screen_titles));
    memset(toolkit_menu_input_value_node, 0, sizeof(toolkit_menu_input_value_node));
    memset(toolkit_menu_input_value_text, 0, sizeof(toolkit_menu_input_value_text));
    if (manager_live && toolkit_menu_resource_node_count > 0 &&
        Guest_MemoryRangeValid(manager + 0x260u, 4u)) {
        uint32_t previous = 0;
        uint32_t node = toolkit_menu_read_u32(manager + 0x260u);
        while (node) {
            uint32_t next = toolkit_menu_read_u32(node + 0x84u);
            int tracked = 0;
            for (int index = 0; index < toolkit_menu_resource_node_count; index++)
                if (toolkit_menu_resource_nodes[index] == node)
                    tracked = 1;
            if (tracked) {
                if (previous)
                    Guest_MemoryWriteU32(previous + 0x84u, next);
                else
                    Guest_MemoryWriteU32(manager + 0x260u, next);
                Mem_Free((void *)(uintptr_t)node);
            } else {
                previous = node;
            }
            node = next;
        }
    }
    toolkit_menu_resource_node_count = 0;
    toolkit_menu_script_ready = 0;
    toolkit_menu_bound_manager = 0;
    toolkit_menu_last_screen = 0;
    toolkit_menu_prefill_screen = 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: menu screens freed");
}

void toolkit_menu_pointer_set(int32_t x, int32_t y)
{
    toolkit_menu_pointer_x = x;
    toolkit_menu_pointer_y = y;
}

void toolkit_menu_pointer_button_set(int down)
{
    if (down)
        toolkit_menu_pointer_click_pending = 1;
}

/* The game cursor only moves when its own input loop runs, which is paused
 * behind our page.  Feed the current platform pointer to the recovered
 * Cursor_WinProc the same way a WM_MOUSEMOVE does, so the hover and click
 * state MenuWindow_HitTest reads stays live while our page owns the frame. */
static void toolkit_menu_sync_pointer(uint32_t manager)
{
    (void)manager;
    uint32_t lparam = ((uint32_t)toolkit_menu_pointer_y << 16) |
                      ((uint32_t)toolkit_menu_pointer_x & 0xFFFFu);
    uint32_t arguments[4] = { 0u, 0x0200u, 0u, lparam };
    toolkit_menu_call_symbol("Cursor_WinProc", 4, arguments);
}

static int toolkit_menu_valid_list_box(uint32_t list_box)
{
    if (!list_box || !Guest_MemoryRangeValid(list_box, 0xc50u))
        return 0;
    uint32_t manager = 0u;
    if (!Guest_MemoryReadU32(list_box + 0x44u, &manager) || manager != toolkit_menu_bound_manager)
        return 0;
    uint16_t task_type = (uint16_t)(toolkit_menu_read_u32(list_box + 0x1cu) & 0xffffu);
    uint16_t window_type = MenuWindow_GetType();
    if (!task_type || !window_type || !TaskType_IsA(task_type, window_type))
        return 0;
    if (!toolkit_menu_list_box_type || task_type != toolkit_menu_list_box_type)
        return 0;
    uint32_t child_a = 0u, child_b = 0u;
    if (!Guest_MemoryReadU32(list_box + 0xd4u, &child_a) ||
        !Guest_MemoryReadU32(list_box + 0xd8u, &child_b) || !child_a || !child_b)
        return 0;
    return 1;
}

#define TOOLKIT_MENU_WEAPON_LIST_MAX 64
#define TOOLKIT_MENU_WEAPON_NAME_OFFSET 0x110u

static int toolkit_menu_weapon_list_loaded;

void toolkit_menu_resolve_weapon_list(void)
{
    if (!src_symbol_address("WeaponType_GetCount") ||
        !src_symbol_address("WeaponType_Get"))
        return;
    int count = (int)toolkit_menu_call_symbol("WeaponType_GetCount", 0, NULL);
    if (count <= 0)
        return;
    if (count > TOOLKIT_MENU_WEAPON_LIST_MAX)
        count = TOOLKIT_MENU_WEAPON_LIST_MAX;
    int ids[TOOLKIT_MENU_WEAPON_LIST_MAX];
    char names[TOOLKIT_MENU_WEAPON_LIST_MAX][TOOLKIT_MENU_LABEL_CHARS];
    const char *name_pointers[TOOLKIT_MENU_WEAPON_LIST_MAX];
    int resolved = 0;
    for (int index = 0; index < count; index++) {
        uint32_t argument = (uint32_t)index;
        uint32_t entry = toolkit_menu_call_symbol("WeaponType_Get", 1, &argument);
        if (!entry)
            continue;
        uint32_t id = 0u;
        if (!Guest_MemoryReadU32(entry, &id) || id == 0u)
            continue;
        names[resolved][0] = '\0';
        if (!Guest_MemoryReadString(entry + TOOLKIT_MENU_WEAPON_NAME_OFFSET, names[resolved],
                                    sizeof(names[resolved])) || !names[resolved][0])
            snprintf(names[resolved], sizeof(names[resolved]), "Weapon %u", id);
        ids[resolved] = (int)id;
        name_pointers[resolved] = names[resolved];
        resolved++;
    }
    if (resolved > 0) {
        toolkit_menu_set_weapon_list(ids, name_pointers, resolved);
        toolkit_menu_weapon_list_loaded = 1;
        if (!toolkit_menu_selected_weapon_id() || toolkit_menu_selected_weapon_id() == 1)
            toolkit_menu_set_weapon_grant(ids[0], toolkit_menu_selected_weapon_amount());
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-menu: weapon list resolved %d (%d %s, %d %s)", resolved, ids[0],
                       names[0], ids[resolved > 1 ? 1 : 0], names[resolved > 1 ? 1 : 0]);
    }
}

static void toolkit_menu_resolve_weapon_ids(void)
{
    if (!toolkit_menu_weapon_list_loaded)
        toolkit_menu_resolve_weapon_list();
}

static void toolkit_menu_refresh_lists(int screen_id, int include_static)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return;
    for (int index = 0; index < screen->row_count; index++) {
        if (screen->rows[index].kind != TOOLKIT_MENU_ROW_LIST)
            continue;
        if (!include_static && screen->rows[index].identifier == TOOLKIT_MENU_LIST_WEAPONS)
            continue;
        if (screen->rows[index].identifier == TOOLKIT_MENU_LIST_WEAPONS)
            toolkit_menu_resolve_weapon_ids();
        uint32_t list_box = toolkit_menu_task_by_id(screen->rows[index].widget_id);
        if (!toolkit_menu_valid_list_box(list_box))
            continue;
        Guest_ListBoxTarget(list_box);
        ListBox_Clear((ListBox *)(uintptr_t)list_box);
        toolkit_menu_fill_list(screen->rows[index].identifier, toolkit_menu_add_list_item, NULL);
        Guest_ListBoxTarget(0u);
    }
}

static void toolkit_menu_sync_weapon_choice(int screen_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return;
    for (int index = 0; index < screen->row_count; index++) {
        if (screen->rows[index].kind != TOOLKIT_MENU_ROW_LIST ||
            screen->rows[index].identifier != TOOLKIT_MENU_LIST_WEAPONS)
            continue;
        uint32_t list_box = toolkit_menu_task_by_id(screen->rows[index].widget_id);
        if (!toolkit_menu_valid_list_box(list_box))
            return;
        if (toolkit_menu_player_weapon_sync_pending) {
            int current = toolkit_menu_player_current_weapon();
            uint32_t count = 0u;
            if (current > 0 && Guest_MemoryReadU32(list_box + 0xbe0u, &count) && count > 0u &&
                count <= 64u) {
                for (uint32_t item = 0u; item < count; item++) {
                    uint32_t item_id = 0u;
                    if (!Guest_MemoryReadU32(list_box + 0xe0u + item * 0x2cu, &item_id))
                        break;
                    if ((int)item_id != current)
                        continue;
                    Guest_MemoryWriteU32(list_box + 0xbe4u, item);
                    Guest_MemoryWriteU32(list_box + 0xbe8u, item_id);
                    toolkit_menu_set_weapon_grant(current, toolkit_menu_selected_weapon_amount());
                    toolkit_menu_task_changed(list_box);
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                                   "toolkit-menu: weapon list matched player weapon %d (index %u)",
                                   current, item);
                    toolkit_menu_player_weapon_sync_pending = 0;
                    break;
                }
            }
        }
        uint32_t selected = 0u;
        if (!Guest_MemoryReadU32(list_box + 0xbe8u, &selected) || selected == 0u)
            return;
        if ((int)selected != toolkit_menu_selected_weapon_id()) {
            toolkit_menu_set_weapon_grant((int)selected, toolkit_menu_selected_weapon_amount());
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: weapon selected %u", selected);
        }
        return;
    }
}

static int toolkit_menu_has_list(int screen_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return 0;
    for (int index = 0; index < screen->row_count; index++)
        if (screen->rows[index].kind == TOOLKIT_MENU_ROW_LIST)
            return 1;
    return 0;
}

static void toolkit_menu_request_page(int screen_id)
{
    toolkit_menu_pending_screen = screen_id;
}

static void toolkit_menu_request_leave(void)
{
    toolkit_menu_pending_close = 1;
}

void toolkit_menu_init(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_set_request_handler(toolkit_menu_request_page);
    toolkit_menu_set_leave_handler(toolkit_menu_request_leave);
    toolkit_menu_set_fps_handler(toolkit_menu_apply_fps_limit);
    toolkit_menu_set_reset_handler(toolkit_menu_reset_live_fields);
    toolkit_menu_script_ready = 0;
    toolkit_menu_callbacks_registered = 0;
    toolkit_menu_bound_manager = 0;
    toolkit_menu_pending_screen = 0;
    toolkit_menu_pending_close = 0;
    toolkit_menu_refresh_widget = 0;
    toolkit_menu_last_screen = 0;
    toolkit_menu_driving = 0;
    toolkit_menu_drive_at = 0;
    toolkit_menu_pause_owned = 0;
    toolkit_menu_prefill_screen = 0;
    toolkit_menu_pointer_x = 0;
    toolkit_menu_pointer_y = 0;
    toolkit_menu_resource_node_count = 0;
    toolkit_menu_cleanup_pending = 0;
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++)
        toolkit_menu_screen_tasks[index] = 0;
}

uint8_t toolkit_menu_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_menu_key, "F8");
}

static int toolkit_menu_focused_row(int screen_id)
{
    uint32_t manager = toolkit_menu_bound_manager;
    uint32_t focused = manager ? toolkit_menu_read_u32(manager + 0x38u) : 0u;
    int slot = toolkit_menu_screen_index(screen_id);
    ToolkitMenuScreen *page = toolkit_menu_find_screen(screen_id);
    if (slot < 0 || !page || !focused)
        return -1;
    for (int index = 0; index < page->row_count && index < TOOLKIT_MENU_MAX_ROWS; index++) {
        if (focused == toolkit_menu_row_labels[slot][index] ||
            focused == toolkit_menu_row_frames[slot][index] ||
            focused == toolkit_menu_row_widgets[slot][index])
            return index;
    }
    return -1;
}

static int toolkit_menu_input_editing(int screen_id)
{
    ToolkitMenuScreen *page = toolkit_menu_find_screen(screen_id);
    if (!page)
        return 0;
    for (int index = 0; index < page->row_count; index++) {
        if (page->rows[index].kind != TOOLKIT_MENU_ROW_INPUT)
            continue;
        uint32_t input = toolkit_menu_task_by_id(page->rows[index].widget_id);
        uint8_t editing = 0u;
        if (input && Guest_MemoryReadU8(input + 0x195u, &editing) && editing != 0u)
            return 1;
    }
    return 0;
}

int toolkit_menu_handle_key(uint8_t dik, int down)
{
    if (!down || !toolkit_enabled())
        return 0;
    int active = toolkit_menu_active_screen();
    int ours = toolkit_menu_is_our_screen(active);
    if (dik == 0x01u && ours) {
        toolkit_menu_pending_close = 1;
        return 1;
    }
    if (dik == 0x1Cu && active == toolkit_menu_console_screen_id()) {
        toolkit_menu_submit_console_input();
        return 1;
    }
    if (active == toolkit_menu_console_screen_id() && (dik == 0xC8u || dik == 0xD0u)) {
        toolkit_menu_console_history_key(dik == 0xC8u ? -1 : 1);
        return 1;
    }
    if (ours && dik == 0x1Cu && !toolkit_menu_input_editing(active)) {
        int row_index = toolkit_menu_focused_row(active);
        ToolkitMenuScreen *page = toolkit_menu_find_screen(active);
        if (row_index >= 0 && page) {
            ToolkitMenuRow *row = &page->rows[row_index];
            if (row->kind == TOOLKIT_MENU_ROW_ACTION) {
                toolkit_menu_run_action(row->identifier);
                return 1;
            }
            if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
                toolkit_menu_focus_input(active, row->identifier);
                return 1;
            }
            if (row->kind == TOOLKIT_MENU_ROW_TOGGLE) {
                toolkit_menu_set_toggle(row->identifier,
                                        !toolkit_menu_toggle_value(row->identifier));
                return 1;
            }
        }
    }
    if (ours && dik == 0x39u && !toolkit_menu_input_editing(active)) {
        int row_index = toolkit_menu_focused_row(active);
        ToolkitMenuScreen *page = toolkit_menu_find_screen(active);
        if (row_index >= 0 && page && page->rows[row_index].kind == TOOLKIT_MENU_ROW_TOGGLE) {
            int toggle_id = page->rows[row_index].identifier;
            toolkit_menu_set_toggle(toggle_id, !toolkit_menu_toggle_value(toggle_id));
            return 1;
        }
    }
    if (ours && (dik == 0xCBu || dik == 0xCDu) && !toolkit_menu_input_editing(active)) {
        int row_index = toolkit_menu_focused_row(active);
        ToolkitMenuScreen *page = toolkit_menu_find_screen(active);
        if (row_index >= 0 && page && page->rows[row_index].kind == TOOLKIT_MENU_ROW_STRIP) {
            if (page->rows[row_index].identifier == TOOLKIT_MENU_STRIP_FPS)
                toolkit_menu_step_fps(dik == 0xCBu ? -1 : 1);
            else if (page->rows[row_index].identifier == TOOLKIT_MENU_STRIP_WEATHER)
                toolkit_menu_step_weather(dik == 0xCBu ? -1 : 1);
            else if (page->rows[row_index].identifier == TOOLKIT_MENU_STRIP_OVERLAY_MODE)
                toolkit_menu_step_overlay_mode(dik == 0xCBu ? -1 : 1);
            else
                toolkit_menu_step_slow_motion(dik == 0xCBu ? -TOOLKIT_MENU_SLOW_STEP
                                                           : TOOLKIT_MENU_SLOW_STEP);
            return 1;
        }
    }
    if (ours && (dik == 0xCBu || dik == 0xCDu) && !toolkit_menu_input_editing(active)) {
        int row_index = toolkit_menu_focused_row(active);
        ToolkitMenuScreen *page = toolkit_menu_find_screen(active);
        if (row_index >= 0 && page && page->rows[row_index].kind == TOOLKIT_MENU_ROW_INPUT &&
            (page->rows[row_index].identifier == TOOLKIT_MENU_INPUT_JUMP ||
             page->rows[row_index].identifier == TOOLKIT_MENU_INPUT_SPEED)) {
            toolkit_menu_step_mod_value(page->rows[row_index].identifier,
                                        dik == 0xCBu ? -1 : 1);
            return 1;
        }
    }
    if (ours && (dik == 0xCBu || dik == 0xCDu)) {
        uint32_t manager = toolkit_menu_bound_manager;
        uint32_t focused = manager ? toolkit_menu_read_u32(manager + 0x38u) : 0u;
        int slot = toolkit_menu_screen_index(active);
        ToolkitMenuScreen *page = toolkit_menu_find_screen(active);
        if (slot >= 0 && page && focused) {
            for (int index = 0; index < page->row_count; index++) {
                if (page->rows[index].kind != TOOLKIT_MENU_ROW_TOGGLE)
                    continue;
                if (focused != toolkit_menu_row_labels[slot][index] &&
                    focused != toolkit_menu_row_frames[slot][index])
                    continue;
                int toggle_id = page->rows[index].identifier;
                int value = !toolkit_menu_toggle_value(toggle_id);
                toolkit_menu_set_toggle(toggle_id, value);
                return 1;
            }
        }
    }
    if (ours) {
        int menu_key = 0;
        if (dik == 0xD0u)
            menu_key = 0xfffffffc;
        else if (dik == 0xC8u)
            menu_key = 0xfffffffd;
        else if (dik == 0xCDu)
            menu_key = 0xfffffffe;
        else if (dik == 0xCBu)
            menu_key = 0xffffffff;
        else if (dik == 0x0Eu)
            menu_key = 0xfffffffb;
        else if (dik == 0xD3u)
            menu_key = 0xfffffffa;
        else if (dik == 0x1Cu)
            menu_key = 0xfffffff9;
        if (menu_key) {
            uint32_t key_argument = (uint32_t)menu_key;
            toolkit_menu_call_symbol("Keys_Push", 1, &key_argument);
            return 1;
        }
    }
    if (toolkit_menu_key_dik() && dik == toolkit_menu_key_dik()) {
        if (ours)
            toolkit_menu_pending_close = 1;
        else
            toolkit_menu_pending_screen = toolkit_menu_root_screen_id();
        return 1;
    }
    if (dik == 0x29 && toolkit_console_enabled()) {
        if (active == toolkit_menu_console_screen_id())
            toolkit_menu_pending_close = 1;
        else
            toolkit_menu_pending_screen = toolkit_menu_console_screen_id();
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-menu: console key %s screen %d (Console)",
                       active == toolkit_menu_console_screen_id() ? "closes" : "opens",
                       toolkit_menu_console_screen_id());
        return 1;
    }
    if (toolkit_enabled() && dik == toolkit_overlay_key_dik()) {
        if (!ours || active != toolkit_menu_overlay_screen_id())
            toolkit_menu_pending_screen = toolkit_menu_overlay_screen_id();
        return 1;
    }
    if (toolkit_console_enabled() && dik == toolkit_console_key_dik()) {
        if (!ours)
            toolkit_menu_pending_screen = toolkit_menu_console_screen_id();
        return 1;
    }
    return 0;
}

int toolkit_menu_key(uint8_t dik, int down)
{
    return toolkit_menu_handle_key(dik, down);
}

static void toolkit_menu_apply_fps_limit(int fps)
{
    if (!src_symbol_address("FramesSet"))
        return;
    uint32_t value = (uint32_t)(fps > 0 ? fps : TOOLKIT_MENU_FPS_DEFAULT);
    toolkit_menu_call_symbol("FramesSet", 1, &value);
}

static void toolkit_menu_reset_live_fields(void)
{
    for (int input_id = TOOLKIT_MENU_INPUT_TELEPORT_X;
         input_id <= TOOLKIT_MENU_INPUT_TELEPORT_Z; input_id++)
        toolkit_menu_input_clear(toolkit_menu_root_screen_id(), input_id);
    toolkit_menu_set_input_text(toolkit_menu_root_screen_id(), TOOLKIT_MENU_INPUT_WEAPON_AMMO, "100");
}

static void toolkit_menu_update_frame_rate(void)
{
    int fps = Flow_GetFps();
    if (fps >= 0 && fps < 500)
        toolkit_menu_set_frame_rate((double)fps);
}

/* The game keeps running behind our pages unless we set its own pause flag;
 * match the retail pause menu while a Reversed Mods page is on screen. */
static int toolkit_menu_game_paused(void)
{
    return toolkit_menu_call_symbol("Game_IsPaused", 0, NULL) != 0u;
}

static void toolkit_menu_set_game_paused(int paused)
{
    if (paused) {
        if (!toolkit_menu_game_paused()) {
            uint32_t paused_word = 1u;
            toolkit_menu_call_symbol("Game_SetPaused", 1, &paused_word);
            toolkit_menu_pause_owned = 1;
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: game paused");
        }
    } else if (toolkit_menu_pause_owned) {
        if (toolkit_menu_game_paused()) {
            uint32_t paused_word = 0u;
            toolkit_menu_call_symbol("Game_SetPaused", 1, &paused_word);
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: game resumed");
        }
        toolkit_menu_pause_owned = 0;
    }
}

static void toolkit_menu_sync_input_value(int screen_id, int input_id)
{
    if (input_id < 0 || input_id >= TOOLKIT_MENU_INPUT_COUNT)
        return;
    uint32_t input = toolkit_menu_input_task(screen_id, input_id);
    uint32_t node = toolkit_menu_input_value_node[input_id];
    uint32_t label = toolkit_menu_input_value_text[input_id];
    if (!input || !node || !label)
        return;
    uint32_t input_x = toolkit_menu_read_u32(input + 0x20u);
    uint32_t input_y = toolkit_menu_read_u32(input + 0x24u);
    Guest_MemoryWriteU32(label + 0x20u, input_x + 2u);
    Guest_MemoryWriteU32(label + 0x24u, input_y + 2u);
    char value[64];
    value[0] = '\0';
    Guest_TaskNameRead(input, value, sizeof(value));
    uint8_t editing = 0u;
    Guest_MemoryReadU8(input + 0x195u, &editing);
    char display[TOOLKIT_MENU_INPUT_VALUE_CHARS];
    int blink = editing != 0u && ((win32_tick_count() / 500u) & 1u) == 0u;
    snprintf(display, sizeof(display), "%s%s", value, blink ? "|" : "");
    if (strcmp(display, toolkit_menu_input_value_shown[input_id]) == 0)
        return;
    snprintf(toolkit_menu_input_value_shown[input_id],
             sizeof(toolkit_menu_input_value_shown[input_id]), "%s", display);
    Guest_MemoryWriteString(node + 0x40u, 0x44u, display);
    toolkit_menu_task_changed(label);
}

/* Jump/Speed InputBoxes show the literal value in effect; the box is left
 * alone while the player is typing into it. */
static void toolkit_menu_sync_mod_value_inputs(int screen_id)
{
    static const int ids[2] = { TOOLKIT_MENU_INPUT_JUMP, TOOLKIT_MENU_INPUT_SPEED };
    for (int index = 0; index < 2; index++) {
        int input_id = ids[index];
        uint32_t input = toolkit_menu_input_task(screen_id, input_id);
        if (!input)
            continue;
        uint8_t editing = 0u;
        if (Guest_MemoryReadU8(input + 0x195u, &editing) && editing != 0u)
            continue;
        char current[64];
        current[0] = '\0';
        Guest_TaskNameRead(input, current, sizeof(current));
        char display[64];
        double value = input_id == TOOLKIT_MENU_INPUT_JUMP ? toolkit_cheat_jump_value()
                                                           : toolkit_cheat_speed_value();
        snprintf(display, sizeof(display), "%g", value);
        if (strcmp(current, display) != 0)
            toolkit_menu_set_input_text(screen_id, input_id, display);
    }
}

static void toolkit_menu_sync_strip_value(int screen_id, int strip_id)
{
    if (strip_id < 0 || strip_id >= TOOLKIT_MENU_STRIP_COUNT)
        return;
    int slot = toolkit_menu_screen_index(screen_id);
    ToolkitMenuScreen *page = toolkit_menu_find_screen(screen_id);
    if (slot < 0 || !page)
        return;
    uint32_t label = 0u;
    for (int index = 0; index < page->row_count && index < TOOLKIT_MENU_MAX_ROWS; index++) {
        if (page->rows[index].kind == TOOLKIT_MENU_ROW_STRIP &&
            page->rows[index].identifier == strip_id) {
            label = toolkit_menu_strip_value[slot][index];
            break;
        }
    }
    uint32_t node = toolkit_menu_strip_node[strip_id];
    if (!node || !label)
        return;
    char display[TOOLKIT_MENU_STRIP_VALUE_CHARS];
    if (strip_id == TOOLKIT_MENU_STRIP_FPS)
        snprintf(display, sizeof(display), "%d", toolkit_menu_fps_limit());
    else if (strip_id == TOOLKIT_MENU_STRIP_WEATHER)
        snprintf(display, sizeof(display), "%s",
                 toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_RAIN
                     ? "Rain"
                     : toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_SNOW ? "Snow" : "Off");
    else if (strip_id == TOOLKIT_MENU_STRIP_OVERLAY_MODE)
        snprintf(display, sizeof(display), "%s",
                 toolkit_menu_overlay_mode() ? "Status" : "Dialogue");
    else
        snprintf(display, sizeof(display), "%d%%", toolkit_cheat_slow_percent());
    if (strcmp(display, toolkit_menu_strip_shown[strip_id]) == 0)
        return;
    snprintf(toolkit_menu_strip_shown[strip_id], sizeof(toolkit_menu_strip_shown[strip_id]),
             "%s", display);
    Guest_MemoryWriteString(node + 0x40u, 0x44u, display);
    toolkit_menu_task_changed(label);
}

static void toolkit_menu_update_console_history(void)
{
    char lines[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS];
    int count = toolkit_console_history_lines(lines, TOOLKIT_MENU_HISTORY_LINES);
    int first = count > TOOLKIT_MENU_HISTORY_LINES ? count - TOOLKIT_MENU_HISTORY_LINES : 0;
    int visible = count - first;
    for (int line = 0; line < TOOLKIT_MENU_HISTORY_LINES; line++) {
        const char *text = line < visible ? lines[first + line] : "";
        uint32_t node = toolkit_menu_history_node[line];
        uint32_t label = toolkit_menu_history_label[line];
        if (!node || !label)
            continue;
        if (strcmp(toolkit_menu_history_shown[line], text) == 0)
            continue;
        snprintf(toolkit_menu_history_shown[line], sizeof(toolkit_menu_history_shown[line]),
                 "%s", text);
        Guest_MemoryWriteString(node + 0x40u, 0x44u, text);
        toolkit_menu_task_changed(label);
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: console frame %d \"%s\"", line,
                       text);
    }
}

/* The recovered ArrangeWindow pass repositions menu children around the
 * screen centre.  Once our page is open, put every widget back on the row grid
 * so the labels, toggles, list boxes and inputs line up. */
static void toolkit_menu_apply_layout(int screen_id)
{
    int slot = toolkit_menu_screen_index(screen_id);
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (slot < 0 || !screen)
        return;
    uint32_t container = toolkit_menu_screen_containers[slot];
    if (container) {
        uint32_t height = (uint32_t)((screen->row_count + 1) * TOOLKIT_MENU_ROW_PITCH +
                                     TOOLKIT_MENU_TITLE_HEIGHT + 12);
        toolkit_menu_place_widget(container, screen->frame_x, screen->frame_y);
        Guest_MemoryWriteU32(container + 0x28u, (uint32_t)screen->frame_width);
        Guest_MemoryWriteU32(container + 0x2cu, height);
    }
    uint32_t title = toolkit_menu_screen_titles[slot];
    if (title)
        toolkit_menu_place_widget(title, screen->frame_x + 8, screen->frame_y + 4);
    for (int index = 0; index < screen->row_count && index < TOOLKIT_MENU_MAX_ROWS; index++) {
        int row_y = screen->frame_y + TOOLKIT_MENU_TITLE_HEIGHT + index * TOOLKIT_MENU_ROW_PITCH;
        uint32_t frame = toolkit_menu_row_frames[slot][index];
        if (frame) {
            toolkit_menu_place_widget(frame, screen->frame_x, row_y);
            Guest_MemoryWriteU32(frame + 0x28u, (uint32_t)screen->frame_width);
            Guest_MemoryWriteU32(frame + 0x2cu, (uint32_t)TOOLKIT_MENU_ROW_HEIGHT);
        }
        uint32_t label = toolkit_menu_row_labels[slot][index];
        if (label)
            toolkit_menu_place_widget(label, screen->frame_x + 12, row_y + 3);
        uint32_t widget = toolkit_menu_row_widgets[slot][index];
        if (widget) {
            if (screen->rows[index].kind == TOOLKIT_MENU_ROW_TOGGLE)
                toolkit_menu_place_widget(widget, screen->frame_x + screen->frame_width - 56,
                                          row_y + 5);
            else if (screen->rows[index].kind == TOOLKIT_MENU_ROW_LIST)
                toolkit_menu_place_widget(widget, screen->frame_x + screen->frame_width - 170,
                                          row_y + 4);
            else if (screen->rows[index].kind == TOOLKIT_MENU_ROW_INPUT)
                toolkit_menu_place_widget(widget, screen->frame_x + 140, row_y + 3);
        }
        if (screen->rows[index].kind == TOOLKIT_MENU_ROW_STRIP) {
            uint32_t down = toolkit_menu_strip_down[slot][index];
            uint32_t value = toolkit_menu_strip_value[slot][index];
            uint32_t up = toolkit_menu_strip_up[slot][index];
            if (down)
                toolkit_menu_place_widget(down, screen->frame_x + screen->frame_width - 150,
                                          row_y + 3);
            if (value)
                toolkit_menu_place_widget(value, screen->frame_x + screen->frame_width - 122,
                                          row_y + 3);
            if (up)
                toolkit_menu_place_widget(up, screen->frame_x + screen->frame_width - 58,
                                          row_y + 3);
        }
    }
}

/* Draw the Reversed Mods Debug Overlay as ONE persistent multi-line message
 * through the game's own StatusMessage HUD.
 *
 * A StatusMessage screen entry draws three text lines.  The overlay supports
 * two styles, both anchored at the HUD's top-left status position: Status (the
 * boxed message with the ANYA.spr portrait) and Dialogue (the white dialogue
 * font with no box).  It creates its StatusMessage task once, then fills those
 * three entry text lines in place whenever the live figures change; nothing is
 * deleted or recreated while the overlay is on, so the message stays on screen
 * until the toggle turns off or the level ends. */
#define TOOLKIT_OVERLAY_TEXT_CHARS 256u
#define TOOLKIT_OVERLAY_ENTRY_COUNT 0x18
#define TOOLKIT_OVERLAY_ENTRY_STRIDE 0x102cu
#define TOOLKIT_OVERLAY_ENTRY_LINES 3
#define TOOLKIT_OVERLAY_ENTRY_BUFFER_CHARS 0x1000u
#define TOOLKIT_OVERLAY_REFRESH_MS 200u
#define TOOLKIT_OVERLAY_LIFETIME_BITS 0x47C35000u         /* 100000.0f seconds: lifetime timer never fires */
#define TOOLKIT_OVERLAY_BOX_HEIGHT_SCALE_BITS 0x3f800000u /* 1.0f: stock one-line box height */

static uint32_t toolkit_overlay_task;
static uint32_t toolkit_overlay_dialogue_texts[TOOLKIT_OVERLAY_ENTRY_LINES];
static int toolkit_overlay_entry = -1;
static int toolkit_overlay_style = -1;
static uint32_t toolkit_overlay_owner;
static uint32_t toolkit_overlay_refreshed_at;
static int toolkit_overlay_shown;
static int toolkit_overlay_draw_pending;

/* The Dialogue style owns three white font4 Text objects outside the status
 * entry, so its lines are freed with the overlay task. */
static void toolkit_overlay_free_dialogue(void)
{
    uint32_t text_free = src_symbol_address("Text_Free");
    Ctx *context = rt_current_ctx();
    for (int index = 0; index < (int)TOOLKIT_OVERLAY_ENTRY_LINES; index++) {
        uint32_t text = toolkit_overlay_dialogue_texts[index];
        toolkit_overlay_dialogue_texts[index] = 0u;
        if (text && text_free && context && Guest_MemoryAvailable()) {
            uint32_t free_arguments[1] = { text };
            guest_call(context, text_free, 1, free_arguments);
        }
    }
}

static void toolkit_overlay_reset(void)
{
    toolkit_overlay_free_dialogue();
    toolkit_overlay_task = 0u;
    toolkit_overlay_entry = -1;
    toolkit_overlay_style = -1;
    toolkit_overlay_owner = 0u;
    toolkit_overlay_refreshed_at = 0u;
    toolkit_overlay_shown = 0;
    toolkit_overlay_draw_pending = 0;
}

static int toolkit_overlay_find_entry(uint32_t status_messages, uint32_t task)
{
    for (int index = 0; index < TOOLKIT_OVERLAY_ENTRY_COUNT; index++) {
        uint32_t entry = status_messages + (uint32_t)index * TOOLKIT_OVERLAY_ENTRY_STRIDE;
        uint8_t active = 0u;
        uint32_t task_ref = 0u;
        uint32_t task_owner = 0u;
        if (!Guest_MemoryReadU8(entry + 0x40u, &active) || !active)
            continue;
        if (!Guest_MemoryReadU32(entry + 0x20u, &task_ref) || !task_ref)
            continue;
        if (!Guest_MemoryReadU32(task_ref, &task_owner))
            continue;
        if (task_owner == task)
            return index;
    }
    return -1;
}

/* Remove the overlay's own message entry and delete its task.  A level reload
 * frees every task in the old level, including this HUD task, so only remove
 * and delete while the level that created it is still the owner. */
static void toolkit_overlay_release(void)
{
    if (!toolkit_overlay_shown)
        return;
    uint32_t level_get = src_symbol_address("Level_GetDynamic");
    uint32_t screen_get = src_symbol_address("StatusScreen_Get");
    uint32_t remove_line = src_symbol_address("StatusMessageScreen_RemoveLine");
    Ctx *context = rt_current_ctx();
    uint32_t owner = 0u;
    if (level_get && context)
        owner = guest_call(context, level_get, 0, NULL);
    if (toolkit_overlay_owner && owner == toolkit_overlay_owner) {
        if (screen_get && remove_line && context && toolkit_overlay_entry >= 0) {
            uint32_t status_screen = guest_call(context, screen_get, 0, NULL);
            uint32_t status_messages = 0u;
            if (status_screen &&
                Guest_MemoryReadU32(status_screen + 0x4e4u, &status_messages) &&
                status_messages) {
                uint32_t remove_arguments[2] = { status_messages,
                                                 (uint32_t)toolkit_overlay_entry };
                guest_call(context, remove_line, 2, remove_arguments);
            }
        }
        uint32_t task = toolkit_overlay_task;
        if (task)
            toolkit_menu_call_symbol("Task_Delete", 1, &task);
    }
    toolkit_overlay_reset();
}

/* Gather the rendered lines and join them into the message the task carries. */
static int toolkit_overlay_collect_lines(char *text, size_t size,
                                         char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS],
                                         int *line_count)
{
    memset(lines, 0, (size_t)TOOLKIT_OVERLAY_LINES * TOOLKIT_OVERLAY_CHARS);
    int count = toolkit_overlay_render((double)Flow_GetFps(), lines);
    size_t used = 0;
    int lines_used = 0;
    for (int index = 0; index < count; index++) {
        if (!lines[index][0])
            continue;
        int written = snprintf(text + used, size - used, "%s%s", used ? "\n" : "",
                               lines[index]);
        if (written <= 0 || (size_t)written >= size - used)
            break;
        used += (size_t)written;
        lines_used++;
    }
    if (line_count)
        *line_count = lines_used;
    return (int)used;
}

/* Create the Dialogue style's three white font4 Text objects.  The status
 * screen's own draw path forces the boxed line colour green, so the Dialogue
 * style renders these texts itself at the status entry's top-left anchor. */
static void toolkit_overlay_use_dialogue_font(Ctx *context, uint32_t status_messages,
                                              uint32_t task, int entry)
{
    uint32_t get_font = src_symbol_address("StatusMessageScreen_GetFont");
    uint32_t text_new = src_symbol_address("Text_New");
    static uint32_t empty_text;
    if (!get_font || !text_new)
        return;
    if (!empty_text)
        empty_text = scratch_strdup_permanent("");
    if (!empty_text)
        return;
    Guest_MemoryWriteU8(task + 0x1c6u, 1u);
    uint32_t font_arguments[2] = { status_messages, (uint32_t)entry };
    uint32_t font = guest_call(context, get_font, 2, font_arguments);
    Guest_MemoryWriteU8(task + 0x1c6u, 0u);
    if (!font)
        return;
    for (int index = 0; index < (int)TOOLKIT_OVERLAY_ENTRY_LINES; index++) {
        uint32_t new_arguments[4] = { font, 0u, 0u, empty_text };
        uint32_t created = guest_call(context, text_new, 4, new_arguments);
        if (!created)
            return;
        toolkit_overlay_dialogue_texts[index] = created;
    }
}

static void toolkit_overlay_create(uint32_t owner, uint32_t status_messages, const char *message,
                                   int status_mode)
{
    uint32_t show = src_symbol_address("StatusMessageShow");
    uint32_t add_message = src_symbol_address("StatusMessageScreen_AddMessage");
    Ctx *context = rt_current_ctx();
    if (!show || !add_message || !context)
        return;
    static uint32_t text_buffer;
    static uint32_t empty_text;
    if (!text_buffer) {
        text_buffer = scratch_alloc_permanent(TOOLKIT_OVERLAY_TEXT_CHARS, 1);
        empty_text = scratch_strdup_permanent("");
    }
    if (!text_buffer || !empty_text ||
        !Guest_MemoryWriteString(text_buffer, TOOLKIT_OVERLAY_TEXT_CHARS, message))
        return;
    /* The status style carries the game's ANYA.spr portrait sprite (the first
     * StatusScreen portrait name, passed as the game's own name string); the
     * dialogue style has no portrait. */
    uint32_t portrait_text = 0u;
    if (status_mode) {
        uint32_t get_names = src_symbol_address("StatusScreen_GetPortraitNames");
        if (get_names) {
            uint32_t names = guest_call(context, get_names, 0, NULL);
            if (names && !Guest_MemoryReadU32(names, &portrait_text))
                portrait_text = 0u;
        }
    }
    uint32_t portrait_argument = status_mode && portrait_text ? portrait_text : empty_text;
    uint32_t arguments[4] = { owner, text_buffer, portrait_argument, empty_text };
    uint32_t task = guest_call(context, show, 4, arguments);
    if (!task)
        return;
    /* Both styles share the entry's top-left anchor: Status draws the boxed
     * message with its ANYA.spr portrait, Dialogue hides the box and draws its
     * own white font4 lines at the same anchor. */
    Guest_MemoryWriteU8(task + 0x1c6u, 0u);
    /* Keep the task out of its own Run handler: the toolkit adds the line
     * itself through StatusMessageScreen_AddMessage and owns its removal and
     * deletion, so the task cannot add a second copy or delete itself. */
    Guest_MemoryWriteU8(task + 0x1c5u, 0u);
    Guest_MemoryWriteU32(task + 0x1d8u, TOOLKIT_OVERLAY_LIFETIME_BITS);
    uint32_t add_arguments[2] = { status_messages, task };
    guest_call(context, add_message, 2, add_arguments);
    int entry = toolkit_overlay_find_entry(status_messages, task);
    if (entry < 0) {
        toolkit_menu_call_symbol("Task_Delete", 1, &task);
        return;
    }
    if (!status_mode)
        toolkit_overlay_use_dialogue_font(context, status_messages, task, entry);
    toolkit_overlay_task = task;
    toolkit_overlay_entry = entry;
    toolkit_overlay_style = status_mode;
    toolkit_overlay_owner = owner;
    toolkit_overlay_refreshed_at = 0u;
    toolkit_overlay_shown = 1;
}

/* Fill the entry's three text lines directly through Text_SetString.  The
 * recovered wrap pass (StatusMessageScreen_WrapText) only breaks on width and
 * mishandles an embedded newline's tail word, so the overlay lays its three
 * lines into the entry's own three Text objects (the boxed draw's multi-line
 * path) or, for Dialogue, into the three white font4 texts the overlay draws
 * itself.  The entry text pointer is parked at the terminator so the HUD
 * neither retypes the boxed text nor restarts its fade, and the display timer
 * is reset so the line cannot expire while the overlay is on. */
static void toolkit_overlay_layout(uint32_t status_messages, int status_mode,
                                   char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS],
                                   int line_count)
{
    Ctx *context = rt_current_ctx();
    uint32_t set_string = src_symbol_address("Text_SetString");
    if (!context || !set_string || toolkit_overlay_entry < 0)
        return;
    uint32_t entry = status_messages +
                     (uint32_t)toolkit_overlay_entry * TOOLKIT_OVERLAY_ENTRY_STRIDE;
    static uint32_t line_buffers;
    if (!line_buffers)
        line_buffers = scratch_alloc_permanent(TOOLKIT_OVERLAY_ENTRY_LINES *
                                                   TOOLKIT_OVERLAY_CHARS,
                                               1);
    if (!line_buffers)
        return;
    for (int index = 0; index < (int)TOOLKIT_OVERLAY_ENTRY_LINES; index++) {
        const char *line = index < line_count ? lines[index] : "";
        uint32_t line_address = line_buffers + (uint32_t)index * TOOLKIT_OVERLAY_CHARS;
        if (!Guest_MemoryWriteString(line_address, TOOLKIT_OVERLAY_CHARS, line))
            return;
        uint32_t text_object = 0u;
        if (status_mode) {
            if (!Guest_MemoryReadU32(entry + 0x30u + (uint32_t)index * 4u, &text_object) ||
                !text_object)
                continue;
        } else {
            text_object = toolkit_overlay_dialogue_texts[index];
            if (!text_object)
                continue;
        }
        uint32_t set_arguments[2] = { text_object, line_address };
        guest_call(context, set_string, 2, set_arguments);
    }
    Guest_MemoryWriteU32(entry + 0x24u, 9u);
    Guest_MemoryWriteU32(entry + 0x44u, status_mode ? 0x3f800000u : 0u);
    Guest_MemoryWriteU32(entry + 0x48u, status_mode ? TOOLKIT_OVERLAY_BOX_HEIGHT_SCALE_BITS : 0u);
    Guest_MemoryWriteU32(entry + 0x28u, 0u);
}

/* Render the Dialogue style's three white lines at the status entry's
 * top-left anchor.  Retail anchors the plain white draw at the bottom of the
 * screen and forces the boxed draw green, so the Dialogue style draws its own
 * font4 Text objects at the boxed anchor (same x and y the boxed draw uses).
 * The active StatusMessageScreen_GetMessage native calls this gate from inside
 * the HUD draw pass, where the polygon recorder may draw; the overlay tick
 * arms the pending flag once per frame.
 *
 * StatusMessageScreen_GetMessage also serves StatusMessageScreen_UpdateLine,
 * which runs during the task update outside the frame's draw pass.  Drawing
 * there queues render nodes into the status screen's scene after its
 * RenderQueue_Init, so the next frame's Frame_Reset recycles their frame-arena
 * memory before Scene_DrawAll walks the queue (their type field becomes frame
 * data and RenderQueue_Draw dispatches through a null primitive handler).
 * Only the call site inside StatusMessageScreen_Draw draws. */
static int toolkit_overlay_in_status_draw(Ctx *context)
{
    uint32_t caller = 0u;
    if (!context || !Guest_MemoryReadU32(context->r[4], &caller))
        return 0;
    uint32_t draw = src_symbol_address("StatusMessageScreen_Draw");
    uint32_t draw_line = src_symbol_address("StatusMessageScreen_DrawLine");
    return draw && draw_line && caller >= draw && caller < draw_line;
}

void toolkit_overlay_draw_dialogue(void)
{
    if (!toolkit_overlay_draw_pending || toolkit_overlay_style != 0 || !toolkit_overlay_shown)
        return;
    Ctx *context = rt_current_ctx();
    if (!context || !toolkit_overlay_in_status_draw(context))
        return;
    toolkit_overlay_draw_pending = 0;
    uint32_t display_get_mode = src_symbol_address("Display_GetMode");
    uint32_t draw_alt = src_symbol_address("Text_DrawAlt");
    uint32_t text_height = src_symbol_address("Text_GetHeight");
    if (!display_get_mode || !draw_alt || !text_height)
        return;
    uint32_t mode = guest_call(context, display_get_mode, 0, NULL);
    uint32_t width = 0u;
    uint32_t height = 0u;
    if (!mode || !Guest_MemoryReadU32(mode + 4u, &width) ||
        !Guest_MemoryReadU32(mode + 8u, &height))
        return;
    float x = (float)width * 0.015625f + 3.0f;
    float y = (float)height * 0.020833334f + 2.0f;
    for (int index = 0; index < (int)TOOLKIT_OVERLAY_ENTRY_LINES; index++) {
        uint32_t text = toolkit_overlay_dialogue_texts[index];
        if (!text)
            continue;
        uint32_t x_bits = 0u;
        uint32_t y_bits = 0u;
        memcpy(&x_bits, &x, sizeof x_bits);
        memcpy(&y_bits, &y, sizeof y_bits);
        Guest_MemoryWriteU32(text + 4u, x_bits);
        Guest_MemoryWriteU32(text + 8u, y_bits);
        uint32_t arguments[1] = { text };
        guest_call(context, draw_alt, 1, arguments);
        uint32_t line_height = guest_call(context, text_height, 1, arguments);
        y += (float)(int)line_height;
    }
}

static void toolkit_menu_dispatch_pointer_click(int screen_id)
{
    int slot = toolkit_menu_screen_index(screen_id);
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (slot < 0 || !screen)
        return;
    int x = toolkit_menu_pointer_x;
    int y = toolkit_menu_pointer_y;
    if (x < screen->frame_x || x > screen->frame_x + screen->frame_width)
        return;
    for (int index = 0; index < screen->row_count && index < TOOLKIT_MENU_MAX_ROWS; index++) {
        int row_y = screen->frame_y + TOOLKIT_MENU_TITLE_HEIGHT +
                    index * TOOLKIT_MENU_ROW_PITCH;
        if (y < row_y || y >= row_y + TOOLKIT_MENU_ROW_HEIGHT)
            continue;
        const ToolkitMenuRow *row = &screen->rows[index];
        if (row->kind == TOOLKIT_MENU_ROW_TOGGLE) {
            toolkit_menu_set_toggle(row->identifier,
                                    !toolkit_menu_toggle_value(row->identifier));
        } else if (row->kind == TOOLKIT_MENU_ROW_ACTION) {
            toolkit_menu_run_action(row->identifier);
        } else if (row->kind == TOOLKIT_MENU_ROW_STRIP) {
            if (row->identifier == TOOLKIT_MENU_STRIP_FPS)
                toolkit_menu_step_fps(x < screen->frame_x + screen->frame_width / 2 ? -1 : 1);
            else if (row->identifier == TOOLKIT_MENU_STRIP_WEATHER)
                toolkit_menu_step_weather(x < screen->frame_x + screen->frame_width / 2 ? -1 : 1);
            else if (row->identifier == TOOLKIT_MENU_STRIP_OVERLAY_MODE)
                toolkit_menu_step_overlay_mode(x < screen->frame_x + screen->frame_width / 2 ? -1
                                                                                              : 1);
            else
                toolkit_menu_step_slow_motion(x < screen->frame_x + screen->frame_width / 2
                                                  ? -TOOLKIT_MENU_SLOW_STEP
                                                  : TOOLKIT_MENU_SLOW_STEP);
        } else if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
            toolkit_menu_focus_input(screen_id, row->identifier);
        }
        return;
    }
}

static void toolkit_menu_service_pointer_click(int active, uint32_t active_state)
{
    if (!toolkit_menu_pointer_click_pending)
        return;
    toolkit_menu_pointer_click_pending = 0;
    if (!TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state))
        return;
    if (active != toolkit_menu_root_screen_id() &&
        active != toolkit_menu_overlay_screen_id() &&
        active != toolkit_menu_console_screen_id() &&
        active != toolkit_menu_experimental_screen_id()
#if defined(IGI_MODS_ADVANCED)
        && active != toolkit_menu_weapons_screen_id() &&
        active != toolkit_menu_player_screen_id()
#endif
    )
        return;
    toolkit_menu_dispatch_pointer_click(active);
}

static void toolkit_overlay_service(void)
{
    if (!toolkit_enabled() || !Guest_MemoryAvailable())
        return;
    if (!toolkit_menu_overlay_active()) {
        toolkit_overlay_release();
        return;
    }
    /* Publish only while gameplay is running: the MenuManager pause frees its
     * screens on close and a status task created during that window can be
     * drawn after its owner is gone. The game root is checked first because
     * Game_IsPaused dereferences it and the teardown message pump can still
     * tick the toolkit after the game has released its root. */
    if (!Guest_GameRoot() || toolkit_menu_game_paused())
        return;
    uint32_t level_get = src_symbol_address("Level_GetDynamic");
    uint32_t screen_get = src_symbol_address("StatusScreen_Get");
    uint32_t add_message = src_symbol_address("StatusMessageScreen_AddMessage");
    Ctx *context = rt_current_ctx();
    if (!level_get || !screen_get || !add_message || !context)
        return;
    uint32_t owner = guest_call(context, level_get, 0, NULL);
    if (!owner)
        return;
    if (toolkit_overlay_shown && owner != toolkit_overlay_owner)
        toolkit_overlay_reset();
    uint32_t status_screen = guest_call(context, screen_get, 0, NULL);
    uint32_t status_messages = 0u;
    if (!status_screen || !Guest_MemoryReadU32(status_screen + 0x4e4u, &status_messages) ||
        !status_messages)
        return;
    char message[TOOLKIT_OVERLAY_TEXT_CHARS];
    char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS];
    int line_count = 0;
    int length = toolkit_overlay_collect_lines(message, sizeof(message), lines, &line_count);
    if (length <= 0 || line_count <= 0)
        return;
    int status_mode = toolkit_menu_overlay_mode() ? 1 : 0;
    if (toolkit_overlay_shown && status_mode != toolkit_overlay_style)
        toolkit_overlay_release();
    int rebuilt = 0;
    if (!toolkit_overlay_shown) {
        toolkit_overlay_create(owner, status_messages, message, status_mode);
        if (!toolkit_overlay_shown)
            return;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-overlay: published %d lines",
                       line_count);
        rebuilt = 1;
    }
    int entry = toolkit_overlay_find_entry(status_messages, toolkit_overlay_task);
    if (entry < 0) {
        /* The game cleared the HUD (level start, mission message); attach the
         * same task to a fresh entry instead of creating a second task. */
        uint32_t add_arguments[2] = { status_messages, toolkit_overlay_task };
        guest_call(context, add_message, 2, add_arguments);
        entry = toolkit_overlay_find_entry(status_messages, toolkit_overlay_task);
        if (entry < 0)
            return;
    }
    if (entry != toolkit_overlay_entry) {
        toolkit_overlay_entry = entry;
        rebuilt = 1;
    }
    toolkit_overlay_draw_pending = toolkit_overlay_style == 0;
    uint32_t now = win32_tick_count();
    if (!rebuilt && toolkit_overlay_refreshed_at && now >= toolkit_overlay_refreshed_at &&
        now - toolkit_overlay_refreshed_at < TOOLKIT_OVERLAY_REFRESH_MS)
        return;
    toolkit_overlay_refreshed_at = now ? now : 1u;
    uint32_t entry_address = status_messages +
                             (uint32_t)toolkit_overlay_entry * TOOLKIT_OVERLAY_ENTRY_STRIDE;
    uint32_t text_buffer = entry_address + 0x4cu;
    if (!Guest_MemoryWriteString(text_buffer, TOOLKIT_OVERLAY_ENTRY_BUFFER_CHARS, message))
        return;
    Guest_MemoryWriteU32(entry_address + 0x2cu, text_buffer + (uint32_t)length);
    toolkit_overlay_layout(status_messages, status_mode, lines, line_count);
}

void toolkit_menu_tick(void)
{
    if (!toolkit_enabled() || !Guest_MemoryAvailable() || toolkit_shutting_down())
        return;
    toolkit_console_level_tick();
    toolkit_alarm_tick();
    if (!toolkit_menu_weapon_list_loaded)
        toolkit_menu_resolve_weapon_list();
#if defined(IGI_MODS_ADVANCED)
    toolkit_menu_weapons_tick();
#endif
    toolkit_overlay_service();
    if (toolkit_menu_bound_manager) {
        uint32_t live_manager = toolkit_menu_live_manager();
        if (live_manager != toolkit_menu_bound_manager) {
            /* The bound manager is gone or has been replaced (level start,
             * restart or exit to the menu).  Stop driving the stale pointer
             * before anything calls into a freed MenuManager. */
            uint32_t stale_manager = toolkit_menu_bound_manager;
            toolkit_menu_cleanup_pending = 0;
            toolkit_menu_driving = 0;
            toolkit_menu_pause_owned = 0;
            toolkit_menu_cleanup(stale_manager);
            toolkit_menu_reset_ids();
        }
    }
    if (toolkit_menu_pending_screen || toolkit_menu_pending_close) {
        uint32_t manager = toolkit_menu_live_manager();
        if (manager && toolkit_menu_bound_manager && toolkit_menu_bound_manager != manager) {
            uint32_t stale_manager = toolkit_menu_bound_manager;
            toolkit_menu_cleanup(stale_manager);
            toolkit_menu_reset_ids();
        }
        if (toolkit_menu_pending_screen && manager) {
            uint32_t manager_screen = 0u;
            uint32_t manager_state = 0u;
            Guest_MenuManagerScreenState(manager, &manager_screen, &manager_state);
            int active_screen = manager_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE
                                    ? 0 : (int)manager_screen;
            int ours = toolkit_menu_is_our_screen(active_screen);
            /* Open from idle; switch from one of our own active pages through
             * the in-menu transition.  During a cutscene the manager sits in a
             * state that does not tick, so keep the request pending. */
            if (manager_state == 2u && !ours)
                toolkit_menu_leave(toolkit_menu_screen_of_manager(manager), 9);
            if (manager_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE ||
                (manager_state == 2u && ours) || manager_state == 2u) {
                if (!toolkit_menu_ensure_script(manager)) {
                    toolkit_menu_pending_screen = 0;
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                                   "toolkit-menu: screen build failed; request dropped");
                    return;
                }
                int screen_id = toolkit_menu_resolve_screen_id(toolkit_menu_pending_screen);
                toolkit_menu_pending_screen = 0;
                ToolkitMenuScreen *opening = toolkit_menu_find_screen(screen_id);
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: open screen %d (%s)",
                               screen_id, opening ? opening->title : "unknown");
                toolkit_menu_update_frame_rate();
                int opened = manager_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE
                                 ? toolkit_menu_request(screen_id)
                                 : toolkit_menu_switch_screen(screen_id);
                if (opened) {
                    MenuManager_EnableInput((MenuManager *)(uintptr_t)manager);
                    toolkit_menu_driving = 1;
                    toolkit_menu_drive_at = 0;
                    toolkit_menu_set_game_paused(1);
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                                   "toolkit-menu: screen %d requested", screen_id);
                } else {
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                                   "toolkit-menu: screen %d could not be requested", screen_id);
                }
                toolkit_menu_refresh_widget = 0;
            }
        }
        if (toolkit_menu_pending_close && manager) {
            toolkit_menu_pending_close = 0;
            if (toolkit_menu_leave(TOOLKIT_MENU_IN_GAME_SCREEN_ID, 9)) {
                MenuManager_EnableInput((MenuManager *)(uintptr_t)manager);
                toolkit_menu_cleanup_pending = 1;
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: closed");
            }
        }
    }
    if (toolkit_menu_driving && toolkit_menu_bound_manager) {
        uint32_t manager = toolkit_menu_bound_manager;
        uint32_t manager_screen = 0u;
        uint32_t state = 0u;
        Guest_MenuManagerScreenState(manager, &manager_screen, &state);
        if (state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE && !toolkit_menu_pending_screen &&
            !toolkit_menu_pending_close) {
            toolkit_menu_driving = 0;
            if (toolkit_menu_cleanup_pending) {
                toolkit_menu_cleanup(manager);
                toolkit_menu_cleanup_pending = 0;
            }
        } else {
            uint32_t now = win32_tick_count();
            if (toolkit_menu_drive_at == 0 || now - toolkit_menu_drive_at >= 16u) {
                toolkit_menu_drive_at = now;
                toolkit_menu_sync_pointer(manager);
                uint32_t input_arguments[1] = { 0u };
                toolkit_menu_call_symbol("InputPort_Run", 1, input_arguments);
                uint32_t run_arguments[1] = { manager };
                toolkit_menu_call_symbol("MenuManager_Run", 1, run_arguments);
            }
        }
    }
    if (!toolkit_menu_script_ready || !toolkit_menu_bound_manager)
        return;

    uint32_t active_screen_id = 0u;
    uint32_t active_state = 0u;
    Guest_MenuManagerScreenState(toolkit_menu_bound_manager, &active_screen_id, &active_state);
    int active = active_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE ? 0 : (int)active_screen_id;
    toolkit_menu_service_pointer_click(active, active_state);
    int ours_active = toolkit_menu_is_our_screen(active);
    if (ours_active)
        toolkit_menu_set_game_paused(1);
    else if (toolkit_menu_pause_owned)
        toolkit_menu_set_game_paused(0);
    if (active == toolkit_menu_root_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state) &&
        active != toolkit_menu_prefill_screen)
        toolkit_menu_prefill_screen = active;
    if (active == toolkit_menu_root_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state) &&
        (toolkit_menu_state_readout_pending || !toolkit_menu_teleport_input_focused()))
        toolkit_menu_prefill_teleport_inputs();
    if (active == toolkit_menu_root_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state)) {
        toolkit_menu_sync_mod_value_inputs(active);
        for (int input_id = TOOLKIT_MENU_INPUT_TELEPORT_X;
             input_id < TOOLKIT_MENU_INPUT_COUNT; input_id++)
            toolkit_menu_sync_input_value(active, input_id);
        toolkit_menu_sync_strip_value(active, TOOLKIT_MENU_STRIP_SLOW);
        toolkit_menu_sync_strip_value(active, TOOLKIT_MENU_STRIP_FPS);
        toolkit_menu_sync_strip_value(active, TOOLKIT_MENU_STRIP_WEATHER);
        toolkit_menu_sync_weapon_choice(active);
    }
    if (active == toolkit_menu_overlay_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state))
        toolkit_menu_sync_strip_value(active, TOOLKIT_MENU_STRIP_OVERLAY_MODE);
#if defined(IGI_MODS_ADVANCED)
    if (active == toolkit_menu_weapons_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state)) {
        toolkit_menu_sync_input_value(active, TOOLKIT_MENU_INPUT_WEAPONS_AMMO);
        toolkit_menu_sync_weapon_choice(active);
    }
    if (active == toolkit_menu_player_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state)) {
        if (active != toolkit_menu_prefill_screen) {
            toolkit_menu_prefill_player_inputs();
            toolkit_menu_prefill_screen = active;
        }
        for (int input_id = TOOLKIT_MENU_INPUT_MOVE_SPEED;
             input_id <= TOOLKIT_MENU_INPUT_FENCE_DAMAGE; input_id++)
            toolkit_menu_sync_input_value(active, input_id);
    }
#endif
    if (active == toolkit_menu_console_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state) &&
        active != toolkit_menu_last_screen) {
        toolkit_menu_console_history_reset();
        toolkit_menu_focus_console_input();
    }
    if (active == toolkit_menu_console_screen_id() &&
        TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state))
        toolkit_menu_sync_input_value(active, TOOLKIT_MENU_INPUT_CONSOLE);
    toolkit_menu_update_console_history();
    if (!ours_active)
        toolkit_menu_last_screen = 0;
    else if (TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state))
        toolkit_menu_last_screen = active;
    if (ours_active && TOOLKIT_MENU_PAGE_ACTIVE_STATE(active_state)) {
        toolkit_menu_apply_layout(active);
        int toggle_page = active == toolkit_menu_root_screen_id() ||
                          active == toolkit_menu_overlay_screen_id();
#if defined(IGI_MODS_ADVANCED)
        toggle_page = toggle_page || active == toolkit_menu_weapons_screen_id();
#endif
        if (toggle_page)
            toolkit_menu_refresh_toggle_widgets(active);
        if (toolkit_menu_has_list(active)) {
            toolkit_menu_update_frame_rate();
            toolkit_menu_refresh_lists(active, 0);
            toolkit_menu_refresh_widget = 1;
        } else {
            toolkit_menu_refresh_widget = 0;
        }
    } else {
        toolkit_menu_refresh_widget = 0;
    }
}

void toolkit_release_level_tasks(void)
{
    if (!toolkit_enabled() || !Guest_MemoryAvailable())
        return;
    toolkit_overlay_reset();
    toolkit_weather_level_reset();
    toolkit_alarm_level_reset();
}

void toolkit_shutdown(void)
{
    if (!toolkit_enabled() || !Guest_MemoryAvailable())
        return;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit: exit teardown (%d overlay message)",
                   toolkit_overlay_shown ? 1 : 0);
    /* The shutdown path has already closed the level, and the engine frees
     * every task in it -- our menu screens and the HUD message included.  A
     * Task_Delete here runs on freed task pointers and faults in Task_Unlink
     * (0x004016CA), so only the toolkit's own tracking is dropped. */
    toolkit_overlay_reset();
    for (int index = 0; index < TOOLKIT_MENU_SCREEN_SLOTS; index++)
        toolkit_menu_screen_tasks[index] = 0;
    toolkit_menu_bound_manager = 0;
    toolkit_menu_script_ready = 0;
    toolkit_menu_pending_screen = 0;
    toolkit_menu_pending_close = 0;
    toolkit_menu_reset_ids();
}
