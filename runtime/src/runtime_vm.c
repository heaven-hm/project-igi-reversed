/*
 * project-igi-reversed — igi1vm.ini reader for the VM Runtime.
 * See runtime/include/runtime_vm.h for the file's shape.
 */
#include "runtime_vm.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static RtVmSection g_vm_sections[RT_VM_MAX_SECTIONS];
static int g_vm_section_count;
static char g_vm_default[RT_VM_NAME_MAX];
static char g_vm_default_shadow[RT_VM_SHADOW_MAX];
static RtVmSection g_vm_selected;
static int g_vm_active;
static int g_vm_selected_from_ini;
static char g_vm_error[512];
static char g_vm_ini_path[1200];

static void vm_trim(char *text)
{
    char *start = text;
    while (*start == ' ' || *start == '\t')
        start++;
    size_t length = strlen(start);
    while (length > 0 && (start[length - 1] == ' ' || start[length - 1] == '\t' ||
                          start[length - 1] == '\r' || start[length - 1] == '\n'))
        length--;
    memmove(text, start, length);
    text[length] = '\0';
}

static RtVmSection *vm_find(RtVmSection *sections, int *count, const char *name)
{
    for (int index = 0; index < *count; index++)
        if (strcmp(sections[index].name, name) == 0)
            return &sections[index];
    if (*count >= RT_VM_MAX_SECTIONS)
        return NULL;
    RtVmSection *section = &sections[(*count)++];
    memset(section, 0, sizeof(*section));
    section->hud_health = -1;   /* absent: the game's full starting health */
    snprintf(section->name, sizeof(section->name), "%s", name);
    return section;
}

/* `frames` and `seconds` are the viewer's run budget: they end a viewer run
 * after N frames or N seconds.  A playable section (`kind = game`) is the real
 * game on its own loop, so the ini budget is ignored there: a section switched
 * from a viewer kind to `game` cannot inherit a budget that ends the run
 * early.  An explicit --frames on the command line still applies (rt_vm_set_frames). */
static void vm_drop_playable_budget(RtVmSection *section)
{
    if (strcmp(section->kind, "game") != 0)
        return;
    section->frames = 0;
    section->seconds = 0;
}

/* Parses the ini file into `sections`; `[runtime]` fills the default name.
 * Returns 0 on success, -1 with g_vm_error set. */
