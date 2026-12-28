/* Reversed Mods - Code below here updated to add mods to original game: live MenuManager bridge.
 *
 * Host bridge between the Reversed Mods menu model and the game's own menu
 * system.  The screen tasks are the QSC task shape from project-igi-mod-base
 * (src/ui/menu_script.cpp and src/mod_base/menu_host.cpp: Task_RunScript with
 * the live MenuManager as parent, Task_Broadcast(Param_GetChangedEvent) to
 * bind the screen expressions, MenuManager_RequestScreen/LeaveMenus to switch
 * pages); the menu cursor and widget layout follow project-igi-dev
 * (runtime/src/igi_fixes.c: widget array at window+0x3C, count at +0xBC,
 * cursor at +0x27CC; runtime/src/igi_controls.c: menu_text / show_row).
 *
 * Every native is reached through guest_call() from the live Ctx, so the
 * recovered C11 bodies stay the only implementation of the game behaviour.
 */
#include "toolkit_menu.h"
#include "toolkit.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"
#include "runtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Recovered native addresses (symbols/symbols.tsv). */
#define TOOLKIT_MENU_ADDRESS_GAME_SET_PAUSED 0x00416D60u
#define TOOLKIT_MENU_ADDRESS_FLOW_GET_FPS 0x00402870u
#define TOOLKIT_MENU_ADDRESS_TASK_FIND_CHILD 0x00401BE0u
#define TOOLKIT_MENU_ADDRESS_TASK_FIND_BY_ID 0x004F1030u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_GET_TYPE 0x00418AF0u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_REQUEST_SCREEN 0x004174A0u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_LEAVE_MENUS 0x00417790u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_FOCUS_ITEM 0x00418FE0u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_ENABLE_INPUT 0x004190C0u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_DISABLE_INPUT 0x004190B0u
#define TOOLKIT_MENU_ADDRESS_MENU_MANAGER_ACTIVATE 0x00418A80u
#define TOOLKIT_MENU_ADDRESS_TASK_RUN_SCRIPT 0x004F0CF0u
#define TOOLKIT_MENU_ADDRESS_TASK_BROADCAST 0x00401D80u
#define TOOLKIT_MENU_ADDRESS_PARAM_GET_CHANGED_EVENT 0x004F1A70u
#define TOOLKIT_MENU_ADDRESS_SCRIPT_REGISTER_FUNCTION 0x004B8890u
#define TOOLKIT_MENU_ADDRESS_SCRIPT_REGISTER_INT_FUNCTION 0x004B88C0u
#define TOOLKIT_MENU_ADDRESS_SCRIPT_GET_ARG_INT 0x004B8A20u
#define TOOLKIT_MENU_ADDRESS_SCRIPT_GET_ARG_STRING 0x004B8A80u
#define TOOLKIT_MENU_ADDRESS_LIST_BOX_ADD_ITEM 0x0041F2D0u
#define TOOLKIT_MENU_ADDRESS_LIST_BOX_LAYOUT 0x0041F030u

#define TOOLKIT_MENU_GAME_POINTER_SLOT 0x0057BABCu
#define TOOLKIT_MENU_GAME_ROOT_OFFSET 0x44u
#define TOOLKIT_MENU_GAME_PLAYER_TABLE_OFFSET 0xC0u
#define TOOLKIT_MENU_MENU_MANAGER_SCREEN_OFFSET 0x20u
#define TOOLKIT_MENU_MENU_MANAGER_STATE_OFFSET 0x28u
#define TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE 9u
#define TOOLKIT_MENU_HUMAN_POSITION_X 0x20u
#define TOOLKIT_MENU_HUMAN_POSITION_Y 0x28u
#define TOOLKIT_MENU_HUMAN_POSITION_Z 0x30u
#define TOOLKIT_MENU_POSITION_SCALE 4096.0

#define TOOLKIT_MENU_GUEST_BLOCK_SIZE 512u
#define TOOLKIT_MENU_GUEST_STRING_SIZE 256u
#define TOOLKIT_MENU_REFRESH_MS 250u

static uint32_t toolkit_menu_guest_block;
static uint32_t toolkit_menu_guest_string;
static int toolkit_menu_script_ready;
static int toolkit_menu_callbacks_registered;
static uint32_t toolkit_menu_bound_manager;
static uint32_t toolkit_menu_tracked_player;
static int toolkit_menu_pending_screen;
static int toolkit_menu_pending_close;
static int toolkit_menu_refresh_widget;

static int toolkit_menu_guest_ok(uint32_t address, uint32_t length)
{
    return g_mem && address >= GUEST_NULL_GUARD && address <= g_guest_mem_size &&
           length <= g_guest_mem_size - address;
}

