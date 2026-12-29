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
#include "../../src/menu/menu.h"
#include "../../src/qtask/qtask.h"
#include "../../src/script/script.h"
#include "../../src/core/core.h"
#include "../../src/varstring/varstring.h"
#include "../../src/globals.h"
#include "../../src/us_guest_types.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Typed guest views of the retail records our host menu bridge touches. */
typedef struct ToolkitMenuGameView {
    uint8_t pad0[0x44];
    uint32_t root;
} ToolkitMenuGameView;

typedef struct ToolkitMenuManagerView {
    GuestTask task;
    uint32_t screen;
    uint32_t popup;
    int32_t state;
    uint8_t pad2c[0x260 - 0x2c];
    uint32_t string_list;
} ToolkitMenuManagerView;
_Static_assert(offsetof(ToolkitMenuManagerView, screen) == 0x20, "MenuManager.screen");
_Static_assert(offsetof(ToolkitMenuManagerView, state) == 0x28, "MenuManager.state");
_Static_assert(offsetof(ToolkitMenuManagerView, string_list) == 0x260, "MenuManager.strings");

typedef struct ToolkitMenuWindowView {
    GuestTask task;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    int32_t spacing_x;
    int32_t spacing_y;
    int32_t line_up;
    int32_t centre_x;
    int32_t centre_y;
    uint32_t manager;
    uint8_t flag48;
    uint8_t flag49;
    uint8_t flag4a;
    uint8_t flag4b;
    uint8_t selectable;
    uint8_t focused;
    uint8_t pad4e[2];
    uint32_t key;
    char label[32];
    uint8_t pad74[0x114 - 0x74];
    uint32_t text_object;
    uint8_t pad118[4];
    uint32_t click_script;
    uint8_t pad120[0x195 - 0x120];
    uint8_t caret_active;
    uint8_t pad196[0x1a0 - 0x196];
    uint32_t caret_position;
} ToolkitMenuWindowView;
_Static_assert(offsetof(ToolkitMenuWindowView, x) == 0x20, "MenuWindow.x");
_Static_assert(offsetof(ToolkitMenuWindowView, manager) == 0x44, "MenuWindow.menu");
_Static_assert(offsetof(ToolkitMenuWindowView, label) == 0x54, "MenuWindow.label");
_Static_assert(offsetof(ToolkitMenuWindowView, click_script) == 0x11c, "MenuWindow.click");
_Static_assert(offsetof(ToolkitMenuWindowView, caret_active) == 0x195, "InputBox.caret");
_Static_assert(offsetof(ToolkitMenuWindowView, caret_position) == 0x1a0, "InputBox.cursor");

typedef struct ToolkitMenuExpressionView {
    uint32_t kind;
    uint32_t pad;
    union {
        int32_t integer;
        uint32_t pointer;
        double real;
    } value;
    uint8_t tail[24];
} ToolkitMenuExpressionView;

typedef struct ToolkitMenuScriptArgsView {
    int32_t count;
    uint32_t pad;
    uint32_t expressions;
} ToolkitMenuScriptArgsView;

typedef struct ToolkitMenuScriptValueView {
    int32_t kind;
    uint32_t pad;
    double real;
    uint32_t text;
    int32_t pad14;
} ToolkitMenuScriptValueView;

typedef struct ToolkitMenuParamTableView {
    int32_t count;
    uint32_t pad;
    uint32_t entries;
} ToolkitMenuParamTableView;

typedef struct ToolkitMenuParamEntryView {
    uint32_t offset;
    uint8_t pad[12];
} ToolkitMenuParamEntryView;

#define TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE 9u
#define TOOLKIT_MENU_EXPRESSION_POOL 65536u
#define TOOLKIT_MENU_EXPRESSION_BYTES 40u
#define TOOLKIT_MENU_ROW_HEIGHT 25
#define TOOLKIT_MENU_ROW_SPACING 4
#define TOOLKIT_MENU_ROW_PITCH (TOOLKIT_MENU_ROW_HEIGHT + TOOLKIT_MENU_ROW_SPACING)
#define TOOLKIT_MENU_WIDGET_ID_MIN 2100
#define TOOLKIT_MENU_WIDGET_ID_MAX 2999

static int toolkit_menu_script_ready;
static int toolkit_menu_callbacks_registered;
static uint32_t toolkit_menu_bound_manager;
static int toolkit_menu_pending_screen;
static int toolkit_menu_pending_close;
static int toolkit_menu_last_screen;
static uint32_t toolkit_menu_tick_since_refresh;
static int toolkit_menu_driving;
static uint32_t toolkit_menu_drive_at;
static uint16_t toolkit_menu_list_box_type;
static int toolkit_menu_pause_owned;