static int vm_parse_file(FILE *file, const char *path, RtVmSection *sections,
                         int *count, char *default_name, size_t default_size,
                         char *default_shadow, size_t default_shadow_size)
{
    RtVmSection *current = NULL;
    int in_runtime_block = 0;
    char line[1024];
    int line_number = 0;
    while (fgets(line, sizeof(line), file)) {
        line_number++;
        char *comment = strpbrk(line, ";#");
        if (comment)
            *comment = '\0';
        vm_trim(line);
        if (line[0] == '\0')
            continue;
        if (line[0] == '[') {
            char *close = strchr(line, ']');
            if (!close) {
                snprintf(g_vm_error, sizeof(g_vm_error), "%s:%d: unterminated section", path, line_number);
                return -1;
            }
            *close = '\0';
            in_runtime_block = strcmp(line + 1, "runtime") == 0;
            if (in_runtime_block) {
                current = NULL;   /* the selector block is not a runtime */
                continue;
            }
            current = vm_find(sections, count, line + 1);
            if (!current) {
                snprintf(g_vm_error, sizeof(g_vm_error), "%s:%d: too many runtime sections", path, line_number);
                return -1;
            }
            continue;
        }
        char *equals = strchr(line, '=');
        if (!equals)
            continue;
        *equals = '\0';
        char *key = line;
        char *value = equals + 1;
        vm_trim(key);
        vm_trim(value);

        if (in_runtime_block) {
            if (strcmp(key, "active") == 0 && default_name)
                snprintf(default_name, default_size, "%s", value);
            else if ((strcmp(key, "shadow") == 0 || strcmp(key, "shadow_dir") == 0) &&
                     default_shadow)
                snprintf(default_shadow, default_shadow_size, "%s", value);
            continue;
        }
        if (!current)
            continue;
        if (strcmp(key, "kind") == 0)
            snprintf(current->kind, sizeof(current->kind), "%s", value);
        else if (strcmp(key, "weapon") == 0)
            snprintf(current->hud_weapon, sizeof(current->hud_weapon), "%s", value);
        else if (strcmp(key, "ammo") == 0)
            current->hud_ammo = atoi(value);
        else if (strcmp(key, "mag") == 0)
            current->hud_mag = atoi(value);
        else if (strcmp(key, "health") == 0)
            current->hud_health = atoi(value);
        else if (strcmp(key, "view") == 0)
            snprintf(current->human_view, sizeof(current->human_view), "%s", value);
        else if (strcmp(key, "anim") == 0)
            current->human_anim = atoi(value);
        else if (strcmp(key, "asset") == 0 || strcmp(key, "model") == 0)
            snprintf(current->asset, sizeof(current->asset), "%s", value);
        else if (strcmp(key, "model_dir") == 0)
            snprintf(current->model_dir, sizeof(current->model_dir), "%s", value);
        else if (strcmp(key, "model_file") == 0)
            snprintf(current->model_file, sizeof(current->model_file), "%s", value);
        else if (strcmp(key, "capture") == 0 || strcmp(key, "capture_file") == 0)
            snprintf(current->capture, sizeof(current->capture), "%s", value);
        else if (strcmp(key, "width") == 0)
            current->width = atoi(value);
        else if (strcmp(key, "height") == 0)
            current->height = atoi(value);
        else if (strcmp(key, "display") == 0) {
            int display_width = 0, display_height = 0;
            char separator = 0;
            if (sscanf(value, "%d%c%d", &display_width, &separator, &display_height) == 3 &&
                (separator == 'x' || separator == 'X') && display_width > 0 && display_height > 0) {
                current->display_width = display_width;
                current->display_height = display_height;
            }
        }
        else if (strcmp(key, "frames") == 0)
            current->frames = atoi(value);
        else if (strcmp(key, "seconds") == 0)
            current->seconds = atoi(value);
        else if (strcmp(key, "shadow") == 0 || strcmp(key, "shadow_dir") == 0)
            snprintf(current->shadow, sizeof(current->shadow), "%s", value);
        else if (strcmp(key, "script") == 0 || strcmp(key, "script_file") == 0)
            snprintf(current->script, sizeof(current->script), "%s", value);
        else if (strcmp(key, "level") == 0 || strcmp(key, "mission") == 0)
            current->level = atoi(value);
        else if (strcmp(key, "mode") == 0)
            snprintf(current->mode, sizeof(current->mode), "%s", value);
    }
    for (int index = 0; index < *count; index++)
        vm_drop_playable_budget(&sections[index]);
    return 0;
}

int rt_vm_scan(const char *ini_path, RtVmSection *sections, int max_sections,
               char *active_out, size_t active_size)
{
    if (active_out && active_size)
        active_out[0] = '\0';
    g_vm_error[0] = '\0';
    if (!ini_path || !*ini_path || !sections || max_sections <= 0) {
        snprintf(g_vm_error, sizeof(g_vm_error), "no ini file given");
        return -1;
    }
    FILE *file = fopen(ini_path, "r");
    if (!file) {
        snprintf(g_vm_error, sizeof(g_vm_error), "cannot open %s", ini_path);
        return -1;
    }
    int count = 0;
    int status = vm_parse_file(file, ini_path, sections, &count, active_out, active_size,
                               NULL, 0);
    fclose(file);
    return status < 0 ? -1 : count;
}

