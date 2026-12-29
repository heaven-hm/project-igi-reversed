/* Reversed Mods - Code below here updated to add mods to original game: developer debug overlay for hybrid runs.
 *
 * Every tool is opt-in through the [toolkit] section of igi.ini (or the
 * IGI_TOOLKIT_* environment overrides), so a default run behaves exactly as
 * before: the config load leaves the toolkit off and the runtime only pays for
 * one branch per observed event.
 *
 * The overlay shows values the runtime already observes, never new ones:
 *   - the frame rate the renderer already measures;
 *   - the HumanPlayer entity the player diagnostic hooks see (position at
 *     human + 0x20/0x28/0x30, state machine state at human + 0x2FC and body
 *     stance at human + 0x33D, the same fields runtime/src/diag.c reads);
 *   - the task count at 0x00567C58, the value the recovered Task_GetCount
 *     returns;
 *   - the recovered-native call ticker kept by rt_native_method_enter.
 */
#ifndef IGI_TOOLKIT_H
#define IGI_TOOLKIT_H

#include <stddef.h>
#include <stdint.h>

#define TOOLKIT_OVERLAY_LINES 8
#define TOOLKIT_OVERLAY_CHARS 40

/* One drawing's inputs.  Built by toolkit_overlay_render from runtime state and
 * formatted by toolkit_overlay_format, which is pure so the format is tested
 * without the game. */
typedef struct ToolkitOverlayFrame {
    double fps;
    int has_player;
    double player_x;                        /* world units (guest 1/4096 fixed point) */
    double player_y;
    double player_z;
    uint32_t player_state;                  /* HumanPlayer state machine state (human + 0x2FC) */
    unsigned player_body;                   /* body stance flag (human + 0x33D) */
    char player_mode[16];                   /* last observed locomotion mode ("run", "fall", ...) */
    int task_count;                         /* gTaskCount at 0x00567C58 */
    uint64_t native_calls;                  /* recovered-native calls since start */
    unsigned native_calls_per_second;       /* calls in the last measured second */
    char last_native[32];                   /* most recently entered native */
} ToolkitOverlayFrame;

/* Runtime facts the overlay draws from. */
#define TOOLKIT_TASK_COUNT_ADDRESS 0x00567C58u
#define TOOLKIT_HUMAN_POSITION_X 0x20u
#define TOOLKIT_HUMAN_POSITION_Y 0x28u
#define TOOLKIT_HUMAN_POSITION_Z 0x30u
#define TOOLKIT_HUMAN_STATE 0x2FCu
#define TOOLKIT_HUMAN_BODY 0x33Du
/* The guest stores world positions in 1/4096 units; Debug_printf prints them
 * scaled by this factor (HumanPlayer_Update @ 0x004109A0). */
#define TOOLKIT_POSITION_SCALE (1.0 / 4096.0)

/* Master switch ([toolkit] enabled / IGI_TOOLKIT). */
int toolkit_enabled(void);
/* The overlay is part of the enabled toolkit ([toolkit] overlay). */
int toolkit_overlay_enabled(void);
/* The overlay is enabled and currently shown (starts on, toggled by the key). */
int toolkit_overlay_visible(void);
/* Show or hide the overlay (the configured key calls toolkit_overlay_toggle). */
void toolkit_overlay_toggle(void);
void toolkit_overlay_set_visible(int visible);
/* The single overlay toggle key: DirectInput scan code of the configured
 * overlay_key (F9 by default); 0 when the name is not a function key. */
uint8_t toolkit_overlay_key_dik(void);
/* DirectInput scan code of the configured capture key (F12 by default). */
uint8_t toolkit_capture_key_dik(void);

/* Reset the runtime-facing state; called once after the config is loaded. */
void toolkit_init(void);

/* Observation hooks.  Both are cheap no-ops while the overlay is disabled. */
void toolkit_overlay_note_player(uint32_t entity, const char *mode);
void toolkit_overlay_note_native(uint32_t address, const char *name);
uint64_t toolkit_native_call_count(void);

/* Format the frame into overlay lines (upper case, digits, dots and spaces are
 * the glyphs the renderer draws).  Returns the number of lines written. */
int toolkit_overlay_format(const ToolkitOverlayFrame *frame,
                           char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS]);
/* Gather the current runtime state (guest memory reads are bounds-checked) and
 * format it.  `fps` is the renderer's measured frame rate. */
int toolkit_overlay_render(double fps, char lines[TOOLKIT_OVERLAY_LINES][TOOLKIT_OVERLAY_CHARS]);

/* ---- screenshot capture -------------------------------------------------- *
 * Off unless [toolkit] capture is on.  The capture key (default F12) only
 * arms a request; the renderer reads the framebuffer with glReadPixels on the
 * next presented frame and writes a PNG into capture_dir. */
int toolkit_capture_enabled(void);
void toolkit_capture_request(void);
/* Consume the armed request (1 when a screenshot is due, 0 otherwise). */
int toolkit_capture_take_request(void);
/* Next screenshot path: <capture_dir>/toolkit_<frame:06u>.png, creating the
 * directory when it is missing.  Returns 0 on success and -1 on a bad path. */
int toolkit_capture_path(char *buffer, size_t size, uint32_t frame_serial);

/* ---- message box --------------------------------------------------------- *
 * Host UI for the recovered App_MessageBox: shows the formatted warning or
 * error text in a modal native dialog and blocks until dismissed (the retail
 * MessageBoxA contract).  Returns 1 when the toolkit handled the message and
 * 0 when the toolkit is off, leaving the retail MessageBoxA path unchanged. */
int toolkit_message_box_show(const char *text, const char *caption, uint32_t message_type);
/* Show a modal status box through the recovered App_MessageBox native.  Used
 * after a console command or a Reversed Mods menu action so the player gets
 * visible command feedback. */
void toolkit_status_message(const char *text);
/* Frame-boundary tick: services the test trigger (IGI_MESSAGE_TEST). */
void toolkit_message_tick(void);

#endif
