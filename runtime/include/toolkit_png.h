/* Minimal PNG writer for the reversed toolkit screenshot capture.
 *
 * The project links no image library, so the encoder writes a standard PNG
 * (8-bit RGBA, no interlace) with the zlib "stored" deflate blocks: the file is
 * larger than a compressed one but decodes with any PNG reader and needs no
 * dependency.  Pixels are top-down RGBA8, width * height * 4 bytes.
 */
#ifndef IGI_TOOLKIT_PNG_H
#define IGI_TOOLKIT_PNG_H

#include <stdint.h>

/* Write `pixels` (width x height, RGBA8, rows top-down) to `path`.  Returns 0
 * on success and -1 when the path cannot be opened or the arguments are not a
 * usable image size. */
int toolkit_png_write_rgba(const char *path, const uint8_t *pixels, int width, int height);

#endif