static uint32_t toolkit_menu_guest_u32(uint32_t address)
{
    if (!toolkit_menu_guest_ok(address, 4u))
        return 0;
    uint32_t value;
    memcpy(&value, g_mem + address, sizeof value);
    return value;
}

static double toolkit_menu_guest_f64(uint32_t address)
{
    if (!toolkit_menu_guest_ok(address, 8u))
        return 0.0;
    double value;
    memcpy(&value, g_mem + address, sizeof value);
    return value;
}

static uint32_t toolkit_menu_guest_block_alloc(void)
{
    if (!toolkit_menu_guest_block)
        toolkit_menu_guest_block = scratch_alloc_permanent(TOOLKIT_MENU_GUEST_BLOCK_SIZE, 4);
    if (toolkit_menu_guest_block && toolkit_menu_guest_ok(toolkit_menu_guest_block,
                                                          TOOLKIT_MENU_GUEST_BLOCK_SIZE))
        return toolkit_menu_guest_block;
    return 0;
}

static uint32_t toolkit_menu_guest_string_alloc(const char *text)
{
    if (!toolkit_menu_guest_string)
        toolkit_menu_guest_string = scratch_alloc_permanent(TOOLKIT_MENU_GUEST_STRING_SIZE, 1);
    if (!toolkit_menu_guest_string ||
        !toolkit_menu_guest_ok(toolkit_menu_guest_string, TOOLKIT_MENU_GUEST_STRING_SIZE))
        return 0;
    snprintf((char *)(g_mem + toolkit_menu_guest_string), TOOLKIT_MENU_GUEST_STRING_SIZE, "%s",
             text ? text : "");
    return toolkit_menu_guest_string;
}

static uint32_t toolkit_menu_call(Ctx *context, uint32_t address, int argument_count,
                                  const uint32_t *arguments)
{
    if (!context || !address)
        return 0;
    return guest_call(context, address, argument_count, arguments);
}

static int toolkit_menu_script_arg_int(Ctx *context, uint32_t script_args, int index)
{
    uint32_t arguments[2] = { script_args, (uint32_t)index };
    return (int)toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_SCRIPT_GET_ARG_INT, 2, arguments);
}

static int toolkit_menu_script_arg_string(Ctx *context, uint32_t script_args, int index,
                                          char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    if (!context || !script_args)
        return 0;
    uint32_t buffer = toolkit_menu_guest_string_alloc("");
    if (!buffer)
        return 0;
    uint32_t arguments[4] = { script_args, (uint32_t)index, buffer, (uint32_t)size };
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_SCRIPT_GET_ARG_STRING, 4, arguments);
    snprintf(out, size, "%s", (const char *)(g_mem + buffer));
    return 1;
}

/* ---- live game lookups --------------------------------------------------- */

static uint32_t toolkit_menu_live_manager(Ctx *context)
{
    uint32_t game = toolkit_menu_guest_u32(TOOLKIT_MENU_GAME_POINTER_SLOT);
    if (!game)
        return 0;
    uint32_t root = toolkit_menu_guest_u32(game + TOOLKIT_MENU_GAME_ROOT_OFFSET);
    if (!root)
        return 0;
    uint32_t manager_type = toolkit_menu_call(context,
                                              TOOLKIT_MENU_ADDRESS_MENU_MANAGER_GET_TYPE, 0, NULL);
    if (!manager_type)
        return 0;
    uint32_t arguments[2] = { root, manager_type };
    return toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_FIND_CHILD, 2, arguments);
}

static uint32_t toolkit_menu_task_by_id(Ctx *context, int task_id)
{
    uint32_t arguments[1] = { (uint32_t)task_id };
    return toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_FIND_BY_ID, 1, arguments);
}

/* ---- synthetic ScriptArgs for the MenuManager command natives ------------ */

/* Expr_EvalInt reads an integer expression from byte 0 = 1, byte 1 = 0 and the
 * value at +8 (src/script/Expr_EvalInt.c); Script_GetArgInt's non-QVM branch
 * walks an array of those pointers when args+4 is zero. */
static void toolkit_menu_write_int_expr(uint32_t expression, int value)
{
    if (!toolkit_menu_guest_ok(expression, 40u))
        return;
    memset(g_mem + expression, 0, 40u);
    g_mem[expression] = 1;
    g_mem[expression + 1] = 0;
    memcpy(g_mem + expression + 8, &value, sizeof value);
}

