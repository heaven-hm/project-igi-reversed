/*
 * project-igi-reversed — the Game Runtime command-line surface (igi1vm).
 *
 * The owner's shapes:
 *
 *   igi1vm start   runtime-cli <name> [--mode game|console] [--frames N] [--logs]
 *   igi1vm start   runtime-game <name> [--mode game|console] [--frames N] [--logs]
 *   igi1vm ps
 *   igi1vm stop    runtime-cli <name>
 *   igi1vm restart runtime-cli <name>
 *   igi1vm pause   runtime-cli <name>
 *   igi1vm resume  runtime-cli <name>
 *   igi1vm runtime list                (alias: igi1vm --list-viewer)
 *
 *   igi1 <game path> --viewer <name> [--capture out.png] [--frames N] [--logs]
 *
 * `runtime-cli` (default) opens the Game Runtime by running the viewer in its
 * own process; `runtime-game` runs the same runtime in the game's window mode.
 * `start` launches the runtime detached and records it under
 * $TMPDIR/igi1vm-runtime/<name>.json, so `ps`, `stop`, `pause`, `resume` and
 * `restart` from another shell act on that instance.  `--logs` follows the
 * runtime's log to stdout until it exits.
 *
 * The single-process `--viewer` form runs the viewer in the foreground with
 * the same options and exits on its own once `--frames` frames were presented.
 * The playable mode (`kind = game`) is bounded only by an explicit `--frames`:
 * its section's frames/seconds keys do not apply and the run ends when its
 * window is closed.
 *
 * `--mode game|console` (or the section's `mode` key) selects how the runtime
 * presents: `game` opens its window; `console` is the same run headless, with
 * no UI window, logging the same lines.
 */
#ifndef IGI_RUNTIME_CLI_H
#define IGI_RUNTIME_CLI_H

#include <stddef.h>

/* Parse the Game Runtime command line.  `argc_io`/`argv_io` are compacted in
 * place: the Game Runtime options are consumed, the rest (game folder, --config,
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

/* --mode game|console: the runtime's presentation mode ("" when unset: the
 * section's mode key, else game). */
const char *runtime_cli_mode(void);

/* 1 when --logs / --logs--info / --info was given: the runtime's log lines go
 * to stdout rather than stderr. */
int runtime_cli_logs(void);

/* 1 for `runtime-game` (the game's windowed mode), 0 for `runtime-cli`. */
int runtime_cli_game_mode(void);

/* The game folder given with --game-dir/--dir on the Game Runtime command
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
