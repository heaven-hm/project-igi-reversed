/*
 * project-igi-reversed — the Game Runtime's script step.  See
 * runtime/include/viewer_script.h for the contract.
 */
#include "viewer_script.h"
#include "recomp.h"
#include "runtime.h"
#include "runtime_shadow.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* The weapon type id the last script run defined through the game's own
 * DefineWeaponType (a compiled weapon image's first call); 0 when the script
 * defined no weapon. */
static int g_viewer_script_weapon_id;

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

/* ---- the weapon a compiled weapon image defines -------------------------
 * A weapon image's top-level call is DefineWeaponType; its first argument is
 * the weapon id the game's WeaponType registry uses.  The argument sits in the
 * CALL's first inline argument block as a constant push, which the image is
 * read for here without running it (running the image before WeaponType_LoadAll
 * leaves the weapon table in a state LoadAll later trips on). */

static int script_identifier_push_opcode(unsigned char opcode)
{
    return opcode == 0x0b || opcode == 0x0c || opcode == 0x0d || opcode == 0x0e;
}

static uint32_t script_identifier_push_index(const unsigned char *code, uint32_t pc)
{
    switch (code[pc]) {
    case 0x0b:
    case 0x0c:
        return script_read_u32(code, (size_t)pc + 1u);
    case 0x0d:
        return code[pc + 1u];
    default:
        return (uint32_t)code[pc + 1u] | ((uint32_t)code[pc + 2u] << 8);
    }
}

static uint32_t script_instruction_size(const unsigned char *code, uint32_t code_size, uint32_t pc)
{
    switch (code[pc]) {
    case 0x02: case 0x05: case 0x06: case 0x08: case 0x0b: case 0x0c:
    case 0x14: case 0x15: case 0x16: case 0x2f:
        return pc + 5u <= code_size ? 5u : 0u;
    case 0x03: case 0x09: case 0x0d:
        return pc + 2u <= code_size ? 2u : 0u;
    case 0x04: case 0x0a: case 0x0e:
        return pc + 3u <= code_size ? 3u : 0u;
    case 0x07: {
        const unsigned char *terminator =
            (const unsigned char *)memchr(code + pc + 1u, '\0', code_size - pc - 1u);
        return terminator ? (uint32_t)(terminator - (code + pc)) + 1u : 0u;
    }
    case 0x18: {
        if (pc + 5u > code_size)
            return 0u;
        uint32_t count = script_read_u32(code, (size_t)pc + 1u);
        if (count > (code_size - pc - 5u) / 4u)
            return 0u;
        return 5u + 4u * count;
    }
    default:
        return 1u;
    }
}

static int script_push_integer(const unsigned char *code, uint32_t code_size, uint32_t pc,
                               int32_t *value)
{
    if (pc >= code_size)
        return 0;
    switch (code[pc]) {
    case 0x02:
    case 0x0b:
    case 0x0c:
        if (pc + 5u > code_size)
            return 0;
        *value = (int32_t)script_read_u32(code, (size_t)pc + 1u);
        return 1;
    case 0x03:
        if (pc + 2u > code_size)
            return 0;
        *value = (int32_t)code[pc + 1u];
        return 1;
    case 0x04:
        if (pc + 3u > code_size)
            return 0;
        *value = (int32_t)((uint32_t)code[pc + 1u] | ((uint32_t)code[pc + 2u] << 8));
        return 1;
    case 0x0f:
        *value = 0;
        return 1;
    case 0x10:
        *value = 1;
        return 1;
    default:
        return 0;
    }
}

static int script_image_weapon_id(const unsigned char *bytes, size_t size, int *weapon_id)
{
    if (size < 60u || memcmp(bytes, "LOOP", 4) != 0)
        return 0;
    uint32_t identifier_table = script_read_u32(bytes, 0x0c);
    uint32_t identifier_values = script_read_u32(bytes, 0x10);
    uint32_t identifier_table_size = script_read_u32(bytes, 0x14);
    uint32_t identifier_values_size = script_read_u32(bytes, 0x18);
    uint32_t code_offset = script_read_u32(bytes, 0x2c);
    uint32_t code_size = script_read_u32(bytes, 0x30);
    if (identifier_table_size > (1u << 20) || identifier_values_size > (1u << 20) ||
        identifier_table + identifier_table_size > size ||
        identifier_values + identifier_values_size > size ||
        code_offset + code_size > size || code_size == 0u)
        return 0;
    const unsigned char *identifiers = bytes + identifier_values;
    uint32_t define_index = 0xffffffffu;
    uint32_t count = identifier_table_size / 4u;
    for (uint32_t index = 0; index < count; index++) {
        uint32_t offset = script_read_u32(bytes, identifier_table + (size_t)index * 4u);
        if (offset >= identifier_values_size)
            continue;
        const char *name = (const char *)(identifiers + offset);
        if (!memchr(name, '\0', identifier_values_size - offset))
            continue;
        if (strcmp(name, "DefineWeaponType") == 0) {
            define_index = index;
            break;
        }
    }
    if (define_index == 0xffffffffu)
        return 0;
    const unsigned char *code = bytes + code_offset;
    uint32_t previous_identifier = 0xffffffffu;
    for (uint32_t pc = 0; pc < code_size;) {
        uint32_t step = script_instruction_size(code, code_size, pc);
        if (step == 0u)
            return 0;
        if (code[pc] == 0x18u && previous_identifier == define_index) {
            uint32_t argument_count = script_read_u32(code, (size_t)pc + 1u);
            if (argument_count > 0u) {
                uint32_t first_argument = script_read_u32(code, (size_t)pc + 5u);
                int32_t value = 0;
                if (script_push_integer(code, code_size, first_argument, &value)) {
                    *weapon_id = (int)value;
                    return 1;
                }
            }
        }
        previous_identifier = script_identifier_push_opcode(code[pc])
                                  ? script_identifier_push_index(code, pc)
                                  : 0xffffffffu;
        pc += step;
    }
    return 0;
}

/* One recovered native by symbol name through the guest call path, so the
 * viewer never carries a bare US retail address for it. */
static uint32_t viewer_script_call(Ctx *context, const char *symbol_name,
                                   int argument_count, const uint32_t *arguments)
{
    uint32_t address = src_symbol_address(symbol_name);
    if (address == 0u) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR, "viewer: no recovered symbol named %s", symbol_name);
        return 0u;
    }
    return guest_call(context, address, argument_count, arguments);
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
    (void)viewer_script_call(c, "AppContext_SetQvmOnly", 1, &qvm_only);
    uint32_t path_address = scratch_strdup_permanent(path);
    uint32_t script = viewer_script_call(c, "Script_Load", 1, &path_address);
    if (script == 0u) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_ERROR,
                       "viewer: script '%s' could not be loaded (run `igi1vm inspect %s`)",
                       path, host);
        return -1;
    }
    uint32_t run_argument = script;
    viewer_script_call(c, "Script_Run", 1, &run_argument);
    uint32_t free_argument = script;
    viewer_script_call(c, "Script_Free", 1, &free_argument);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "viewer: script '%s' ran", path);
    return 0;
}