static uint32_t toolkit_menu_build_script_args(int first, int second)
{
    uint32_t block = toolkit_menu_guest_block_alloc();
    if (!block)
        return 0;
    memset(g_mem + block, 0, 256u);
    uint32_t expression_zero = block;
    uint32_t expression_one = block + 40u;
    uint32_t script_args = block + 128u;
    uint32_t argument_list = block + 160u;
    toolkit_menu_write_int_expr(expression_zero, first);
    toolkit_menu_write_int_expr(expression_one, second);
    memcpy(g_mem + argument_list, &expression_zero, 4);
    memcpy(g_mem + argument_list + 4, &expression_one, 4);
    int count = 2;
    int zero = 0;
    memcpy(g_mem + script_args, &count, 4);
    memcpy(g_mem + script_args + 4, &zero, 4);
    memcpy(g_mem + script_args + 8, &argument_list, 4);
    return script_args;
}

static uint32_t toolkit_menu_script_value_out(void)
{
    uint32_t block = toolkit_menu_guest_block_alloc();
    return block ? block + 192u : 0;
}

int toolkit_menu_request(int screen_id)
{
    Ctx *context = rt_current_ctx();
    uint32_t manager = toolkit_menu_live_manager(context);
    if (!manager || screen_id <= 0)
        return 0;
    uint32_t script_args = toolkit_menu_build_script_args(screen_id, 0);
    uint32_t result = toolkit_menu_script_value_out();
    if (!script_args || !result)
        return 0;
    uint32_t arguments[3] = { result, manager, script_args };
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-menu: request screen %d on manager %08X state %u", screen_id, manager,
                   toolkit_menu_guest_u32(manager + TOOLKIT_MENU_MENU_MANAGER_STATE_OFFSET));
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_MENU_MANAGER_REQUEST_SCREEN, 3, arguments);
    uint32_t paused_arguments[1] = { 1u };
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_GAME_SET_PAUSED, 1, paused_arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-menu: requested screen %d (state %u screen %u)", screen_id,
                   toolkit_menu_guest_u32(manager + TOOLKIT_MENU_MENU_MANAGER_STATE_OFFSET),
                   toolkit_menu_guest_u32(manager + TOOLKIT_MENU_MENU_MANAGER_SCREEN_OFFSET));
    toolkit_menu_refresh_widget = 0;
    return 1;
}

int toolkit_menu_leave(int return_screen_id, int reason)
{
    Ctx *context = rt_current_ctx();
    uint32_t manager = toolkit_menu_live_manager(context);
    if (!manager)
        return 0;
    uint32_t script_args = toolkit_menu_build_script_args(return_screen_id, reason);
    uint32_t result = toolkit_menu_script_value_out();
    if (!script_args || !result)
        return 0;
    uint32_t arguments[3] = { result, manager, script_args };
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_MENU_MANAGER_LEAVE_MENUS, 3, arguments);
    toolkit_menu_refresh_widget = 0;
    return 1;
}

static int toolkit_menu_screen_of_manager(uint32_t manager)
{
    if (!manager)
        return 0;
    uint32_t state = toolkit_menu_guest_u32(manager + TOOLKIT_MENU_MENU_MANAGER_STATE_OFFSET);
    if (state == TOOLKIT_MENU_MENU_MANAGER_IDLE_STATE)
        return 0;
    return (int)toolkit_menu_guest_u32(manager + TOOLKIT_MENU_MENU_MANAGER_SCREEN_OFFSET);
}

int toolkit_menu_active_screen(void)
{
    if (toolkit_menu_bound_manager)
        return toolkit_menu_screen_of_manager(toolkit_menu_bound_manager);
    Ctx *context = rt_current_ctx();
    return toolkit_menu_screen_of_manager(toolkit_menu_live_manager(context));
}

/* ---- script callback functions (registered with the game script engine) --- */

static void toolkit_menu_write_script_result(uint32_t out_address, int value)
{
    if (!toolkit_menu_guest_ok(out_address, 24u))
        return;
    memset(g_mem + out_address, 0, 24u);
    memcpy(g_mem + out_address, &value, 4);
    double real_value = (double)value;
    memcpy(g_mem + out_address + 8, &real_value, 8);
    uint32_t empty_text = toolkit_menu_guest_string_alloc("");
    memcpy(g_mem + out_address + 16, &empty_text, 4);
}

/* GuestFn convention: a cdecl script handler pops only its return address;
 * the QVM caller cleans the pushed arguments. */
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
    (void)data;
    int action_id = toolkit_menu_script_arg_int(context, args, 0);
    toolkit_menu_epilog(context, out, toolkit_menu_run_action(action_id));
}

static void toolkit_menu_script_get_toggle(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    int toggle_id = toolkit_menu_script_arg_int(context, args, 0);
    toolkit_menu_epilog(context, out, toolkit_menu_toggle_value(toggle_id));
}

static void toolkit_menu_script_set_toggle(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    int toggle_id = toolkit_menu_script_arg_int(context, args, 0);
    int enabled = toolkit_menu_script_arg_int(context, args, 1);
    toolkit_menu_epilog(context, out, toolkit_menu_set_toggle(toggle_id, enabled));
}

