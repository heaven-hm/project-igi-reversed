/*
 * project-igi-reversed — the Game Runtime script shadow directory.
 * See runtime/include/runtime_shadow.h for the contract.
 */
#include "runtime_shadow.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <direct.h>
#define shadow_strcasecmp _stricmp
#define shadow_mkdir(path) _mkdir(path)
#else
#include <strings.h>
#include <sys/types.h>
#define shadow_strcasecmp strcasecmp
#define shadow_mkdir(path) mkdir(path, 0755)
#endif

static char g_shadow_dir[RT_SHADOW_PATH_MAX];

int rt_shadow_set_dir(const char *directory)
{
    if (!directory || !*directory) {
        g_shadow_dir[0] = '\0';
        return 0;
    }
    size_t length = strlen(directory);
    while (length > 1 && (directory[length - 1] == '/' || directory[length - 1] == '\\'))
        length--;
    if (length >= sizeof(g_shadow_dir))
        return -1;
    memcpy(g_shadow_dir, directory, length);
    g_shadow_dir[length] = '\0';
    return 0;
}

const char *rt_shadow_dir(void)
{
    return g_shadow_dir;
}

int rt_shadow_configured(void)
{
    return g_shadow_dir[0] != '\0';
}

/* Finds `name` in `directory` ignoring case; writes the entry's own spelling. */
static int shadow_match_entry(const char *directory, const char *name, char *matched, size_t size)
{
    DIR *dir = opendir(directory[0] ? directory : ".");
    if (!dir)
        return 0;
    int found = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (shadow_strcasecmp(entry->d_name, name) == 0) {
            snprintf(matched, size, "%s", entry->d_name);
            found = 1;
            break;
        }
    }
    closedir(dir);
    return found;
}

/* Walks `relative` below the shadow directory one segment at a time.  Exact
 * spelling is tried first; a miss falls back to a case-insensitive directory
 * scan.  At the end the target must be a regular file (want_directory = 0) or a
 * directory (want_directory = 1). */
static int shadow_walk(const char *relative, char *out, size_t size, int want_directory)
{
    if (!g_shadow_dir[0] || !relative || !*relative || !out || size == 0)
        return 0;
    char current[RT_SHADOW_PATH_MAX];
    snprintf(current, sizeof(current), "%s", g_shadow_dir);
    const char *cursor = relative;
    while (*cursor) {
        while (*cursor == '/' || *cursor == '\\')
            cursor++;
        if (!*cursor)
            break;
        const char *start = cursor;
        while (*cursor && *cursor != '/' && *cursor != '\\')
            cursor++;
        size_t length = (size_t)(cursor - start);
        if (length == 0 || length >= 256)
            return 0;
        char segment[256];
        memcpy(segment, start, length);
        segment[length] = '\0';
        if (strcmp(segment, ".") == 0)
            continue;
        if (strcmp(segment, "..") == 0)
            return 0;
        char candidate[RT_SHADOW_PATH_MAX];
        if (snprintf(candidate, sizeof(candidate), "%s/%s", current, segment) >= (int)sizeof(candidate))
            return 0;
        struct stat info;
        if (stat(candidate, &info) == 0) {
            snprintf(current, sizeof(current), "%s", candidate);
            continue;
        }
        char matched[256];
        if (!shadow_match_entry(current, segment, matched, sizeof(matched)))
            return 0;
        char matched_path[RT_SHADOW_PATH_MAX];
        if (snprintf(matched_path, sizeof(matched_path), "%s/%s", current, matched) >= (int)sizeof(matched_path))
            return 0;
        snprintf(current, sizeof(current), "%s", matched_path);
    }
    struct stat info;
    if (stat(current, &info) != 0)
        return 0;
    if (want_directory ? !S_ISDIR(info.st_mode) : !S_ISREG(info.st_mode))
        return 0;
    if (strlen(current) + 1 > size)
        return 0;
    snprintf(out, size, "%s", current);
    return 1;
}

int rt_shadow_find(const char *relative, char *out, size_t size)
{
    return shadow_walk(relative, out, size, 0);
}

int rt_shadow_find_directory(const char *relative, char *out, size_t size)
{
    return shadow_walk(relative, out, size, 1);
}

/* 1 when only separators remain in `cursor`. */
static int shadow_at_end(const char *cursor)
{
    while (*cursor == '/' || *cursor == '\\')
        cursor++;
    return *cursor == '\0';
}

int rt_shadow_write_path(const char *relative, char *out, size_t size)
{
    if (!g_shadow_dir[0] || !relative || !*relative || !out || size == 0)
        return 0;
    char current[RT_SHADOW_PATH_MAX];
    snprintf(current, sizeof(current), "%s", g_shadow_dir);
    const char *cursor = relative;
    while (*cursor) {
        while (*cursor == '/' || *cursor == '\\')
            cursor++;
        if (!*cursor)
            break;
        const char *start = cursor;
        while (*cursor && *cursor != '/' && *cursor != '\\')
            cursor++;
        size_t length = (size_t)(cursor - start);
        if (length == 0 || length >= 256)
            return 0;
        char segment[256];
        memcpy(segment, start, length);
        segment[length] = '\0';
        if (strcmp(segment, ".") == 0)
            continue;
        if (strcmp(segment, "..") == 0)
            return 0;
        char candidate[RT_SHADOW_PATH_MAX];
        if (snprintf(candidate, sizeof(candidate), "%s/%s", current, segment) >= (int)sizeof(candidate))
            return 0;
        struct stat info;
        if (stat(candidate, &info) == 0) {
            snprintf(current, sizeof(current), "%s", candidate);
            continue;
        }
        char matched[256];
        if (shadow_match_entry(current, segment, matched, sizeof(matched))) {
            char matched_path[RT_SHADOW_PATH_MAX];
            if (snprintf(matched_path, sizeof(matched_path), "%s/%s", current, matched) >= (int)sizeof(matched_path))
                return 0;
            snprintf(current, sizeof(current), "%s", matched_path);
            continue;
        }
        if (shadow_at_end(cursor)) {
            /* The final component is the file itself: the open creates it. */
            snprintf(current, sizeof(current), "%s", candidate);
            break;
        }
        if (shadow_mkdir(candidate) != 0 && errno != EEXIST)
            return 0;
        snprintf(current, sizeof(current), "%s", candidate);
    }
    if (strlen(current) + 1 > size)
        return 0;
    snprintf(out, size, "%s", current);
    return 1;
}
