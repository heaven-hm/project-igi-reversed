/* Reversed toolkit: command console for hybrid runs.
 *
 * A small script console driven by a command file ([toolkit] console,
 * console_file, console_key).  Each line is one command:
 *
 *   set <name> <value>              console variable (decimal or 0x hex)
 *   get <name>                      echo a console variable
 *   mem.read <address> [length]     hex dump of guest memory (default 16 bytes)
 *   mem.write <address> <value> [width]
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

#include <stdint.h>

#define TOOLKIT_CONSOLE_VARIABLES 32
#define TOOLKIT_CONSOLE_NAME 32
#define TOOLKIT_CONSOLE_MAX_ARGS 4

typedef struct ToolkitConsoleVariable {
    char name[TOOLKIT_CONSOLE_NAME];
    int64_t value;
    int used;
} ToolkitConsoleVariable;

/* Drop every console variable and the cached key state. */
void toolkit_console_reset(void);

/* Console runs only when the toolkit and the console are both enabled. */
int toolkit_console_enabled(void);
/* Case-insensitive comparison with the configured console key ("" = F10). */
int toolkit_console_key_matches(const char *key_name);
/* DirectInput code of the configured console key when it is a function key
 * (F1..F12), 0 otherwise; lets scripted input (IGI_INPUT) press the key. */
uint8_t toolkit_console_key_dik(void);

/* Execute one command line.  Returns 0 on success and -1 on a malformed or
 * failed command (the reason is logged). */
int toolkit_console_execute(const char *line);
/* Execute every command of a file; returns the number of failed commands, or
 * -1 when the file cannot be opened. */
int toolkit_console_run_file(const char *path);
/* Startup hook (runtime/src/main.c): run the configured command file once. */
void toolkit_console_run_startup(void);

#endif
