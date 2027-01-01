/*
 * project-igi-reversed — igi1vm.ini reader for the Game Runtime CLI host.
 * See runtime/include/runtime_vm.h for the file's shape.
 */
#include "runtime_vm.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RT_VM_SECTIONS 16

static RtVmSection g_vm_sections[RT_VM_SECTIONS];
static int g_vm_section_count;
static char g_vm_default[RT_VM_NAME_MAX];
static RtVmSection g_vm_selected;
static int g_vm_active;
static char g_vm_error[256];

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

static RtVmSection *vm_find(const char *name)
{
    for (int index = 0; index < g_vm_section_count; index++)
        if (strcmp(g_vm_sections[index].name, name) == 0)
            return &g_vm_sections[index];
    if (g_vm_section_count >= RT_VM_SECTIONS)
        return NULL;
    RtVmSection *section = &g_vm_sections[g_vm_section_count++];
    memset(section, 0, sizeof(*section));
    snprintf(section->name, sizeof(section->name), "%s", name);
    return section;
}

int rt_vm_load(const char *game_dir, const char *section_name)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/igi1vm.ini", game_dir && *game_dir ? game_dir : ".");

    g_vm_section_count = 0;
    g_vm_default[0] = '\0';
    g_vm_error[0] = '\0';
    g_vm_active = 0;
    memset(&g_vm_selected, 0, sizeof(g_vm_selected));

    FILE *file = fopen(path, "r");
    if (!file) {
        snprintf(g_vm_error, sizeof(g_vm_error), "cannot open %s", path);
        return -1;
    }

    RtVmSection *current = NULL;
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
                fclose(file);
                return -1;
            }
            *close = '\0';
            current = vm_find(line + 1);
            if (!current) {
                snprintf(g_vm_error, sizeof(g_vm_error), "%s:%d: too many sections", path, line_number);
                fclose(file);
                return -1;
            }
            continue;
        }
        if (!current)
            continue;
        char *equals = strchr(line, '=');
        if (!equals)
            continue;
        *equals = '\0';
        char *key = line;
        char *value = equals + 1;
        vm_trim(key);
        vm_trim(value);

        if (strcmp(current->name, "runtime") == 0) {
            if (strcmp(key, "active") == 0 || strcmp(key, "runtime") == 0)
                snprintf(g_vm_default, sizeof(g_vm_default), "%s", value);
            continue;
        }
        if (strcmp(key, "kind") == 0)
            snprintf(current->kind, sizeof(current->kind), "%s", value);
        else if (strcmp(key, "asset") == 0 || strcmp(key, "model") == 0)
            snprintf(current->asset, sizeof(current->asset), "%s", value);
        else if (strcmp(key, "capture") == 0 || strcmp(key, "capture_file") == 0)
            snprintf(current->capture, sizeof(current->capture), "%s", value);
        else if (strcmp(key, "width") == 0)
            current->width = atoi(value);
        else if (strcmp(key, "height") == 0)
            current->height = atoi(value);
        else if (strcmp(key, "frames") == 0)
            current->frames = atoi(value);
        else if (strcmp(key, "seconds") == 0)
            current->seconds = atoi(value);
    }
    fclose(file);

    const char *wanted = section_name && *section_name ? section_name : g_vm_default;
    if (!wanted || !*wanted) {
        snprintf(g_vm_error, sizeof(g_vm_error), "%s: no runtime named (use --runtime <section>)", path);
        return -1;
    }
    for (int index = 0; index < g_vm_section_count; index++) {
        if (strcmp(g_vm_sections[index].name, wanted) == 0) {
            g_vm_selected = g_vm_sections[index];
            g_vm_active = 1;
            return 0;
        }
    }
    snprintf(g_vm_error, sizeof(g_vm_error), "%s: no [%s] runtime block", path, wanted);
    return -1;
}

const RtVmSection *rt_vm_section(void)
{
    return g_vm_active ? &g_vm_selected : NULL;
}

int rt_vm_active(void)
{
    return g_vm_active;
}

void rt_vm_set_capture(const char *path)
{
    if (g_vm_active && path)
        snprintf(g_vm_selected.capture, sizeof(g_vm_selected.capture), "%s", path);
}

const char *rt_vm_error(void)
{
    return g_vm_error;
}
