/*
 * project-igi-reversed — the Game Runtime's script step.  See
 * runtime/include/viewer_script.h for the contract.
 */
#include "viewer_script.h"
#include "recomp.h"
#include "runtime.h"
#include "runtime_shadow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Recovered US retail addresses (IGI.EXE v1.0, SHA-256
 * dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01). */
#define VIEWER_SCRIPT_LOAD           0x004B80B0u  /* Script_Load(const char *path) */
#define VIEWER_SCRIPT_RUN            0x004B85B0u  /* Script_Run(Script *script) */
#define VIEWER_SCRIPT_FREE           0x004B83D0u  /* Script_Free(Script *script) */
#define VIEWER_SET_QVM_ONLY          0x0048F330u  /* AppContext_SetQvmOnly(int on) */

/* Script commands that would boot a level, start a mission or drive the menu
 * flow.  The Game Runtime shows the section's asset and never starts the game,
 * so a script that names one of these is refused before the VM runs it. */
static const char *const g_refused_commands[] = {
    "Flow_RequestEvent",
    "Game_SetMission",
    "LevelFlow_LevelFailed",
    "MenuManager_LeaveMenus",
    "MenuManager_RequestScreen",
    "MenuManager_PushScreen",
    "MenuManager_ActivatePopupScreen",
    "MenuManager_DeactivatePopupScreen",
    "MenuManager_SetEnabled",
};
#define REFUSED_COMMAND_COUNT ((int)(sizeof(g_refused_commands) / sizeof(g_refused_commands[0])))

static uint32_t script_read_u32(const unsigned char *bytes, size_t offset)
{
    return (uint32_t)bytes[offset] | ((uint32_t)bytes[offset + 1] << 8) |
           ((uint32_t)bytes[offset + 2] << 16) | ((uint32_t)bytes[offset + 3] << 24);
}

/* 1 when `text` starts with `prefix`, ignoring ASCII case. */
static int script_prefix_matches(const char *text, const char *prefix)
{
    for (; *prefix; text++, prefix++) {
        char left = *text;
        char right = *prefix;
        if (left >= 'a' && left <= 'z')
            left = (char)(left - 'a' + 'A');
        if (left != right)
            return 0;
    }
    return 1;
}

/* The game-relative form of the section's script path: the leading "LOCAL:"
 * resource prefix dropped, backslashes as slashes and no leading slash. */
static void script_relative_path(const char *path, char *out, size_t size)
{
    const char *cursor = path;
    if (script_prefix_matches(cursor, "LOCAL:"))
        cursor += 6;
    while (*cursor == '/' || *cursor == '\\')
        cursor++;
    size_t used = 0;
    for (; *cursor && used + 1 < size; cursor++)
        out[used++] = *cursor == '\\' ? '/' : *cursor;
    out[used] = '\0';
}

/* Host path of the script image the run will read: the shadow directory's copy
 * wins over the install's (the same lookup the file shim does). */
static int script_host_path(const char *relative, char *out, size_t size)
{
    if (rt_shadow_configured() && rt_shadow_find(relative, out, size))
        return 1;
    int written = snprintf(out, size, "%s/%s", g_game_dir, relative);
    return written > 0 && (size_t)written < size;
}

/* Checks the image's identifier table for a command that would boot the game.
 * Returns 1 when the script is refused (with the command in `command_out` and
 * its size), 0 when it is allowed, -1 when the file is not a QVM image and -2
 * when it cannot be opened. */
static int script_refused_command(const char *host_path, char *command_out, size_t command_size)
{
    FILE *file = fopen(host_path, "rb");
    if (!file)
        return -2;
    /* A v8.5 image has a 60-byte header (the v8.7 form adds one dword). */
    unsigned char header[60];
    if (fread(header, 1, sizeof(header), file) != sizeof(header) || memcmp(header, "LOOP", 4) != 0) {
        fclose(file);
        return -1;
    }
    uint32_t identifier_table = script_read_u32(header, 0x0c);
    uint32_t identifier_values = script_read_u32(header, 0x10);
    uint32_t identifier_table_size = script_read_u32(header, 0x14);
    uint32_t identifier_values_size = script_read_u32(header, 0x18);
    if (identifier_table_size > (1u << 20) || identifier_values_size > (1u << 20) ||
        identifier_values + identifier_values_size > (1u << 22)) {
        fclose(file);
        return -1;
    }
    unsigned char *offsets = malloc(identifier_table_size ? identifier_table_size : 1u);
    unsigned char *text = malloc(identifier_values_size + 1u);
    if (!offsets || !text ||
        fseek(file, (long)identifier_table, SEEK_SET) != 0 ||
        fread(offsets, 1, identifier_table_size, file) != identifier_table_size ||
        fseek(file, (long)identifier_values, SEEK_SET) != 0 ||
        fread(text, 1, identifier_values_size, file) != identifier_values_size) {
        free(offsets);
        free(text);
        fclose(file);
        return -1;
    }
    fclose(file);
    text[identifier_values_size] = '\0';

    int refused = 0;
    uint32_t count = identifier_table_size / 4u;
    for (uint32_t index = 0; index < count && !refused; index++) {
        uint32_t offset = script_read_u32(offsets, (size_t)index * 4u);
        if (offset >= identifier_values_size)
            continue;
        const char *name = (const char *)(text + offset);
        if (!memchr(name, '\0', identifier_values_size - offset))
            continue;
        for (int command = 0; command < REFUSED_COMMAND_COUNT; command++) {
            if (strcmp(name, g_refused_commands[command]) == 0) {
                snprintf(command_out, command_size, "%s", name);
                refused = 1;
                break;
            }
        }
    }
    free(offsets);
    free(text);
    return refused;
}

int viewer_script_run(Ctx *c, const char *path)
{
    if (!path || !*path)
        return -1;
    char relative[1024];
    char host[1280];
    script_relative_path(path, relative, sizeof(relative));
    if (!relative[0] || !script_host_path(relative, host, sizeof(host))) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "viewer: script '%s': cannot resolve the file", path);
        return -1;
    }

    char refused_command[128];
    refused_command[0] = '\0';
    int refused = script_refused_command(host, refused_command, sizeof(refused_command));
    if (refused == -2) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: script '%s': cannot resolve the file ('%s')", path, host);
        return -1;
    }
    if (refused < 0) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: script '%s': not a QVM image ('%s')", path, host);
        return -1;
    }
    if (refused) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: script '%s' refused - it calls %s, and the Game Runtime never "
                       "boots a level or the menu flow",
                       path, refused_command);
        return -1;
    }

    /* Load the compiled image: with QvmOnly set Script_Load reads the .qvm the
     * path names and never compiles a source script into the game folder (the
     * flag Game_Start sets for the same reason). */
    uint32_t qvm_only = 1u;
    (void)guest_call(c, VIEWER_SET_QVM_ONLY, 1, &qvm_only);
    uint32_t path_address = scratch_strdup_permanent(path);
    uint32_t script = guest_call(c, VIEWER_SCRIPT_LOAD, 1, &path_address);
    if (script == 0u) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: script '%s' could not be loaded (run `igi1vm inspect %s`)",
                       path, host);
        return -1;
    }
    uint32_t run_argument = script;
    guest_call(c, VIEWER_SCRIPT_RUN, 1, &run_argument);
    uint32_t free_argument = script;
    guest_call(c, VIEWER_SCRIPT_FREE, 1, &free_argument);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: script '%s' ran", path);
    return 0;
}