typedef struct ToolkitMenuAddItemContext {
    Ctx *context;
    uint32_t guest_buffer;
} ToolkitMenuAddItemContext;

static void toolkit_menu_add_list_item(void *user_context, const char *label, int id)
{
    ToolkitMenuAddItemContext *item_context = (ToolkitMenuAddItemContext *)user_context;
    if (!item_context || !item_context->context || !label)
        return;
    uint32_t guest_text = toolkit_menu_guest_string_alloc(label);
    if (!guest_text)
        return;
    uint32_t arguments[2] = { guest_text, (uint32_t)id };
    toolkit_menu_call(item_context->context, TOOLKIT_MENU_ADDRESS_LIST_BOX_ADD_ITEM, 2,
                      arguments);
}

static void toolkit_menu_script_fill_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    int list_id = toolkit_menu_script_arg_int(context, args, 0);
    ToolkitMenuAddItemContext item_context = { context, 0 };
    toolkit_menu_fill_list(list_id, toolkit_menu_add_list_item, &item_context);
    toolkit_menu_epilog(context, out, 1);
}

static void toolkit_menu_script_get_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    int list_id = toolkit_menu_script_arg_int(context, args, 0);
    (void)list_id;
    toolkit_menu_epilog(context, out, 0);
}

static void toolkit_menu_script_set_list(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    toolkit_menu_epilog(context, out, 0);
}

static void toolkit_menu_script_submit_input(Ctx *context)
{
    uint32_t out, data, args;
    toolkit_menu_prolog(context, &out, &data, &args);
    (void)data;
    int input_id = toolkit_menu_script_arg_int(context, args, 0);
    char line[TOOLKIT_CONSOLE_INPUT_CHARS];
    toolkit_menu_script_arg_string(context, args, 1, line, sizeof(line));
    int result = 0;
    if (input_id == TOOLKIT_MENU_INPUT_CONSOLE) {
        result = toolkit_console_submit_line(line);
        toolkit_menu_refresh_widget = 0;   /* the next tick re-lays out the list */
    }
    toolkit_menu_epilog(context, out, result >= 0 ? 1 : 0);
}

static int toolkit_menu_register_callbacks(void)
{
    if (toolkit_menu_callbacks_registered)
        return 1;
    Ctx *context = rt_current_ctx();
    if (!context)
        return 0;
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
        { "IGI_RM_SubmitInput", toolkit_menu_script_submit_input, 2u, 0 },
    };
    for (size_t index = 0; index < sizeof(callbacks) / sizeof(callbacks[0]); index++) {
        uint32_t name_address = scratch_strdup_permanent(callbacks[index].name);
        uint32_t thunk = thunk_register(callbacks[index].handler, callbacks[index].name);
        if (!name_address || !thunk)
            return 0;
        uint32_t arguments[4] = { name_address, thunk, 0u, callbacks[index].argument_count };
        toolkit_menu_call(context,
                          callbacks[index].int_function
                              ? TOOLKIT_MENU_ADDRESS_SCRIPT_REGISTER_INT_FUNCTION
                              : TOOLKIT_MENU_ADDRESS_SCRIPT_REGISTER_FUNCTION,
                          4, arguments);
    }
    toolkit_menu_callbacks_registered = 1;
    return 1;
}

/* ---- C menu construction ------------------------------------------------ */

#define TOOLKIT_MENU_ADDRESS_TASK_NEW 0x004F0780u
#define TOOLKIT_MENU_ADDRESS_TASK_TYPE_FIND 0x00401A70u
#define TOOLKIT_MENU_ADDRESS_TASK_FIND_LAST_CHILD 0x00401C10u
#define TOOLKIT_MENU_TASK_NEW_ALLOWED 0x0054DD16u
#define TOOLKIT_MENU_ROW_HEIGHT 25
#define TOOLKIT_MENU_ROW_SPACING 4
#define TOOLKIT_MENU_ROW_PITCH (TOOLKIT_MENU_ROW_HEIGHT + TOOLKIT_MENU_ROW_SPACING)
#define TOOLKIT_MENU_FONT "font3.fnt"
#define TOOLKIT_MENU_LIST_FONT "font1.fnt"
#define TOOLKIT_MENU_EXPRESSION_BYTES 40u
#define TOOLKIT_MENU_EXPRESSION_POOL 65536u

static uint32_t toolkit_menu_expression_pool;
static uint32_t toolkit_menu_expression_used;
static uint32_t toolkit_menu_build_manager;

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
    memset(g_mem + address, 0, size);
    return address;
}

