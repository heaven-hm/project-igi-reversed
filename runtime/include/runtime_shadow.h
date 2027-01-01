/*
 * project-igi-reversed — the Game Runtime script shadow directory.
 *
 * A shadow directory mirrors the game folder: a file placed at the same relative
 * path under the shadow directory is what the runtime reads instead of the
 * game install's own copy, so an edited script (or model, sound, any game file)
 * wins without touching the install.  Writes go to the shadow directory too,
 * so a shadowed run never modifies the game folder.
 *
 *     igi1vm start runtime-cli level3 --shadow ~/IGI-edits
 *     ~/IGI-edits/MISSIONS/location0/LEVEL3/MISSION.QVM   ; read instead of the install's
 *
 * The directory is set once per run by the Game Runtime CLI (--shadow, the
 * `shadow` key of the [<name>] / [runtime] ini block, or IGI_SHADOW) and read
 * by the Win32 file shim through rt_shadow_find().
 */
#ifndef IGI_RUNTIME_SHADOW_H
#define IGI_RUNTIME_SHADOW_H

#include <stddef.h>

#define RT_SHADOW_PATH_MAX 1024

/* Set the shadow directory ("" or NULL turns it off).  The path is used as
 * given: the CLI resolves it before configuring it.  Returns 0 on success, -1
 * when the path does not fit. */
int rt_shadow_set_dir(const char *directory);

/* The configured shadow directory, or "" when none is. */
const char *rt_shadow_dir(void);

/* 1 when a shadow directory is configured. */
int rt_shadow_configured(void);

/* Look the '/'-separated game-relative path `relative` up in the shadow
 * directory.  Returns 1 and writes the host path of the shadow copy into `out`
 * when the file exists; 0 otherwise.  Matching is case-insensitive per path
 * segment (the game's paths are Windows-authored); a `..` segment is refused,
 * so a lookup cannot leave the shadow directory. */
int rt_shadow_find(const char *relative, char *out, size_t size);

/* The same lookup for a directory (used by FindFirstFileA to list the shadow
 * directory's entries alongside the install's).  Returns 1 when the directory
 * exists in the shadow tree. */
int rt_shadow_find_directory(const char *relative, char *out, size_t size);

/* The host path a write to `relative` goes to while a shadow directory is
 * configured: the same relative path under the shadow directory, with missing
 * parent folders created.  Returns 1 and writes the path to `out` (the caller
 * writes there instead of the install); 0 when no shadow directory is set.
 * This is what keeps the game install untouched by a shadowed run. */
int rt_shadow_write_path(const char *relative, char *out, size_t size);

#endif
