/* Reversed toolkit: command console for hybrid runs. */
#include "toolkit_console.h"
#include "toolkit_cheats.h"
#include "runtime.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ToolkitConsoleVariable toolkit_console_variables[TOOLKIT_CONSOLE_VARIABLES];

void toolkit_console_reset(void)
{
    memset(toolkit_console_variables, 0, sizeof(toolkit_console_variables));
}

int toolkit_console_enabled(void)
{
    return g_rt_config.toolkit_enabled && g_rt_config.toolkit_console;
}

int toolkit_console_key_matches(const char *key_name)
{
    const char *configured = g_rt_config.toolkit_console_key;
    if (!configured[0])
        configured = "F10";
    if (!key_name)
        return 0;
    while (*configured && *key_name) {
        if (tolower((unsigned char)*configured) != tolower((unsigned char)*key_name))
            return 0;
        configured++;
        key_name++;
    }
    return *configured == '\0' && *key_name == '\0';
}

uint8_t toolkit_console_key_dik(void)
{
    const char *configured = g_rt_config.toolkit_console_key;
    if (!configured[0])
        configured = "F10";
    if (tolower((unsigned char)configured[0]) != 'f')
        return 0;
    char *end = NULL;
    long number = strtol(configured + 1, &end, 10);
    if (!end || *end || number < 1 || number > 12)
        return 0;
    if (number <= 10)
        return (uint8_t)(0x3B + (number - 1));
    return (uint8_t)(number == 11 ? 0x57 : 0x58);
}

static int toolkit_console_ieq(const char *left, const char *right)
{
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right))
            return 0;
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

/* Addresses are hex, with or without the 0x prefix. */
static int toolkit_parse_address(const char *text, uint32_t *out)
{
    if (!text || !*text)
        return 0;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
        text += 2;
    if (!*text)
        return 0;
    char *end = NULL;
    unsigned long value = strtoul(text, &end, 16);
    if (!end || *end || value > 0xFFFFFFFFul)
        return 0;
    *out = (uint32_t)value;
    return 1;
}

/* Values accept decimal or 0x hex. */
static int toolkit_parse_value(const char *text, int64_t *out)
{
    if (!text || !*text)
        return 0;
    char *end = NULL;
    long long value = strtoll(text, &end, 0);
    if (!end || *end)
        return 0;
    *out = (int64_t)value;
    return 1;
}

static int toolkit_guest_range_ok(uint32_t address, uint32_t length)
{
    return address >= GUEST_NULL_GUARD && address <= g_guest_mem_size &&
           length <= g_guest_mem_size - address;
}

static ToolkitConsoleVariable *toolkit_find_variable(const char *name, int create)
{
    for (int index = 0; index < TOOLKIT_CONSOLE_VARIABLES; index++) {
        if (toolkit_console_variables[index].used &&
            strcmp(toolkit_console_variables[index].name, name) == 0)
            return &toolkit_console_variables[index];
    }
    if (!create)
        return NULL;
    for (int index = 0; index < TOOLKIT_CONSOLE_VARIABLES; index++) {
        if (!toolkit_console_variables[index].used) {
            ToolkitConsoleVariable *variable = &toolkit_console_variables[index];
            snprintf(variable->name, sizeof(variable->name), "%s", name);
            variable->value = 0;
            variable->used = 1;
            return variable;
        }
    }
    return NULL;
}

static void toolkit_console_help(void)
{
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-console: set <name> <value> | get <name> | "
                   "mem.read <address> [length] | mem.write <address> <value> [width]");
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                   "toolkit-console: call <native> [arg ...] | cheat god|ammo on|off | "
                   "cheat slow <percent> | teleport <x> <y> <z> | weapon <id> [amount] | "
                   "spawn (stub) | help");
}

