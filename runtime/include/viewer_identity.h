/* Game Runtime viewer: the one-line start-of-run identity log.
 *
 * A wrong default — a typo'd `kind`, a missing [section], a stale asset or
 * weapon id — must be visible the moment a run starts.  The line says what the
 * run will show (section, kind and its presentation, the asset / weapon id and
 * the file the asset comes from) and where that identity came from: the ini
 * file and section that supplied it, or the command line when no section
 * exists.  A kind that fell back to the model default is called out in the same
 * line.
 */
#ifndef IGI_VIEWER_IDENTITY_H
#define IGI_VIEWER_IDENTITY_H

#include <stddef.h>

/* viewer.h declares the Game_Start hook in terms of Ctx; this formatter needs
 * only ViewerConfig, so it does not pull in the guest context header. */
typedef struct Ctx Ctx;

#include "viewer.h"

/* Formats the startup identity line into `out` (always NUL-terminated).
 * Returns the number of characters written, excluding the terminator. */
int viewer_identity_line(const ViewerConfig *config, char *out, size_t size);

#endif