static uint32_t toolkit_menu_pool_string(const char *text)
{
    uint32_t length = (uint32_t)strlen(text ? text : "") + 1u;
    uint32_t address = toolkit_menu_pool_alloc(length);
    if (address)
        snprintf((char *)(g_mem + address), length, "%s", text ? text : "");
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
    g_mem[expression] = 1;
    memcpy(g_mem + expression + 8, &value, sizeof value);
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
    g_mem[expression] = 2;
    memcpy(g_mem + expression + 8, &pointer, sizeof pointer);
    return expression;
}

static uint32_t toolkit_menu_expressions_args(const uint32_t *expressions, int count)
{
    uint32_t array = toolkit_menu_pool_alloc((uint32_t)count * 4u);
    uint32_t args = toolkit_menu_pool_alloc(16u);
    if (!array || !args)
        return 0;
    memcpy(g_mem + array, expressions, (size_t)count * 4u);
    int arg_count = count;
    memcpy(g_mem + args, &arg_count, sizeof arg_count);
    memcpy(g_mem + args + 8, &array, sizeof array);
    return args;
}

/* Task_New reads the id, type name and debug name from arg indices 0-2 and the
 * widget parameters from the widget's ParamTable through Expr evaluation. */
static uint32_t toolkit_menu_task_new(Ctx *context, uint32_t parent, int task_id,
                                      const char *type_name, const uint32_t *parameters,
                                      int parameter_count)
{
    uint32_t expressions[64];
    if (parameter_count > 60)
        return 0;
    expressions[0] = toolkit_menu_expression_int(task_id);
    expressions[1] = toolkit_menu_expression_string(type_name);
    expressions[2] = toolkit_menu_expression_string("");
    for (int index = 0; index < parameter_count; index++)
        expressions[3 + index] = parameters[index];
    for (int index = 0; index < parameter_count + 3; index++)
        if (!expressions[index])
            return 0;
    uint32_t args = toolkit_menu_expressions_args(expressions, parameter_count + 3);
    uint32_t out = toolkit_menu_pool_alloc(64u);
    if (!args || !out)
        return 0;
    if (toolkit_menu_guest_ok(TOOLKIT_MENU_TASK_NEW_ALLOWED, 1u))
        g_mem[TOOLKIT_MENU_TASK_NEW_ALLOWED] = 1;
    uint32_t arguments[3] = { out, parent, args };
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_NEW, 3, arguments);
    uint32_t task = 0;
    if (task_id >= 0) {
        task = toolkit_menu_task_by_id(context, task_id);
    } else {
        uint32_t name_address = toolkit_menu_pool_string(type_name);
        if (!name_address)
            return 0;
        uint32_t name_arguments[1] = { name_address };
        uint32_t type = toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_TYPE_FIND, 1,
                                          name_arguments) & 0xffffu;
        if (!type)
            return 0;
        uint32_t lookup[2] = { parent, type };
        task = toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_FIND_LAST_CHILD, 2, lookup);
    }
    /* The create handler binds the owning MenuManager at +0x44 only when the
     * task was created with a null argument; Task_New_004F0780 passes the
     * ScriptArgs there, so bind the live manager explicitly. */
    if (task && toolkit_menu_build_manager && toolkit_menu_guest_ok(task + 0x44u, 4u))
        memcpy(g_mem + task + 0x44u, &toolkit_menu_build_manager, 4u);
    return task;
}

static void toolkit_menu_task_changed(Ctx *context, uint32_t task)
{
    if (!task)
        return;
    uint32_t changed_event = toolkit_menu_call(context,
                                               TOOLKIT_MENU_ADDRESS_PARAM_GET_CHANGED_EVENT, 0,
                                               NULL);
    uint32_t block = toolkit_menu_guest_block_alloc();
    if (block)
        g_mem[block + 200] = 1;
    uint32_t arguments[3] = { task, changed_event & 0xFFu, block ? block + 200u : 0u };
    toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_TASK_BROADCAST, 3, arguments);
}

static void toolkit_menu_row_script(const ToolkitMenuRow *row, char *buffer, size_t size)
{
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE)
        snprintf(buffer, size, "IGI_RM_Action(%d)", TOOLKIT_MENU_ACTION_TOGGLE_BASE + row->identifier);
    else if (row->kind == TOOLKIT_MENU_ROW_ACTION)
        toolkit_menu_action_script(row->identifier, buffer, size);
    else
        snprintf(buffer, size, "IGI_RM_Action(%d)",
                 row->kind == TOOLKIT_MENU_ROW_LIST ? TOOLKIT_MENU_ACTION_OPEN_OVERLAY
                                                    : TOOLKIT_MENU_ACTION_TELEPORT);
}