extern uint32_t win32_tick_count(void);

static int toolkit_menu_guest_ok(uint32_t address, uint32_t length)
{
    return g_mem && address >= GUEST_NULL_GUARD && address <= g_guest_mem_size &&
           length <= g_guest_mem_size - address;
}

static ToolkitMenuWindowView *toolkit_menu_window_view(uint32_t address)
{
    return (ToolkitMenuWindowView *)igi_ptr((uintptr_t)address);
}

static ToolkitMenuManagerView *toolkit_menu_manager_view(uint32_t address)
{
    return (ToolkitMenuManagerView *)igi_ptr((uintptr_t)address);
}

static ToolkitMenuExpressionView *toolkit_menu_expression_view(uint32_t address)
{
    return (ToolkitMenuExpressionView *)igi_ptr((uintptr_t)address);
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
    uint32_t buffer = scratch_alloc_permanent((uint32_t)size, 1);
    if (!buffer)
        return 0;
    Script_GetArgString((int32_t)script_args, index, buffer, (uint32_t)size);
    snprintf(out, size, "%s", (const char *)igi_ptr((uintptr_t)buffer));
    return 1;
}

/* ---- live game lookups --------------------------------------------------- */

static uint32_t toolkit_menu_live_manager(void)
{
    uint32_t game = globalData_0057babc;
    if (!game)
        return 0;
    uint32_t root = ((ToolkitMenuGameView *)igi_ptr((uintptr_t)game))->root;
    if (!root)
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

static uint32_t toolkit_menu_call_symbol(const char *name, int argument_count,
                                         const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(name);
    if (!address)
        return 0u;
    return guest_call(rt_current_ctx(), address, argument_count, arguments);
}

/* ---- synthetic ScriptArgs for the MenuManager command natives ------------ */

static void toolkit_menu_write_int_expr(uint32_t address, int value)
{
    if (!toolkit_menu_guest_ok(address, 40u))
        return;
    ToolkitMenuExpressionView *expression = toolkit_menu_expression_view(address);
    memset(expression, 0, sizeof *expression);
    expression->kind = 1u;
    expression->value.integer = value;
}

static uint32_t toolkit_menu_build_script_args(int first, int second)
{
    uint32_t block_size = 2u * TOOLKIT_MENU_EXPRESSION_BYTES + 16u + 2u * 4u;
    uint32_t block = scratch_alloc_permanent(block_size, 4);
    if (!block)
        return 0;
    memset(igi_ptr((uintptr_t)block), 0, block_size);
    uint32_t expression_zero = block;
    uint32_t expression_one = block + TOOLKIT_MENU_EXPRESSION_BYTES;
    uint32_t argument_list = block + 2u * TOOLKIT_MENU_EXPRESSION_BYTES;
    uint32_t script_args = argument_list + 2u * 4u;
    toolkit_menu_write_int_expr(expression_zero, first);
    toolkit_menu_write_int_expr(expression_one, second);
    uint32_t *arguments = (uint32_t *)igi_ptr((uintptr_t)argument_list);
    arguments[0] = expression_zero;
    arguments[1] = expression_one;
    ToolkitMenuScriptArgsView *view = (ToolkitMenuScriptArgsView *)igi_ptr((uintptr_t)script_args);
    view->count = 2;
    view->pad = 0;
    view->expressions = argument_list;
    return script_args;
}

static uint32_t toolkit_menu_script_value_out(void)
{
    return scratch_alloc_permanent((uint32_t)sizeof(ToolkitMenuScriptValueView), 4);
}

static int toolkit_menu_screen_of_manager(uint32_t manager)
{
    if (!manager)
        return 0;
    ToolkitMenuManagerView *view = toolkit_menu_manager_view(manager);
    if (view->state == (int32_t)TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE)
        return 0;
    return (int)view->screen;
}

int toolkit_menu_active_screen(void)
{
    if (toolkit_menu_bound_manager)
        return toolkit_menu_screen_of_manager(toolkit_menu_bound_manager);
    return toolkit_menu_screen_of_manager(toolkit_menu_live_manager());
}

int toolkit_menu_request(int screen_id)
{
    if (screen_id <= 0)
        return 0;
    uint32_t manager = toolkit_menu_live_manager();
    uint32_t screen_task = toolkit_menu_task_by_id(screen_id);
    if (!manager || !screen_task)
        return 0;
    /* Open directly from the idle state; RequestScreen is the in-menu
     * transition and has no fade context to advance from state 6. */
    ToolkitMenuManagerView *view = toolkit_menu_manager_view(manager);
    view->screen = (uint32_t)screen_id;
    view->state = 1;
    return 1;
}

/* The pending request is set before the free screen ids are chosen, so a
 * request for a default page id is remapped to the id we actually picked. */
static int toolkit_menu_resolve_screen_id(int screen_id)
{
    if (screen_id == TOOLKIT_MENU_SCREEN_ID_MIN)
        return toolkit_menu_root_screen_id();
    if (screen_id == TOOLKIT_MENU_SCREEN_ID_MIN + 1)
        return toolkit_menu_overlay_screen_id();
    if (screen_id == TOOLKIT_MENU_SCREEN_ID_MIN + 2)
        return toolkit_menu_console_screen_id();
    return screen_id;
}

static int toolkit_menu_switch_screen(int screen_id)
{
    uint32_t manager = toolkit_menu_live_manager();
    uint32_t screen_task = toolkit_menu_task_by_id(screen_id);
    if (!manager || !screen_task)
        return 0;
    uint32_t script_args = toolkit_menu_build_script_args(screen_id, 0);
    uint32_t result = toolkit_menu_script_value_out();
    if (!script_args || !result)
        return 0;
    MenuManager_RequestScreen((ScriptValue *)(uintptr_t)result,
                              (MenuManager *)(uintptr_t)manager,
                              (void *)(uintptr_t)script_args);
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
    return 1;
}

/* ---- script callback functions (registered with the game script engine) --- */

static void toolkit_menu_write_script_result(uint32_t out_address, int value)
{
    if (!toolkit_menu_guest_ok(out_address, 24u))
        return;
    ToolkitMenuScriptValueView *result =
        (ToolkitMenuScriptValueView *)igi_ptr((uintptr_t)out_address);
    memset(result, 0, sizeof *result);
    result->kind = value;
    result->real = (double)value;
    result->text = scratch_strdup_permanent("");
}

static void toolkit_menu_prolog(Ctx *context, uint32_t *out, uint32_t *data, uint32_t *args)
{
    *out = toolkit_menu_guest_ok(context->r[4], 16u) ? RD32(context->r[4] + 4u) : 0;
    *data = toolkit_menu_guest_ok(context->r[4], 16u) ? RD32(context->r[4] + 8u) : 0;
    *args = toolkit_menu_guest_ok(context->r[4], 16u) ? RD32(context->r[4] + 12u) : 0;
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
    toolkit_menu_epilog(context, out, toolkit_menu_run_action(action_id));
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
    toolkit_menu_epilog(context, out, toolkit_menu_set_toggle(toggle_id, enabled));
}

typedef struct ToolkitMenuAddItemContext {
    uint32_t guest_buffer;
} ToolkitMenuAddItemContext;

static void toolkit_menu_add_list_item(void *user_context, const char *label, int id)
{
    (void)user_context;
    if (!label)
        return;
    uint32_t guest_text = scratch_strdup_permanent(label);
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
    if (!task || !toolkit_menu_guest_ok(task, sizeof(ToolkitMenuWindowView)))
        return 0;
    snprintf(out, size, "%s", toolkit_menu_window_view(task)->label);
    return 1;
}

static void toolkit_menu_input_clear(int screen_id, int input_id)
{
    uint32_t task = toolkit_menu_input_task(screen_id, input_id);
    if (task && toolkit_menu_guest_ok(task, sizeof(ToolkitMenuWindowView)))
        toolkit_menu_window_view(task)->label[0] = '\0';
}

/* The game's InputBox draws its blinking caret only after the row is
 * activated; ~ opens the console page, so activate its command box here and
 * place the caret at the end of the text. */
static void toolkit_menu_focus_console_input(void)
{
    uint32_t task = toolkit_menu_input_task(toolkit_menu_console_screen_id(),
                                            TOOLKIT_MENU_INPUT_CONSOLE);
    if (!task)
        return;
    uint32_t activate_arguments[1] = { task };
    toolkit_menu_call_symbol("InputBox_Activate", 1, activate_arguments);
    if (toolkit_menu_guest_ok(task, sizeof(ToolkitMenuWindowView))) {
        ToolkitMenuWindowView *input = toolkit_menu_window_view(task);
        input->caret_active = 1;
        input->caret_position = (uint32_t)strlen(input->label);
    }
}

static void toolkit_menu_script_submit_input(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    int input_id = toolkit_menu_script_arg_int(args, 0);
    char line[TOOLKIT_CONSOLE_INPUT_CHARS];
    toolkit_menu_script_arg_string(args, 1, line, sizeof(line));
    int screen_id = input_id == TOOLKIT_MENU_INPUT_CONSOLE ? toolkit_menu_console_screen_id()
                                                           : toolkit_menu_root_screen_id();
    char row_text[TOOLKIT_CONSOLE_INPUT_CHARS];
    if (toolkit_menu_input_text(screen_id, input_id, row_text, sizeof(row_text)) && row_text[0])
        snprintf(line, sizeof(line), "%s", row_text);
    int result = 0;
    if (input_id == TOOLKIT_MENU_INPUT_CONSOLE) {
        result = toolkit_console_submit_line(line) >= 0 ? 1 : 0;
        toolkit_menu_input_clear(toolkit_menu_console_screen_id(), TOOLKIT_MENU_INPUT_CONSOLE);
    } else if (input_id >= TOOLKIT_MENU_INPUT_TELEPORT_X &&
               input_id <= TOOLKIT_MENU_INPUT_TELEPORT_Z) {
        result = toolkit_menu_set_teleport_axis_text(input_id - TOOLKIT_MENU_INPUT_TELEPORT_X,
                                                     line);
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
        { "IGI_RM_SubmitInput", toolkit_menu_script_submit_input, 1u, 0 },
    };
    for (size_t index = 0; index < sizeof(callbacks) / sizeof(callbacks[0]); index++) {
        uint32_t name_address = scratch_strdup_permanent(callbacks[index].name);
        uint32_t thunk = thunk_register(callbacks[index].handler, callbacks[index].name);
        if (!name_address || !thunk)
            return 0;
        const char *register_name = callbacks[index].int_function ? "Script_RegisterIntFunction"
                                                                 : "Script_RegisterFunction";
        uint32_t register_address = src_symbol_address(register_name);
        if (!register_address)
            return 0;
        uint32_t register_arguments[4] = { name_address, thunk, 0u,
                                           callbacks[index].argument_count };
        guest_call(rt_current_ctx(), register_address, 4, register_arguments);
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
    memset(igi_ptr((uintptr_t)address), 0, size);
    return address;
}

static uint32_t toolkit_menu_pool_string(const char *text)
{
    uint32_t length = (uint32_t)strlen(text ? text : "") + 1u;
    uint32_t address = toolkit_menu_pool_alloc(length);
    if (address)
        snprintf((char *)igi_ptr((uintptr_t)address), length, "%s", text ? text : "");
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
    ToolkitMenuExpressionView *view = toolkit_menu_expression_view(expression);
    view->kind = 1u;
    view->value.integer = value;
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
    ToolkitMenuExpressionView *view = toolkit_menu_expression_view(expression);
    view->kind = 2u;
    view->value.pointer = pointer;
    return expression;
}

static uint32_t toolkit_menu_expressions_args(const uint32_t *expressions, int count)
{
    uint32_t array = toolkit_menu_pool_alloc((uint32_t)count * 4u);
    uint32_t args = toolkit_menu_pool_alloc(16u);
    if (!array || !args)
        return 0;
    memcpy(igi_ptr((uintptr_t)array), expressions, (size_t)count * 4u);
    ToolkitMenuScriptArgsView *view = (ToolkitMenuScriptArgsView *)igi_ptr((uintptr_t)args);
    view->count = count;
    view->pad = 0;
    view->expressions = array;
    return args;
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
    if (strcmp(type_name, "MenuScreen") == 0)
        return globalData_0057bc04;
    if (strcmp(type_name, "MenuFrame") == 0)
        return globalData_0057bc10;
    if (strcmp(type_name, "MenuText") == 0)
        return globalData_0057bbf4;
    if (strcmp(type_name, "ToggleBox") == 0)
        return globalData_0057bbd0;
    if (strcmp(type_name, "ListBox") == 0)
        return globalData_0057bbdc;
    if (strcmp(type_name, "InputBox") == 0)
        return globalData_0057bbc4;
    return 0;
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
    if (!expression || !toolkit_menu_guest_ok(expression, 12u))
        return 0;
    return toolkit_menu_expression_view(expression)->value.pointer;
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
        if (mapped != task)
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: id %d is held by another task (%08X, wanted %08X)",
                           task_id, mapped, task);
    }
    if (task && toolkit_menu_build_manager &&
        toolkit_menu_guest_ok(task, sizeof(ToolkitMenuWindowView)))
        toolkit_menu_window_view(task)->manager = toolkit_menu_build_manager;
    uint32_t table = toolkit_menu_param_table(type_name);
    int kinds[16];
    int kind_count = toolkit_menu_param_kinds(type_name, kinds, 16);
    if (table && kind_count > 0 && toolkit_menu_guest_ok(table, 12u)) {
        const ToolkitMenuParamTableView *param_table =
            (const ToolkitMenuParamTableView *)igi_ptr((uintptr_t)table);
        int entry_count = param_table->count;
        uint32_t entries = param_table->entries;
        for (int index = 0; index < parameter_count && index < kind_count && index < entry_count;
             index++) {
            if (!entries || !toolkit_menu_guest_ok(entries + (uint32_t)index * 16u, 16u))
                continue;
            const ToolkitMenuParamEntryView *entry =
                (const ToolkitMenuParamEntryView *)igi_ptr(
                    (uintptr_t)(entries + (uint32_t)index * 16u));
            uint32_t offset = entry->offset;
            uint32_t field = task + offset;
            uint32_t expression = parameters[index];
            if (!expression || !toolkit_menu_guest_ok(expression, 12u))
                continue;
            switch (kinds[index]) {
            case TOOLKIT_MENU_PARAM_STRING32: {
                uint32_t text = toolkit_menu_expression_guest_string(expression);
                if (text && toolkit_menu_guest_ok(field, 32u))
                    snprintf((char *)igi_ptr((uintptr_t)field), 32u, "%s",
                             (const char *)igi_ptr((uintptr_t)text));
                break;
            }
            case TOOLKIT_MENU_PARAM_INT:
            case TOOLKIT_MENU_PARAM_INT16:
            case TOOLKIT_MENU_PARAM_BOOL8: {
                uint32_t value = (uint32_t)toolkit_menu_expression_view(expression)->value.integer;
                if (!toolkit_menu_guest_ok(field, 4u))
                    break;
                uint8_t *field_bytes = (uint8_t *)igi_ptr((uintptr_t)field);
                if (kinds[index] == TOOLKIT_MENU_PARAM_INT)
                    memcpy(field_bytes, &value, 4u);
                else if (kinds[index] == TOOLKIT_MENU_PARAM_INT16) {
                    uint16_t short_value = (uint16_t)value;
                    memcpy(field_bytes, &short_value, 2u);
                } else {
                    *field_bytes = (uint8_t)value;
                }
                break;
            }
            case TOOLKIT_MENU_PARAM_VARSTRING: {
                uint32_t text = toolkit_menu_expression_guest_string(expression);
                if (!text || !toolkit_menu_guest_ok(field, 0x50u))
                    break;
                size_t length = strlen((const char *)igi_ptr((uintptr_t)text)) + 1u;
                uint32_t alloc_address = src_symbol_address("Mem_Alloc");
                if (!alloc_address)
                    break;
                uint32_t mem_arguments[2] = { (uint32_t)length, 4u };
                uint32_t allocated =
                    guest_call(rt_current_ctx(), alloc_address, 2, mem_arguments);
                if (!allocated)
                    break;
                memcpy(igi_ptr((uintptr_t)allocated), igi_ptr((uintptr_t)text), length);
                VarString_Init((void *)(uintptr_t)field);
                memcpy(igi_ptr((uintptr_t)field), &allocated, 4u);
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
            const uint8_t *task_bytes = (const uint8_t *)igi_ptr((uintptr_t)task);
            uint32_t window = 0;
            memcpy(&window, task_bytes + sub_windows[index].child_offsets[child], 4u);
            if (window && toolkit_menu_guest_ok(window, sizeof(ToolkitMenuWindowView)))
                toolkit_menu_window_view(window)->manager = toolkit_menu_build_manager;
        }
    }
    return task;
}

static void toolkit_menu_task_changed(uint32_t task)
{
    if (!task)
        return;
    uint8_t changed_event = Param_GetChangedEvent();
    uint32_t changed_address = scratch_alloc_permanent(1u, 1u);
    if (changed_address)
        *(uint8_t *)igi_ptr((uintptr_t)changed_address) = 1;
    Task_Broadcast((void *)(uintptr_t)task, changed_event,
                   changed_address ? (void *)(uintptr_t)changed_address : NULL);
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
        toolkit_menu_expression_string((const char *)string_font3_fnt_0053b55c),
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
        ToolkitMenuWindowView *frame = toolkit_menu_window_view(parent);
        ToolkitMenuWindowView *text_view = toolkit_menu_window_view(text);
        text_view->x = frame->x + 4;
        text_view->y = frame->y + 2;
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

static void toolkit_menu_row_key(const char *label, char *key, size_t size)
{
    size_t used = (size_t)snprintf(key, size, "reversed ");
    for (const char *cursor = label ? label : ""; *cursor && used + 1u < size; cursor++)
        key[used++] = (char)tolower((unsigned char)*cursor);
    if (used < size)
        key[used] = '\0';
}

static uint32_t toolkit_menu_build_row(uint32_t container, const ToolkitMenuScreen *screen,
                                       const ToolkitMenuRow *row, int row_index)
{
    int x = screen->frame_x;
    int y = screen->frame_y + row_index * TOOLKIT_MENU_ROW_PITCH;
    char script[192];
    char key[TOOLKIT_MENU_LABEL_CHARS + 16];
    toolkit_menu_row_key(row->label, key, sizeof(key));
    if (row->kind == TOOLKIT_MENU_ROW_ACTION)
        toolkit_menu_action_script(row->identifier, script, sizeof(script));
    else
        script[0] = '\0';
    /* Every row is a selectable item so keyboard focus and Enter reach it;
     * MenuFrame_Run forwards the activation to the row's MenuText, whose
     * bound On Click Script runs the action. */
    int selectable = 1;
    uint32_t frame = toolkit_menu_build_frame(container, key, x, y, screen->frame_width,
                                             TOOLKIT_MENU_ROW_HEIGHT, 8, selectable);
    if (!frame)
        return 0;
    if (!toolkit_menu_build_text(frame, key, row->label, script, ""))
        return 0;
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
    } else if (row->kind == TOOLKIT_MENU_ROW_LIST) {
        char fill_script[64];
        char set_script[96];
        snprintf(fill_script, sizeof(fill_script), "IGI_RM_FillList(%d)", row->identifier);
        snprintf(set_script, sizeof(set_script), "IGI_RM_SetList(%d,this.nActiveID)",
                 row->identifier);
        uint32_t list_parameters[7] = {
            toolkit_menu_expression_string("slide"),
            toolkit_menu_expression_string((const char *)string_font1_fnt_0053b574),
            toolkit_menu_expression_int(140),
            toolkit_menu_expression_string(fill_script),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(set_script),
            toolkit_menu_expression_string(set_script)
        };
        uint32_t list_box = toolkit_menu_task_new(frame, row->widget_id, "ListBox", key,
                                                  list_parameters, 7);
        toolkit_menu_task_changed(list_box);
    } else if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
        char submit_script[96];
        snprintf(submit_script, sizeof(submit_script), "IGI_RM_SubmitInput(%d)",
                 row->identifier);
        uint32_t input_parameters[6] = {
            toolkit_menu_expression_int(240),
            toolkit_menu_expression_int(64),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(submit_script),
            toolkit_menu_expression_int(0)
        };
        uint32_t input_box = toolkit_menu_task_new(frame, row->widget_id, "InputBox", key,
                                                   input_parameters, 6);
        toolkit_menu_task_changed(input_box);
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

static uint32_t toolkit_menu_build_screen(const ToolkitMenuScreen *screen)
{
    int x0 = screen->frame_x;
    int y0 = screen->frame_y;
    int width = screen->frame_width;
    int height = (screen->row_count + 2) * TOOLKIT_MENU_ROW_PITCH + 8;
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
                                                  width, height, 1, 0);
    if (!container)
        return 0;
    if (!toolkit_menu_build_rows(container, screen))
        return 0;
    if (!toolkit_menu_build_text(container, "reversed title", screen->title, "", ""))
        return 0;
    return screen_task;
}

static void toolkit_menu_pick_screen_ids(void)
{
    static int chosen;
    if (chosen)
        return;
    int root = 0, overlay = 0, console = 0;
    for (int id = TOOLKIT_MENU_SCREEN_ID_MIN; id <= TOOLKIT_MENU_SCREEN_ID_MAX && !root; id++)
        if (!Task_FindById(id))
            root = id;
    for (int id = TOOLKIT_MENU_SCREEN_ID_MAX; id >= TOOLKIT_MENU_SCREEN_ID_MIN; id--) {
        if (id == root || Task_FindById(id))
            continue;
        if (!overlay)
            overlay = id;
        else {
            console = id;
            break;
        }
    }
    if (root && overlay && console) {
        toolkit_menu_set_screen_ids(root, overlay, console);
        chosen = 1;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-menu: screen ids root %d overlay %d console %d", root, overlay,
                       console);
    }
}

/* Screen ids are chosen from a free range, but widgets need their own free
 * ids too: a row id that collides with a retail task maps our script lookups
 * to that other task. */
static void toolkit_menu_pick_widget_ids(void)
{
    int next = TOOLKIT_MENU_WIDGET_ID_MIN;
    int screen_ids[3] = { toolkit_menu_root_screen_id(), toolkit_menu_overlay_screen_id(),
                          toolkit_menu_console_screen_id() };
    for (int screen_index = 0; screen_index < 3; screen_index++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_ids[screen_index]);
        if (!screen)
            continue;
        for (int row_index = 0; row_index < screen->row_count; row_index++) {
            while (next <= TOOLKIT_MENU_WIDGET_ID_MAX && Task_FindById(next) != NULL)
                next++;
            if (next > TOOLKIT_MENU_WIDGET_ID_MAX) {
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "toolkit-menu: no free widget id left");
                return;
            }
            screen->rows[row_index].widget_id = next++;
        }
    }
}

