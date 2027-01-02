/* Host bridge: the optional runtime layer linked on top of the plain engine.
 *
 * The engine executable (igi1) links no bridge: `rt_host_bridge()` returns
 * NULL and every helper below is a no-op.  A runtime host (the VM Runtime in
 * project-igi-vm) defines `rt_host_bridge()` with its own table, so the boot
 * entry and the Win32 file shim can ask the host to parse its command line,
 * prepare a run (section, shadow, mode) and redirect game file reads/writes
 * through a shadow directory without the engine knowing the host's schema.
 */
#ifndef IGI_RUNTIME_HOST_H
#define IGI_RUNTIME_HOST_H

#include <stddef.h>

typedef struct RtHostBridge {
    /* Parse/act on the host command line; >=0 is an exit code, -1 continue. */
    int (*cli_main)(int *argc, char ***argv);
    /* The game folder named on the host command line ("" when none). */
    const char *(*game_dir)(void);
    /* Resolve the section and the shadow directory for this boot and set up
     * the playable mode; 0 on success, -1 on a configuration error. */
    int (*prepare_boot)(const char *game_dir);
    /* 1 when this run asked for the host's own entry point. */
    int (*entry_requested)(void);
    /* 1 when the host log lines go to stdout instead of stderr. */
    int (*logs)(void);
    /* Log the resolved host section once the configuration is loaded. */
    void (*log_run)(void);
    /* Called once per game scheduler pass; 1 when the host ended the run. */
    int (*frame_tick)(void);
    /* Shadow directory (game-file overlay): "" / 0 when none is configured. */
    int (*shadow_configured)(void);
    int (*shadow_find)(const char *relative, char *out, size_t size);
    int (*shadow_write_path)(const char *relative, char *out, size_t size);
    int (*shadow_find_directory)(const char *relative, char *out, size_t size);
} RtHostBridge;

/* Provided by a linked host; the weak definition in runtime_host.c returns NULL. */
const RtHostBridge *rt_host_bridge(void);

int rt_host_cli_main(int *argc, char ***argv);
const char *rt_host_game_dir(void);
int rt_host_prepare_boot(const char *game_dir);
int rt_host_entry_requested(void);
int rt_host_logs(void);
void rt_host_log_run(void);
int rt_host_frame_tick(void);
int rt_host_shadow_configured(void);
int rt_host_shadow_find(const char *relative, char *out, size_t size);
int rt_host_shadow_write_path(const char *relative, char *out, size_t size);
int rt_host_shadow_find_directory(const char *relative, char *out, size_t size);

#endif