static uint32_t toolkit_menu_build_text(Ctx *context, uint32_t parent, const char *label,
                                        const char *click_script)
{
    uint32_t parameters[5] = {
        toolkit_menu_expression_string(label),
        toolkit_menu_expression_string(TOOLKIT_MENU_FONT),
        toolkit_menu_expression_int(2),
        toolkit_menu_expression_string(click_script),
        toolkit_menu_expression_string("")
    };
    for (int index = 0; index < 5; index++)
        if (!parameters[index])
            return 0;
    return toolkit_menu_task_new(context, parent, -1, "MenuText", parameters, 5);
}

static uint32_t toolkit_menu_build_row(Ctx *context, uint32_t screen_task, const ToolkitMenuScreen *screen,
                                       const ToolkitMenuRow *row, int row_index)
{
    char script[192];
    toolkit_menu_row_script(row, script, sizeof(script));
    int x = screen->frame_x;
    int y = screen->frame_y + TOOLKIT_MENU_ROW_PITCH * (row_index + 1);
    int selectable = row->kind == TOOLKIT_MENU_ROW_TOGGLE || row->kind == TOOLKIT_MENU_ROW_LIST ||
                     row->kind == TOOLKIT_MENU_ROW_INPUT;
    uint32_t parameters[9] = {
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_int(x),
        toolkit_menu_expression_int(y),
        toolkit_menu_expression_int(screen->frame_width),
        toolkit_menu_expression_int(TOOLKIT_MENU_ROW_HEIGHT),
        toolkit_menu_expression_int(8),
        toolkit_menu_expression_int(20),
        toolkit_menu_expression_int(4),
        toolkit_menu_expression_int(selectable)
    };
    for (int index = 0; index < 9; index++)
        if (!parameters[index])
            return 0;
    uint32_t frame = toolkit_menu_task_new(context, screen_task, -1, "MenuFrame", parameters, 9);
    if (!frame)
        return 0;
    toolkit_menu_task_changed(context, frame);
    uint32_t text = toolkit_menu_build_text(context, frame, row->label, script);
    if (!text)
        return 0;
    toolkit_menu_task_changed(context, text);
    if (row->kind == TOOLKIT_MENU_ROW_TOGGLE) {
        char get_script[64];
        char set_script[96];
        snprintf(get_script, sizeof(get_script), "IGI_RM_GetToggle(%d)", row->identifier);
        snprintf(set_script, sizeof(set_script), "IGI_RM_SetToggle(%d,this.isOn)", row->identifier);
        uint32_t toggle_parameters[2] = { toolkit_menu_expression_string(get_script),
                                          toolkit_menu_expression_string(set_script) };
        uint32_t toggle = toolkit_menu_task_new(context, frame, row->widget_id, "ToggleBox",
                                                toggle_parameters, 2);
        toolkit_menu_task_changed(context, toggle);
    } else if (row->kind == TOOLKIT_MENU_ROW_LIST) {
        char fill_script[64];
        char set_script[96];
        snprintf(fill_script, sizeof(fill_script), "IGI_RM_FillList(%d)", row->identifier);
        snprintf(set_script, sizeof(set_script), "IGI_RM_SetList(%d,this.nActiveID)",
                 row->identifier);
        uint32_t list_parameters[7] = {
            toolkit_menu_expression_string("slide"),
            toolkit_menu_expression_string(TOOLKIT_MENU_LIST_FONT),
            toolkit_menu_expression_int(140),
            toolkit_menu_expression_string(fill_script),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(set_script),
            toolkit_menu_expression_string(set_script)
        };
        uint32_t list_box = toolkit_menu_task_new(context, frame, row->widget_id, "ListBox",
                                                  list_parameters, 7);
        toolkit_menu_task_changed(context, list_box);
    } else if (row->kind == TOOLKIT_MENU_ROW_INPUT) {
        char submit_script[96];
        snprintf(submit_script, sizeof(submit_script), "IGI_RM_SubmitInput(%d,this.zData)",
                 row->identifier);
        uint32_t input_parameters[6] = {
            toolkit_menu_expression_int(240),
            toolkit_menu_expression_int(64),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(""),
            toolkit_menu_expression_string(submit_script),
            toolkit_menu_expression_int(0)
        };
        uint32_t input_box = toolkit_menu_task_new(context, frame, row->widget_id, "InputBox",
                                                   input_parameters, 6);
        toolkit_menu_task_changed(context, input_box);
    }
    return 1;
}