typedef struct ToolkitMenuStringNode {
    char key[0x40];
    char text[0x44];
    uint32_t next;
} ToolkitMenuStringNode;

static void toolkit_menu_register_string(uint32_t manager, const char *label)
{
    if (!manager || !label || !*label)
        return;
    uint32_t node_address = toolkit_menu_pool_alloc((uint32_t)sizeof(ToolkitMenuStringNode));
    if (!node_address)
        return;
    ToolkitMenuStringNode *node = (ToolkitMenuStringNode *)igi_ptr((uintptr_t)node_address);
    snprintf(node->key, sizeof node->key, "RM:%s", label);
    snprintf(node->text, sizeof node->text, "%s", label);
    ToolkitMenuManagerView *view = toolkit_menu_manager_view(manager);
    node->next = view->string_list;
    view->string_list = node_address;
}

static void toolkit_menu_register_strings(uint32_t manager, const ToolkitMenuScreen *screen)
{
    if (!screen)
        return;
    toolkit_menu_register_string(manager, screen->title);
    for (int index = 0; index < screen->row_count; index++)
        toolkit_menu_register_string(manager, screen->rows[index].label);
}

static int toolkit_menu_ensure_script(uint32_t manager)
{
    toolkit_menu_pick_screen_ids();
    toolkit_menu_pick_widget_ids();
    if (!manager)
        return 0;
    if (toolkit_menu_bound_manager == manager && toolkit_menu_script_ready)
        return 1;
    if (!toolkit_menu_register_callbacks())
        return 0;
    toolkit_menu_expression_used = 0;
    toolkit_menu_build_manager = manager;
    int screen_ids[3] = { toolkit_menu_root_screen_id(), toolkit_menu_overlay_screen_id(),
                          toolkit_menu_console_screen_id() };
    for (int index = 0; index < 3; index++) {
        int screen_id = screen_ids[index];
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
        if (!screen)
            continue;
        uint32_t built = toolkit_menu_build_screen(screen);
        if (!built) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: screen %d could not be built", screen_id);
            return 0;
        }
    }
    if (!toolkit_menu_task_by_id(toolkit_menu_root_screen_id())) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-menu: Task_New created no screen task for %d",
                       toolkit_menu_root_screen_id());
        return 0;
    }
    for (int index = 0; index < 3; index++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_ids[index]);
        if (screen)
            toolkit_menu_register_strings(manager, screen);
    }
    toolkit_menu_bound_manager = manager;
    toolkit_menu_script_ready = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: menu screens built in the game MenuManager");
    return 1;
}