static int toolkit_console_mem_read(const char *address_text, const char *length_text)
{
    uint32_t address = 0;
    if (!toolkit_parse_address(address_text, &address)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.read: bad address '%s'",
                       address_text ? address_text : "");
        return -1;
    }
    uint32_t length = 16u;
    if (length_text) {
        int64_t parsed = 0;
        if (!toolkit_parse_value(length_text, &parsed) || parsed <= 0 || parsed > 64) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.read: bad length '%s'",
                           length_text);
            return -1;
        }
        length = (uint32_t)parsed;
    }
    if (!toolkit_guest_range_ok(address, length)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: mem.read: %08X+%u is outside guest memory", address, length);
        return -1;
    }
    char dump[64 * 3 + 1];
    size_t used = 0;
    for (uint32_t offset = 0; offset < length && used + 4u < sizeof(dump); offset++) {
        used += (size_t)snprintf(dump + used, sizeof(dump) - used, "%s%02X",
                                 offset ? " " : "", g_mem[address + offset]);
    }
    dump[used] = '\0';
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mem.read %08X [%u] = %s", address,
                   length, dump);
    return 0;
}

static int toolkit_console_mem_write(const char *address_text, const char *value_text,
                                     const char *width_text)
{
    uint32_t address = 0;
    int64_t value = 0;
    int64_t width = 4;
    if (!toolkit_parse_address(address_text, &address)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.write: bad address '%s'",
                       address_text ? address_text : "");
        return -1;
    }
    if (!toolkit_parse_value(value_text, &value)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.write: bad value '%s'",
                       value_text ? value_text : "");
        return -1;
    }
    if (width_text && (!toolkit_parse_value(width_text, &width) || (width != 1 && width != 2 && width != 4))) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.write: width must be 1, 2 or 4");
        return -1;
    }
    if (!toolkit_guest_range_ok(address, (uint32_t)width)) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: mem.write: %08X+%d is outside guest memory", address,
                       (int)width);
        return -1;
    }
    uint32_t word = (uint32_t)value;
    for (int64_t byte = 0; byte < width; byte++)
        g_mem[address + (uint32_t)byte] = (uint8_t)(word >> (8 * byte));
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: mem.write %08X = %.*X (%d byte%s)",
                   address, (int)(width * 2), (unsigned)(word & (width == 4 ? 0xFFFFFFFFu
                                                              : (1u << (8 * width)) - 1u)),
                   (int)width, width == 1 ? "" : "s");
    return 0;
}

static const SrcFuncMeta *toolkit_find_native(const char *name, uint32_t *address_out)
{
    uint32_t address = 0;
    if (toolkit_parse_address(name, &address)) {
        const SrcFuncMeta *meta = src_active_lookup(address);
        if (meta) {
            *address_out = address;
            return meta;
        }
        return NULL;
    }
    for (uint32_t index = 0; index < g_src_active_meta_count; index++) {
        const SrcFuncMeta *meta = &g_src_active_meta[index];
        if (meta->name && toolkit_console_ieq(meta->name, name)) {
            *address_out = meta->addr;
            return meta;
        }
    }
    return NULL;
}

static int toolkit_console_call(const char *name, char **argument_texts, int argument_count)
{
    uint32_t address = 0;
    const SrcFuncMeta *meta = toolkit_find_native(name, &address);
    if (!meta) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: call: '%s' is not a registered native", name ? name : "");
        return -1;
    }
    if (argument_count > TOOLKIT_CONSOLE_MAX_ARGS || argument_count > (int)meta->nargs) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: call: %s takes %u argument(s), %d given", meta->name,
                       (unsigned)meta->nargs, argument_count);
        return -1;
    }
    uint32_t arguments[TOOLKIT_CONSOLE_MAX_ARGS];
    for (int index = 0; index < argument_count; index++) {
        int64_t value = 0;
        if (!toolkit_parse_value(argument_texts[index], &value)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: call: bad argument '%s'",
                           argument_texts[index]);
            return -1;
        }
        arguments[index] = (uint32_t)value;
    }
    Ctx *context = rt_current_ctx();
    if (!context) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: call: no active guest context");
        return -1;
    }
    uint32_t result = guest_call(context, address, argument_count, arguments);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: call %s @ %08X (%d arg%s) = %08X",
                   meta->name, address, argument_count, argument_count == 1 ? "" : "s", result);
    return 0;
}

