/* Reversed Mods - Code below here updated to add mods to original game: message box UI.
 *
 * Host side of the recovered App_MessageBox body.  The Win32 MessageBoxA the
 * retail game calls is a real modal OS dialog on Windows; on macOS the shim
 * only logged, so a warning or fatal error left the player with no visible
 * message box.  Toolkit-enabled runs route the formatted text here: the
 * platform layer opens a modal native dialog (SDL_ShowSimpleMessageBox) and
 * blocks until the player dismisses it, which is the retail MessageBoxA
 * contract -- Error_Show then runs its exit handler after OK, and callers that
 * spin after Error_Show are never reached.  Headless runs log the message and
 * return immediately so automated runs do not wait on a dialog.
 */
#include "toolkit.h"
#include "runtime.h"
#include "platform.h"
#include "../../src/toolkit_guest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Test-only trigger: IGI_MESSAGE_TEST=warn|error raises the game's own
 * Warning_Show/Error_Show from the frame boundary (PeekMessageA) once, so an
 * automated run can verify the recovered message box path without a menu.
 * IGI_MESSAGE_TEST_DELAY_MS delays the raise after the first frame (default
 * 5000 ms) so the level has finished loading. */
static int toolkit_message_test_started;
static int toolkit_message_test_raised;
static uint64_t toolkit_message_test_started_ms;

static uint64_t toolkit_message_test_now_ms(void)
{
    clock_t ticks = clock();
    if (ticks == (clock_t)-1)
        return 0;
    return (uint64_t)((double)ticks * 1000.0 / (double)CLOCKS_PER_SEC);
}

static void toolkit_message_test_raise(void)
{
    const char *kind = getenv("IGI_MESSAGE_TEST");
    if (!kind || !*kind || toolkit_message_test_raised)
        return;
    uint64_t now = toolkit_message_test_now_ms();
    if (!toolkit_message_test_started) {
        toolkit_message_test_started = 1;
        toolkit_message_test_started_ms = now;
    }
    unsigned delay_ms = 5000u;
    const char *delay = getenv("IGI_MESSAGE_TEST_DELAY_MS");
    if (delay && *delay)
        delay_ms = (unsigned)strtoul(delay, NULL, 10);
    if (now < toolkit_message_test_started_ms ||
        now - toolkit_message_test_started_ms < delay_ms)
        return;
    toolkit_message_test_raised = 1;
    int is_error = strcmp(kind, "error") == 0;
    const char *name = is_error ? "Error_Show" : "Warning_Show";
    uint32_t address = src_symbol_address(name);
    Ctx *context = rt_current_ctx();
    if (!address || !context) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-message: test trigger cannot reach %s", name);
        return;
    }
    uint32_t format = scratch_strdup_permanent("%s");
    uint32_t text = scratch_strdup_permanent(is_error
                                                 ? "test error for the message box"
                                                 : "test warning for the message box");
    if (!format || !text)
        return;
    uint32_t arguments[2] = { format, text };
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-message: raising %s", name);
    guest_call(context, address, 2, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-message: %s returned", name);
}

void toolkit_message_tick(void)
{
    toolkit_message_test_raise();
}

int toolkit_message_box_show(const char *text, const char *caption, uint32_t message_type)
{
    (void)message_type;
    if (!g_rt_config.toolkit_enabled)
        return 0;
    const char *message = text ? text : "";
    const char *title = caption && caption[0] ? caption : "Project IGI";
    int warning = strncmp(message, "Warning:", 8) == 0;
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-message: %s box \"%s\"",
                   warning ? "warning" : "error", message);
    if (!platform_message_box(title, message, warning))
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-message: host dialog unavailable; message shown in the log only");
    return 1;
}

void toolkit_status_message(const char *text)
{
    if (!g_rt_config.toolkit_enabled)
        return;
    const char *message = text ? text : "";
    uint32_t address = src_symbol_address("StatusMessageShow");
    Ctx *context = rt_current_ctx();
    if (!address || !context) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-status: StatusMessageShow is not available");
        return;
    }
    static uint32_t guest_text;
    static uint32_t guest_empty;
    if (!guest_text) {
        guest_text = scratch_alloc_permanent(1024u, 1);
        guest_empty = scratch_alloc_permanent(8u, 1);
        if (guest_empty)
            Guest_MemoryWriteU8(guest_empty, 0u);
    }
    if (!guest_text || !guest_empty ||
        !Guest_MemoryWriteString(guest_text, 1024u, message)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-status: could not allocate the status text");
        return;
    }
    uint32_t status_screen_get = src_symbol_address("StatusScreen_Get");
    uint32_t status_screen = status_screen_get ? guest_call(context, status_screen_get, 0, NULL) : 0u;
    uint32_t status_messages = 0u;
    if (status_screen)
        Guest_MemoryReadU32(status_screen + 0x4e4u, &status_messages);
    uint32_t status_clear = src_symbol_address("StatusMessageScreen_Clear");
    if (status_messages && status_clear) {
        uint32_t clear_arguments[1] = { status_messages };
        guest_call(context, status_clear, 1, clear_arguments);
    }
    uint32_t owner = 0u;
    uint32_t level_dynamic = src_symbol_address("Level_GetDynamic");
    if (level_dynamic)
        owner = guest_call(context, level_dynamic, 0, NULL);
    if (!owner)
        owner = Guest_GameRoot();
    uint32_t arguments[4] = { owner, guest_text, guest_empty, guest_empty };
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-status: %s", message);
    guest_call(context, address, 4, arguments);
}
