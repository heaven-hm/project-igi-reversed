/*
 * project-igi-reversed — the VM Runtime command-line surface (igi1vm).
 *
 * The owner's shapes:
 *
 *   igi1vm start   runtime <name> [--mode console|game] [--frames N] [--logs]
 *                                 [--capture out.png]
 *   igi1vm ps
 *   igi1vm stop    runtime <name>
 *   igi1vm restart runtime <name>
 *   igi1vm pause   runtime <name>
 *   igi1vm resume  runtime <name>
 *   igi1vm runtime list                (alias: igi1vm --list-viewer)
 *
 *   igi1 <game path> --viewer <name> [--capture out.png] [--frames N] [--logs]
 *
 * The VM Runtime has two modes.  `console` (the default for `start runtime`)
 * runs the runtime with no UI window, logs only: the runtime runs headless, so
 * the same log lines are written and no window or renderer context is created.
 * `game` opens the runtime with its game window (the real game running with the
 * edited files from the shadow directory).  `runtime-game` and
 * `runtime-console` are aliases for the command word; `--game` and `--console`
 * alias `--mode`.  `start` launches the runtime detached and records it under
 * $TMPDIR/igi1vm-runtime/<name>.json, so `ps`, `stop`, `pause`, `resume` and
 * `restart` from another shell act on that instance.  `--logs` follows the
 * runtime's log to stdout until it exits.
 *
 * The single-process `--viewer` form runs the viewer in the foreground with
 * the same options and exits on its own once `--frames` frames were presented.
 */
#ifndef IGI_RUNTIME_CLI_H
#define IGI_RUNTIME_CLI_H

#include <stddef.h>

/* Parse the VM Runtime command line.  `argc_io`/`argv_io` are compacted in
 * place: the VM Runtime options are consumed, the rest (game folder, --config,
 * --trace-native, guest arguments) stay for the ordinary boot.
 *
 * Returns the exit code for a management command (start/stop/ps/list/...), or
 * -1 when the caller should continue booting the runtime. */
int runtime_cli_main(int *argc_io, char ***argv_io);

/* 1 when the run asked for the viewer (`--viewer`, `--runtime`, or the internal
 * `__runtime-run` child of `igi1vm start`). */
int runtime_cli_requested(void);

/* The ini section the viewer reads: the <name> argument, "" when none was
 * given (the ini's [runtime] active block then applies). */
const char *runtime_cli_section(void);

/* --capture <path>: the frame to save ("" when none). */
const char *runtime_cli_capture(void);

/* --frames <n>: the frame budget (0 when unset: the viewer's own default). */
int runtime_cli_frames(void);

/* 1 when --logs / --logs--info / --info was given: the runtime's log lines go
 * to stdout rather than stderr. */
int runtime_cli_logs(void);

/* 1 when the run was started in the `console` mode (no UI window, logs only),
 * 0 for the `game` mode (the runtime's own window). */
int runtime_cli_console_mode(void);

/* The game folder given with --game-dir/--dir on the VM Runtime command
 * line ("" when the ordinary IGI_PATH/IGI_DIR lookup applies). */
const char *runtime_cli_game_dir(void);

/* --shadow <dir>: the script shadow directory the run was given ("" when
 * unset).  A game file read is served from the same relative path under this
 * directory when a copy exists there (see runtime_shadow.h). */
const char *runtime_cli_shadow_dir(void);

/* --script <path>: the compiled script the viewer runs before its frame loop
 * ("" when unset; the section's own `script` key otherwise). */
const char *runtime_cli_script(void);

/* Internal: called by the runtime before the guest starts to resolve the ini
 * section through runtime_vm.c and apply the CLI overrides.  `game_dir` is the
 * already-resolved game folder the boot is using.  Returns 0 on success, -1
 * with the message on stderr on a configuration error. */
int runtime_cli_apply_section(const char *game_dir);

/* Configures the script shadow directory for the run: --shadow, the resolved
 * runtime section's `shadow` key, IGI_SCRIPT_SHADOW or IGI_SHADOW (see
 * runtime_shadow.h).  Called for every boot, viewer or ordinary game run, once
 * the game folder is known.  Returns 0 on success; -1 with the message on
 * stderr when the named directory does not exist. */
int runtime_cli_apply_shadow(const char *game_dir);

/* Internal: mark the running process's instance record as exited when the
 * viewer child returns on its own. */
void runtime_cli_child_finished(int exit_code);

#endif