static int toolkit_console_toggle(const char *text)
{
    if (toolkit_console_ieq(text, "on") || toolkit_console_ieq(text, "1") ||
        toolkit_console_ieq(text, "true"))
        return 1;
    if (toolkit_console_ieq(text, "off") || toolkit_console_ieq(text, "0") ||
        toolkit_console_ieq(text, "false"))
        return 0;
    return -1;
}

static int toolkit_console_cheat(int token_count, char **tokens)
{
    if (token_count == 1) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO,
                       "toolkit-console: cheats god=%d ammo=%d slow=%d%% teleport=%d weapon=%d",
                       toolkit_cheat_god_enabled(), toolkit_cheat_ammo_enabled(),
                       toolkit_cheat_slow_percent(), toolkit_cheat_teleport_pending(),
                       toolkit_cheat_weapon_pending());
        return 0;
    }
    if (toolkit_console_ieq(tokens[1], "god") || toolkit_console_ieq(tokens[1], "ammo")) {
        int toggle = token_count == 3 ? toolkit_console_toggle(tokens[2]) : -1;
        if (toggle < 0) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: cheat %s needs on or off",
                           tokens[1]);
            return -1;
        }
        if (toolkit_console_ieq(tokens[1], "god"))
            toolkit_cheat_god(toggle);
        else
            toolkit_cheat_ammo(toggle);
        return 0;
    }
    if (toolkit_console_ieq(tokens[1], "slow")) {
        if (token_count == 3 && toolkit_console_ieq(tokens[2], "off")) {
            toolkit_cheat_slow(100);
            return 0;
        }
        int64_t percent = 0;
        if (token_count != 3 || !toolkit_parse_value(tokens[2], &percent) || percent < 5 ||
            percent > 100) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: cheat slow needs a percentage 5..100 or off");
            return -1;
        }
        toolkit_cheat_slow((int)percent);
        return 0;
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: unknown cheat '%s'", tokens[1]);
    return -1;
}