static uint32_t toolkit_menu_build_screen(Ctx *context, uint32_t manager,
                                          const ToolkitMenuScreen *screen)
{
    char escape_script[192];
    toolkit_menu_action_script(TOOLKIT_MENU_ACTION_RESUME, escape_script, sizeof(escape_script));
    int x0 = screen->frame_x;
    int y0 = screen->frame_y;
    int height = (screen->row_count + 2) * TOOLKIT_MENU_ROW_PITCH + 8;
    uint32_t parameters[8] = {
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_int(x0),
        toolkit_menu_expression_int(y0),
        toolkit_menu_expression_int(x0 + screen->frame_width),
        toolkit_menu_expression_int(y0 + height),
        toolkit_menu_expression_string(escape_script),
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_string("")
    };
    for (int index = 0; index < 8; index++)
        if (!parameters[index])
            return 0;
    uint32_t screen_task = toolkit_menu_task_new(context, manager, screen->screen_id,
                                                 "MenuScreen", parameters, 8);
    if (!screen_task)
        return 0;
    toolkit_menu_task_changed(context, screen_task);
    uint32_t title_parameters[9] = {
        toolkit_menu_expression_string(""),
        toolkit_menu_expression_int(x0),
        toolkit_menu_expression_int(y0),
        toolkit_menu_expression_int(screen->frame_width),
        toolkit_menu_expression_int(height),
        toolkit_menu_expression_int(1),
        toolkit_menu_expression_int(4),
        toolkit_menu_expression_int(4),
        toolkit_menu_expression_int(0)
    };
    uint32_t title_frame = toolkit_menu_task_new(context, screen_task, -1, "MenuFrame",
                                                 title_parameters, 9);
    if (title_frame) {
        toolkit_menu_task_changed(context, title_frame);
        uint32_t title = toolkit_menu_build_text(context, title_frame, screen->title, "");
        toolkit_menu_task_changed(context, title);
    }
    for (int index = 0; index < screen->row_count; index++)
        if (!toolkit_menu_build_row(context, screen_task, screen, &screen->rows[index], index)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: row %d on screen %d could not be created", index,
                           screen->screen_id);
            return 0;
        }
    return screen_task;
}

static int toolkit_menu_ensure_script(Ctx *context, uint32_t manager)
{
    if (!manager)
        return 0;
    if (toolkit_menu_bound_manager == manager && toolkit_menu_script_ready)
        return 1;
    if (!toolkit_menu_register_callbacks())
        return 0;
    toolkit_menu_expression_used = 0;
    toolkit_menu_build_manager = manager;
    for (int screen_id = TOOLKIT_MENU_ROOT_SCREEN_ID;
         screen_id <= TOOLKIT_MENU_CONSOLE_SCREEN_ID; screen_id++) {
        ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
        if (screen && !toolkit_menu_build_screen(context, manager, screen)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                           "toolkit-menu: screen %d could not be built", screen_id);
            return 0;
        }
    }
    if (!toolkit_menu_task_by_id(context, TOOLKIT_MENU_ROOT_SCREEN_ID)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "toolkit-menu: Task_New created no screen task for %d",
                       TOOLKIT_MENU_ROOT_SCREEN_ID);
        return 0;
    }
    toolkit_menu_bound_manager = manager;
    toolkit_menu_script_ready = 1;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-menu: menu screens built in the game MenuManager");
    return 1;
}

/* ---- page refresh and player tracking ------------------------------------ */

static void toolkit_menu_refresh_lists(Ctx *context, int screen_id)
{
    ToolkitMenuScreen *screen = toolkit_menu_find_screen(screen_id);
    if (!screen)
        return;
    for (int index = 0; index < screen->row_count; index++) {
        if (screen->rows[index].kind != TOOLKIT_MENU_ROW_LIST)
            continue;
        uint32_t list_box = toolkit_menu_task_by_id(context, screen->rows[index].widget_id);
        if (!list_box)
            continue;
        uint32_t arguments[1] = { list_box };
        toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_LIST_BOX_LAYOUT, 1, arguments);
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

static void toolkit_menu_track_player(void)
{
    uint32_t game = toolkit_menu_guest_u32(TOOLKIT_MENU_GAME_POINTER_SLOT);
    if (!game)
        return;
    uint32_t table = toolkit_menu_guest_u32(game + TOOLKIT_MENU_GAME_PLAYER_TABLE_OFFSET);
    if (!table)
        return;
    uint32_t player = toolkit_menu_guest_u32(table);
    if (!player) {
        toolkit_menu_tracked_player = 0;
        return;
    }
    if (player == toolkit_menu_tracked_player)
        return;
    double x = toolkit_menu_guest_f64(player + TOOLKIT_MENU_HUMAN_POSITION_X) /
               TOOLKIT_MENU_POSITION_SCALE;
    double y = toolkit_menu_guest_f64(player + TOOLKIT_MENU_HUMAN_POSITION_Y) /
               TOOLKIT_MENU_POSITION_SCALE;
    double z = toolkit_menu_guest_f64(player + TOOLKIT_MENU_HUMAN_POSITION_Z) /
               TOOLKIT_MENU_POSITION_SCALE;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z))
        return;
    toolkit_menu_tracked_player = player;
    toolkit_menu_set_teleport_target(x, y, z);
}

