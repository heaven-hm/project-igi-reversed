/*
 * project-igi-reversed — the Game Runtime command-line surface (igi1vm).
 *
 * The owner's shapes:
 *
 *   igi1vm start   runtime-cli <name> [--frames N] [--logs] [--capture out.png]
 *   igi1vm start   runtime-game <name> [--frames N] [--logs]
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

/* 1 when --logs / --logs--info / --info was given: the runtime's log lines go
 * to stdout rather than stderr. */
int runtime_cli_logs(void);

/* 1 for `runtime-game` (the game's windowed mode), 0 for `runtime-cli`. */
int runtime_cli_game_mode(void);

/* The game folder given with --game-dir/--dir on the Game Runtime command
 * line ("" when the ordinary IGI_PATH/IGI_DIR lookup applies). */
const char *runtime_cli_game_dir(void);

/* Internal: called by the runtime before the guest starts to resolve the ini
 * section through runtime_vm.c and apply the CLI overrides.  `game_dir` is the
 * already-resolved game folder the boot is using.  Returns 0 on success, -1
 * with the message on stderr on a configuration error. */
int runtime_cli_apply_section(const char *game_dir);

/* Internal: mark the running process's instance record as exited when the
 * viewer child returns on its own. */
void runtime_cli_child_finished(int exit_code);

#endif