int toolkit_console_execute(const char *line)
{
    char buffer[512];
    if (!line)
        return -1;
    snprintf(buffer, sizeof(buffer), "%s", line);
    char *cursor = buffer;
    while (*cursor && isspace((unsigned char)*cursor))
        cursor++;
    char *end = cursor + strlen(cursor);
    while (end > cursor && isspace((unsigned char)end[-1]))
        *--end = '\0';
    if (!*cursor || *cursor == '#' || *cursor == ';')
        return 0;

    char *tokens[6];
    int token_count = 0;
    while (*cursor && token_count < 6) {
        tokens[token_count++] = cursor;
        while (*cursor && !isspace((unsigned char)*cursor))
            cursor++;
        if (*cursor)
            *cursor++ = '\0';
        while (*cursor && isspace((unsigned char)*cursor))
            cursor++;
    }
    const char *command = tokens[0];

    if (toolkit_console_ieq(command, "help")) {
        toolkit_console_help();
        return 0;
    }
    if (toolkit_console_ieq(command, "set")) {
        if (token_count != 3) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: set needs a name and a value");
            return -1;
        }
        int64_t value = 0;
        if (!toolkit_parse_value(tokens[2], &value)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: set: bad value '%s'", tokens[2]);
            return -1;
        }
        if (strlen(tokens[1]) >= TOOLKIT_CONSOLE_NAME) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: set: name too long");
            return -1;
        }
        ToolkitConsoleVariable *variable = toolkit_find_variable(tokens[1], 1);
        if (!variable) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: set: all %d variables are in use", TOOLKIT_CONSOLE_VARIABLES);
            return -1;
        }
        variable->value = value;
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: set %s = %lld", variable->name,
                       (long long)variable->value);
        return 0;
    }
    if (toolkit_console_ieq(command, "get")) {
        if (token_count != 2) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: get needs a name");
            return -1;
        }
        ToolkitConsoleVariable *variable = toolkit_find_variable(tokens[1], 0);
        if (!variable) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: get: no variable named '%s'",
                           tokens[1]);
            return -1;
        }
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: %s = %lld", variable->name,
                       (long long)variable->value);
        return 0;
    }
    if (toolkit_console_ieq(command, "mem.read")) {
        if (token_count < 2 || token_count > 3) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: mem.read needs an address");
            return -1;
        }
        return toolkit_console_mem_read(tokens[1], token_count == 3 ? tokens[2] : NULL);
    }
    if (toolkit_console_ieq(command, "mem.write")) {
        if (token_count < 3 || token_count > 4) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: mem.write needs an address and a value");
            return -1;
        }
        return toolkit_console_mem_write(tokens[1], tokens[2], token_count == 4 ? tokens[3] : NULL);
    }
    if (toolkit_console_ieq(command, "call")) {
        if (token_count < 2) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: call needs a native name");
            return -1;
        }
        return toolkit_console_call(tokens[1], &tokens[2], token_count - 2);
    }
    if (toolkit_console_ieq(command, "spawn")) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: spawn is a stub in this wave; it lands with the cheats wave");
        return -1;
    }
    if (toolkit_console_ieq(command, "cheat")) {
        return toolkit_console_cheat(token_count, tokens);
    }
    if (toolkit_console_ieq(command, "teleport")) {
        if (token_count != 4) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: teleport needs x y z (world units)");
            return -1;
        }
        double coordinates[3];
        for (int index = 0; index < 3; index++) {
            char *end = NULL;
            coordinates[index] = strtod(tokens[index + 1], &end);
            if (!end || *end) {
                rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: teleport: bad coordinate '%s'",
                               tokens[index + 1]);
                return -1;
            }
        }
        return toolkit_cheat_teleport(coordinates[0], coordinates[1], coordinates[2]);
    }
    if (toolkit_console_ieq(command, "weapon")) {
        if (token_count < 2 || token_count > 3) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                           "toolkit-console: weapon needs an ammo/weapon id and an optional amount");
            return -1;
        }
        int64_t weapon_id = 0, amount = 1;
        if (!toolkit_parse_value(tokens[1], &weapon_id) || weapon_id < 0 || weapon_id > 0xFFFF) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: weapon: bad id '%s'", tokens[1]);
            return -1;
        }
        if (token_count == 3 && (!toolkit_parse_value(tokens[2], &amount) || amount <= 0 || amount > 100000)) {
            rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: weapon: bad amount '%s'", tokens[2]);
            return -1;
        }
        return toolkit_cheat_weapon((int)weapon_id, (int)amount);
    }
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: unknown command '%s'", command);
    return -1;
}

int toolkit_console_run_file(const char *path)
{
    if (!path || !*path)
        return -1;
    FILE *file = fopen(path, "r");
    if (!file)
        return -1;
    char line[512];
    int failures = 0;
    int commands = 0;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '\0')
            continue;
        int result = toolkit_console_execute(line);
        if (result < 0)
            failures++;
        else if (line[0] != '\n')
            commands++;
    }
    fclose(file);
    rt_log_cat_now(RT_CAT_CORE, RT_LOG_INFO, "toolkit-console: %s: %d command(s), %d failed", path,
                   commands, failures);
    return failures;
}

void toolkit_console_run_startup(void)
{
    if (!toolkit_console_enabled())
        return;
    const char *path = g_rt_config.toolkit_console_file;
    if (!path[0]) {
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN,
                       "toolkit-console: console is enabled but no console_file is configured");
        return;
    }
    if (toolkit_console_run_file(path) < 0)
        rt_log_cat_now(RT_CAT_CORE, RT_LOG_WARN, "toolkit-console: cannot open command file '%s'",
                       path);
}