/* A frame counter ticks per menu tick; the clock feeds the refresh throttle
 * so a slow renderer still refreshes at the configured rate. */
static uint32_t toolkit_menu_tick_since_refresh;
static uint32_t toolkit_menu_refresh_countdown;

void toolkit_menu_init(void)
{
    toolkit_menu_reset();
    toolkit_menu_define_default_pages();
    toolkit_menu_script_ready = 0;
    toolkit_menu_callbacks_registered = 0;
    toolkit_menu_bound_manager = 0;
    toolkit_menu_tracked_player = 0;
    toolkit_menu_pending_screen = 0;
    toolkit_menu_pending_close = 0;
    toolkit_menu_refresh_widget = 0;
    toolkit_menu_tick_since_refresh = 0;
    toolkit_menu_refresh_countdown = 0;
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
    if (toolkit_menu_key_dik() && dik == toolkit_menu_key_dik()) {
        if (active >= TOOLKIT_MENU_ROOT_SCREEN_ID &&
            active <= TOOLKIT_MENU_CONSOLE_SCREEN_ID)
            toolkit_menu_pending_close = 1;
        else
            toolkit_menu_pending_screen = TOOLKIT_MENU_ROOT_SCREEN_ID;
        return 1;
    }
    if (toolkit_overlay_enabled() && dik == toolkit_overlay_key_dik()) {
        toolkit_menu_pending_screen = TOOLKIT_MENU_OVERLAY_SCREEN_ID;
        return 1;
    }
    if (toolkit_console_enabled() && dik == toolkit_console_key_dik()) {
        toolkit_menu_pending_screen = TOOLKIT_MENU_CONSOLE_SCREEN_ID;
        return 1;
    }
    return 0;
}

int toolkit_menu_key(uint8_t dik, int down)
{
    return toolkit_menu_handle_key(dik, down);
}

static void toolkit_menu_update_frame_rate(Ctx *context)
{
    uint32_t fps = toolkit_menu_call(context, TOOLKIT_MENU_ADDRESS_FLOW_GET_FPS, 0, NULL);
    if (fps < 500u)
        toolkit_menu_set_frame_rate((double)fps);
}

void toolkit_menu_tick(void)
{
    if (!toolkit_enabled() || !g_mem)
        return;
    Ctx *context = rt_current_ctx();
    if (!context)
        return;
    toolkit_menu_track_player();
    if (toolkit_menu_pending_screen || toolkit_menu_pending_close) {
        uint32_t manager = toolkit_menu_live_manager(context);
        if (manager && toolkit_menu_bound_manager && toolkit_menu_bound_manager != manager)
            toolkit_menu_script_ready = 0;
        if (toolkit_menu_pending_screen && manager) {
            int screen_id = toolkit_menu_pending_screen;
            toolkit_menu_pending_screen = 0;
            if (!toolkit_menu_ensure_script(context, manager))
                return;
            toolkit_menu_update_frame_rate(context);
            toolkit_menu_request(screen_id);
            toolkit_menu_refresh_countdown = 0;
            toolkit_menu_refresh_widget = 0;
        }
        if (toolkit_menu_pending_close && manager) {
            toolkit_menu_pending_close = 0;
            toolkit_menu_leave(TOOLKIT_MENU_IN_GAME_SCREEN_ID, 9);
        }
    }
    if (!toolkit_menu_script_ready || !toolkit_menu_bound_manager)
        return;

    int active = toolkit_menu_screen_of_manager(toolkit_menu_bound_manager);
    if (active >= TOOLKIT_MENU_ROOT_SCREEN_ID && active <= TOOLKIT_MENU_CONSOLE_SCREEN_ID &&
        toolkit_menu_has_list(active)) {
        if (toolkit_menu_refresh_widget == 0) {
            toolkit_menu_update_frame_rate(context);
            toolkit_menu_refresh_lists(context, active);
            toolkit_menu_refresh_widget = 1;
            toolkit_menu_refresh_countdown = TOOLKIT_MENU_REFRESH_MS;
        } else if (toolkit_menu_refresh_countdown > 0 &&
                   --toolkit_menu_refresh_countdown == 0) {
            toolkit_menu_update_frame_rate(context);
            toolkit_menu_refresh_lists(context, active);
            toolkit_menu_refresh_countdown = TOOLKIT_MENU_REFRESH_MS;
        }
        toolkit_menu_tick_since_refresh++;
    } else {
        toolkit_menu_tick_since_refresh = 0;
        toolkit_menu_refresh_widget = 0;
        toolkit_menu_refresh_countdown = 0;
    }
}
