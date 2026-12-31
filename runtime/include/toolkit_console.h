/* Reversed Mods - Code below here updated to add mods to original game: command console for hybrid runs.
 *
 * A small script console driven by a command file ([toolkit] console,
 * console_file, console_key).  Each line is one command:
 *
 *   set <name> <value>              console variable (decimal or 0x hex)
 *   get <name>                      echo a console variable
 *                                   little-endian write, width 1, 2 or 4 (default 4)
 *   call <native> [arg ...]         call a registered C11 native (name or address)
 *   spawn ...                       stub for the cheats wave
 *   teleport ...                    stub for the cheats wave
 *   help                            list the commands
 *
 * Addresses are hex (with or without 0x).  A command that fails logs its reason
 * and the rest of the file still runs; the return value counts the failures.
 * Everything is gated by [toolkit] enabled + console, off by default.
 */
#ifndef IGI_TOOLKIT_CONSOLE_H
#define IGI_TOOLKIT_CONSOLE_H

#include <stddef.h>
#include <stdint.h>

#define TOOLKIT_CONSOLE_VARIABLES 32
#define TOOLKIT_CONSOLE_NAME 32
#define TOOLKIT_CONSOLE_MAX_ARGS 4

/* Interactive prompt drawn in the game window: the scrollback lines plus the
 * input line, at most TOOLKIT_CONSOLE_LINES rows of TOOLKIT_CONSOLE_CHARS. */
#define TOOLKIT_CONSOLE_LINES 9
#define TOOLKIT_CONSOLE_CHARS 38
#define TOOLKIT_CONSOLE_INPUT_CHARS 128
#define TOOLKIT_CONSOLE_HISTORY 16

typedef struct ToolkitConsoleVariable {
    char name[TOOLKIT_CONSOLE_NAME];
    int64_t value;
    int used;
} ToolkitConsoleVariable;

/* Drop every console variable and the cached key state. */
void toolkit_console_reset(void);

/* Console runs only when the toolkit and the console are both enabled. */
int toolkit_console_enabled(void);
/* DirectInput code of the configured console key when it is a function key
 * (F1..F12, default F10), 0 otherwise. */
uint8_t toolkit_console_key_dik(void);

/* Execute one command line.  Returns 0 on success and -1 on a malformed or
 * failed command (the reason is logged). */
int toolkit_console_execute(const char *line);
/* Execute every command of a file; returns the number of failed commands, or
 * -1 when the file cannot be opened. */
int toolkit_console_run_file(const char *path);
/* Startup hook (runtime/src/main.c): run the configured command file once. */
void toolkit_console_run_startup(void);

/* ---- interactive prompt (the ~ key) ----------------------------------------
 * The prompt shares toolkit_console_enabled().  The backquote key opens and
 * closes it; while it is open the game sees no keyboard input: typed text
 * edits the input line, Enter runs it through toolkit_console_execute and
 * Up/Down walk the command history. */
int toolkit_console_prompt_open(void);
void toolkit_console_prompt_toggle(void);
void toolkit_console_prompt_type(const char *text);
/* One key press by DirectInput code.  Returns 1 when the key was consumed by
 * the prompt (open and close key, editing keys and every other key while it is
 * open, so the game does not act on it). */
int toolkit_console_prompt_key(uint8_t dik, int down);
/* Fill the on-screen lines (scrollback then the input line); 0 when closed. */
int toolkit_console_prompt_lines(char lines[TOOLKIT_CONSOLE_LINES][TOOLKIT_CONSOLE_CHARS]);
/* Scrollback rows for the MenuManager console page, oldest first. */
int toolkit_console_scrollback_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines);
/* One line per submitted command ("> command OK [output]"), oldest first. */
int toolkit_console_history_lines(char lines[][TOOLKIT_CONSOLE_CHARS], int max_lines);
/* Walk the submitted-command ring through a caller-owned cursor (initialised
 * to -1): step -1 recalls older commands, +1 newer, and walking past the newest
 * clears the output and resets the cursor.  Returns 1 when the cursor moved. */
int toolkit_console_history_walk(int *index, int step, char *out, size_t size);
/* Run one command typed into the menu's command row: the line is echoed into
 * the scrollback and appended to the history, then executed. */
int toolkit_console_submit_line(const char *line);
/* The last line the console reported (without the "toolkit-console: " prefix),
 * for showing the result as an in-game status message. */
const char *toolkit_console_last_note(void);
/* Request the current mission restart through Flow_SetRequest(5); returns 0
 * when the flow request was issued and -1 when the native is unavailable. */
int toolkit_console_request_restart(void);
/* Frame-boundary tick: reports a console-requested level start, restart or
 * level exit once the game's flow has finished bringing the new level up. */
void toolkit_console_level_tick(void);

#endif