/* ---- page refresh and player tracking ------------------------------------ */

static void toolkit_menu_refresh_lists(int screen_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return;
    for (int index = 0; index < screen->row_count; index++) {
        if (screen->rows[index].kind != TOOLKIT_MENU_ROW_LIST)
            continue;
        uint32_t list_box = toolkit_menu_task_by_id(screen->rows[index].widget_id);
        if (!list_box || !toolkit_menu_guest_ok(list_box, sizeof(ToolkitMenuWindowView)))
            continue;
        ToolkitMenuWindowView *list_view = toolkit_menu_window_view(list_box);
        if (!toolkit_menu_list_box_type || list_view->task.type != toolkit_menu_list_box_type)
            continue;
        ListBox_Layout((void *)(uintptr_t)list_box);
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

void toolkit_menu_init(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_script_ready = 0;
    toolkit_menu_callbacks_registered = 0;
    toolkit_menu_bound_manager = 0;
    toolkit_menu_pending_screen = 0;
    toolkit_menu_pending_close = 0;
    toolkit_menu_tick_since_refresh = 0;
    toolkit_menu_last_screen = 0;
    toolkit_menu_driving = 0;
    toolkit_menu_drive_at = 0;
    toolkit_menu_pause_owned = 0;
}

uint8_t toolkit_menu_key_dik(void)
{
    return rt_config_function_key_dik(g_rt_config.toolkit_menu_key, "F8");
}

int toolkit_menu_handle_key(uint8_t dik, int down)
{
    if (!down || !toolkit_enabled())
        return 0;
    int active = toolkit_menu_active_screen();
    int ours = active == toolkit_menu_root_screen_id() || active == toolkit_menu_overlay_screen_id() ||
               active == toolkit_menu_console_screen_id();
    if (dik == 0x01u && ours) {
        toolkit_menu_pending_close = 1;
        return 1;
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
        return 1;
    }
    if (toolkit_overlay_enabled() && dik == toolkit_overlay_key_dik()) {
        if (!ours)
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

void toolkit_menu_tick(void)
{
    if (!toolkit_enabled() || !g_mem)
        return;
    if (toolkit_menu_pending_screen || toolkit_menu_pending_close) {
        uint32_t manager = toolkit_menu_live_manager();
        if (manager && toolkit_menu_bound_manager && toolkit_menu_bound_manager != manager)
            toolkit_menu_script_ready = 0;
        if (toolkit_menu_pending_screen && manager) {
            uint32_t manager_state = (uint32_t)toolkit_menu_manager_view(manager)->state;
            int active_screen = toolkit_menu_screen_of_manager(manager);
            int ours = active_screen == toolkit_menu_root_screen_id() ||
                       active_screen == toolkit_menu_overlay_screen_id() ||
                       active_screen == toolkit_menu_console_screen_id();
            /* Open from idle; switch from one of our own active pages through
             * the in-menu transition.  During a cutscene the manager sits in a
             * state that does not tick, so keep the request pending. */
            if (manager_state == 2u && !ours)
                toolkit_menu_leave(toolkit_menu_screen_of_manager(manager), 9);
            if (manager_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE ||
                (manager_state == 2u && ours) || manager_state == 2u) {
                if (!toolkit_menu_ensure_script(manager))
                    return;
                int screen_id = toolkit_menu_resolve_screen_id(toolkit_menu_pending_screen);
                toolkit_menu_pending_screen = 0;
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: open screen %d",
                               screen_id);
                toolkit_menu_update_frame_rate();
                int opened = manager_state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE
                                 ? toolkit_menu_request(screen_id)
                                 : toolkit_menu_switch_screen(screen_id);
                if (opened) {
                    MenuManager_DisableInput((MenuManager *)(uintptr_t)manager);
                    toolkit_menu_driving = 1;
                    toolkit_menu_drive_at = 0;
                    toolkit_menu_set_game_paused(1);
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                                   "toolkit-menu: screen %d requested", screen_id);
                } else {
                    rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                                   "toolkit-menu: screen %d could not be requested", screen_id);
                }
            }
        }
        if (toolkit_menu_pending_close && manager) {
            toolkit_menu_pending_close = 0;
            if (toolkit_menu_leave(TOOLKIT_MENU_IN_GAME_SCREEN_ID, 9)) {
                MenuManager_EnableInput((MenuManager *)(uintptr_t)manager);
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: closed");
            }
        }
    }
    if (toolkit_menu_driving && toolkit_menu_bound_manager) {
        uint32_t manager = toolkit_menu_bound_manager;
        uint32_t state = (uint32_t)toolkit_menu_manager_view(manager)->state;
        if (state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE && !toolkit_menu_pending_screen &&
            !toolkit_menu_pending_close) {
            toolkit_menu_driving = 0;
        } else {
            uint32_t now = win32_tick_count();
            if (toolkit_menu_drive_at == 0 || now - toolkit_menu_drive_at >= 16u) {
                toolkit_menu_drive_at = now;
                uint32_t run_arguments[1] = { manager };
                toolkit_menu_call_symbol("MenuManager_Run", 1, run_arguments);
            }
        }
    }
    if (!toolkit_menu_script_ready || !toolkit_menu_bound_manager)
        return;

    int active = toolkit_menu_screen_of_manager(toolkit_menu_bound_manager);
    int ours_active = active == toolkit_menu_root_screen_id() ||
                      active == toolkit_menu_overlay_screen_id() ||
                      active == toolkit_menu_console_screen_id();
    if (ours_active)
        toolkit_menu_set_game_paused(1);
    else if (toolkit_menu_pause_owned)
        toolkit_menu_set_game_paused(0);
    if (active == toolkit_menu_console_screen_id() && active != toolkit_menu_last_screen)
        toolkit_menu_focus_console_input();
    toolkit_menu_last_screen = active;
    if ((active == toolkit_menu_root_screen_id() || active == toolkit_menu_overlay_screen_id() ||
         active == toolkit_menu_console_screen_id()) &&
        toolkit_menu_has_list(active)) {
        toolkit_menu_update_frame_rate();
        toolkit_menu_refresh_lists(active);
        toolkit_menu_tick_since_refresh++;
    } else {
        toolkit_menu_tick_since_refresh = 0;
    }
}