int rt_vm_load_file(const char *ini_path, const char *section_name)
{
    g_vm_section_count = 0;
    g_vm_default[0] = '\0';
    g_vm_default_shadow[0] = '\0';
    g_vm_error[0] = '\0';
    g_vm_active = 0;
    g_vm_selected_from_ini = 0;
    g_vm_ini_path[0] = '\0';
    memset(&g_vm_selected, 0, sizeof(g_vm_selected));

    if (!ini_path || !*ini_path) {
        snprintf(g_vm_error, sizeof(g_vm_error), "no ini file given");
        return -1;
    }
    FILE *file = fopen(ini_path, "r");
    if (!file) {
        snprintf(g_vm_error, sizeof(g_vm_error), "cannot open %s", ini_path);
        return -1;
    }
    snprintf(g_vm_ini_path, sizeof(g_vm_ini_path), "%s", ini_path);
    int status = vm_parse_file(file, ini_path, g_vm_sections, &g_vm_section_count,
                               g_vm_default, sizeof(g_vm_default),
                               g_vm_default_shadow, sizeof(g_vm_default_shadow));
    fclose(file);
    if (status < 0)
        return -1;

    const char *wanted = section_name && *section_name ? section_name : g_vm_default;
    if (!wanted || !*wanted) {
        snprintf(g_vm_error, sizeof(g_vm_error), "%s: no runtime named (use --viewer <name> or [runtime] active)", ini_path);
        return -1;
    }
    for (int index = 0; index < g_vm_section_count; index++) {
        if (strcmp(g_vm_sections[index].name, wanted) == 0) {
            g_vm_selected = g_vm_sections[index];
            if (!g_vm_selected.shadow[0] && g_vm_default_shadow[0])
                snprintf(g_vm_selected.shadow, sizeof(g_vm_selected.shadow), "%s",
                         g_vm_default_shadow);
            g_vm_active = 1;
            g_vm_selected_from_ini = 1;
            return 0;
        }
    }
    snprintf(g_vm_error, sizeof(g_vm_error), "%s: no [%s] runtime block", ini_path, wanted);
    return -1;
}

int rt_vm_load(const char *game_dir, const char *section_name)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/igi1vm.ini", game_dir && *game_dir ? game_dir : ".");
    return rt_vm_load_file(path, section_name);
}

void rt_vm_select(const char *name, const char *kind, const char *asset)
{
    memset(&g_vm_selected, 0, sizeof(g_vm_selected));
    g_vm_selected.hud_health = -1;
    snprintf(g_vm_selected.name, sizeof(g_vm_selected.name), "%s", name ? name : "");
    snprintf(g_vm_selected.kind, sizeof(g_vm_selected.kind), "%s", kind ? kind : "");
    snprintf(g_vm_selected.asset, sizeof(g_vm_selected.asset), "%s", asset ? asset : "");
    g_vm_active = 1;
    g_vm_selected_from_ini = 0;
}

const RtVmSection *rt_vm_section(void)
{
    return g_vm_active ? &g_vm_selected : NULL;
}

int rt_vm_active(void)
{
    return g_vm_active;
}

int rt_vm_section_from_ini(void)
{
    return g_vm_selected_from_ini;
}

void rt_vm_set_capture(const char *path)
{
    if (g_vm_active && path)
        snprintf(g_vm_selected.capture, sizeof(g_vm_selected.capture), "%s", path);
}

void rt_vm_set_frames(int frames)
{
    if (g_vm_active)
        g_vm_selected.frames = frames;
}

void rt_vm_set_script(const char *path)
{
    if (g_vm_active && path)
        snprintf(g_vm_selected.script, sizeof(g_vm_selected.script), "%s", path);
}

void rt_vm_set_level(int level)
{
    if (g_vm_active)
        g_vm_selected.level = level;
}

const char *rt_vm_ini_path(void)
{
    return g_vm_ini_path;
}

const char *rt_vm_error(void)
{
    return g_vm_error;
}