int viewer_script_weapon_id(void)
{
    return g_viewer_script_weapon_id;
}

int viewer_script_resolve_weapon(const char *path, int *weapon_id)
{
    if (!path || !*path || !weapon_id)
        return 0;
    char relative[1024];
    char host[1280];
    script_relative_path(path, relative, sizeof(relative));
    if (!relative[0] || !script_host_path(relative, host, sizeof(host)))
        return 0;
    FILE *file = fopen(host, "rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    long length = ftell(file);
    if (length <= 0 || length > (1 << 20) || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    unsigned char *bytes = (unsigned char *)malloc((size_t)length);
    if (!bytes) {
        fclose(file);
        return 0;
    }
    size_t got = fread(bytes, 1, (size_t)length, file);
    fclose(file);
    int resolved = 0;
    if (got == (size_t)length && script_image_weapon_id(bytes, (size_t)length, weapon_id)) {
        g_viewer_script_weapon_id = *weapon_id;
        resolved = 1;
    }
    free(bytes);
    return resolved;
}

int viewer_script_shadow_weapon(char *relative, size_t size)
{
    if (!rt_shadow_configured() || !relative || size == 0)
        return 0;
    char weapons_directory[RT_SHADOW_PATH_MAX];
    if (!rt_shadow_find_directory("WEAPONS", weapons_directory, sizeof weapons_directory))
        return 0;
    DIR *directory = opendir(weapons_directory);
    if (!directory)
        return 0;
    int found = 0;
    struct dirent *entry;
    while (!found && (entry = readdir(directory)) != NULL) {
        if (entry->d_name[0] == '.')
            continue;
        char candidate[RT_SHADOW_PATH_MAX];
        snprintf(candidate, sizeof candidate, "WEAPONS/%s/WEAPON.QVM", entry->d_name);
        char host[RT_SHADOW_PATH_MAX];
        if (rt_shadow_find(candidate, host, sizeof host)) {
            snprintf(relative, size, "%s", candidate);
            found = 1;
        }
    }
    closedir(directory);
    return found;
}
