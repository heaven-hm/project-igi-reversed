/* Game viewer: the runtime's window, device and renderer with no flow screen,
 * showing one model loaded through the game's own loader.
 *
 *  igi1 <game dir> --viewer <model> [--capture <file>] [--frames <n>]
 *
 * The viewer takes the boot over at Game_Start (0x00401000): it runs the
 * engine's own Modules_Open (which opens the display and brings the renderer
 * up), sets the display mode, loads the named model with ModelFile_Load and
 * draws it in a viewport of its own until --frames frames have been presented.
 * With no --viewer on the command line nothing here runs and the game boots
 * as it always does.
 */
#ifndef IGI_VIEWER_H
#define IGI_VIEWER_H

#include <stdint.h>

typedef struct ViewerConfig {
    const char *model;      /* the model to show ("" = not a viewer run) */
    const char *model_file; /* the .mtp container it lives in ("COMMON") */
    const char *model_dir;  /* the directory that holds the container ("COMMON/") */
    const char *capture;    /* file the last presented frame is written to */
    int frames;             /* frames presented before the viewer ends */
} ViewerConfig;

extern ViewerConfig g_viewer_config;

/* A viewer run was asked for on the command line. */
int viewer_requested(void);

/* Run the viewer from the Game_Start entry hook: engine bring-up, the model,
 * the frame loop and the capture.  Returns the value AppMain_WinMain sees
 * from Game_Start (0 ends the game's frame loop, so the window is torn down
 * by the game's own teardown). */
uint32_t viewer_run(void);

/* Load the named model and build the world, camera, viewport and object that
 * draw it (runtime/src/viewer_model.c).  Returns 0 on success. */
int viewer_model_init(const char *model);

/* Draw one frame of the scene and present it (runtime/src/viewer_model.c). */
void viewer_model_frame(void);

/* Asks the renderer to write the next presented frame to `path` instead of
 * taking a screenshot by its own rules (shim/src/render_gl.c). */
void render_request_capture(const char *path);

#endif
