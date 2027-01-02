/* Host bridge helpers: each call forwards to the linked host's table when one
 * is present and is a no-op otherwise (the plain engine links no host). */
#include "runtime_host.h"

__attribute__((weak)) const RtHostBridge *rt_host_bridge(void)
{
    return 0;
}

int rt_host_cli_main(int *argc, char ***argv)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->cli_main)
        return host->cli_main(argc, argv);
    return -1;
}

const char *rt_host_game_dir(void)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->game_dir)
        return host->game_dir();
    return "";
}

int rt_host_prepare_boot(const char *game_dir)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->prepare_boot)
        return host->prepare_boot(game_dir);
    return 0;
}

int rt_host_entry_requested(void)
{
    const RtHostBridge *host = rt_host_bridge();
    return host && host->entry_requested ? host->entry_requested() : 0;
}

int rt_host_logs(void)
{
    const RtHostBridge *host = rt_host_bridge();
    return host && host->logs ? host->logs() : 0;
}

void rt_host_log_run(void)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->log_run)
        host->log_run();
}

int rt_host_frame_tick(void)
{
    const RtHostBridge *host = rt_host_bridge();
    return host && host->frame_tick ? host->frame_tick() : 0;
}

int rt_host_shadow_configured(void)
{
    const RtHostBridge *host = rt_host_bridge();
    return host && host->shadow_configured ? host->shadow_configured() : 0;
}

int rt_host_shadow_find(const char *relative, char *out, size_t size)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->shadow_find)
        return host->shadow_find(relative, out, size);
    return 0;
}

int rt_host_shadow_write_path(const char *relative, char *out, size_t size)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->shadow_write_path)
        return host->shadow_write_path(relative, out, size);
    return 0;
}

int rt_host_shadow_find_directory(const char *relative, char *out, size_t size)
{
    const RtHostBridge *host = rt_host_bridge();
    if (host && host->shadow_find_directory)
        return host->shadow_find_directory(relative, out, size);
    return 0;
}
