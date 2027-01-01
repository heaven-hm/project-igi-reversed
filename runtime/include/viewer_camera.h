/* Game Runtime viewer free camera.
 *
 * The scene camera (viewer_scene.c) frames the model once; the free camera
 * moves it from the input the game's own input path produces. Nothing about
 * the keys is written here: the bindings are the player's own, read out of the
 * game's configuration script (`config.qvm`, run through the script VM by the
 * game's `Config_Read`) into the profile key table, and the key and mouse
 * state is the DirectInput state the game's own `Keyboard_Update` and
 * `Mouse_Update` read.
 *
 * The chain, per frame:
 *
 *   Keyboard_Update, Mouse_Update   fill the keyboard array (0x00c28c62) and
 *                                   the mouse deltas (/0x00c28f84, /0x00c28f88)
 *   Controller_Update(port 0)       the game's own input handler matches the
 *                                   profile's binding table against that state
 *                                   and leaves the action mask at
 *                                   controller+0x1c and the mouse axes at
 *                                   controller+0x4/+0x8 (the same words
 *                                   `HumanPlayerInput_ReadChannels` reads)
 *   viewer_camera_frame             applies the actions found in the mask to
 *                                   the scene camera
 *
 * The camera actions are the game's own action names from the configuration
 * table (`Config_GetAction`): MoveUp/MoveDown (forward/back), MoveLeft/
 * MoveRight (strafe), Jump/Crouch (rise/sink), ToggleWalkRun (fast), ZoomIn/
 * ZoomOut (field of view). The keys behind those actions are whatever
 * `config.qvm` binds them to, so rebinding the game rebinds the viewer camera.
 */
#ifndef IGI_VIEWER_CAMERA_H
#define IGI_VIEWER_CAMERA_H

#include "viewer_scene.h"

/* Resolve the player's bindings through the game's own configuration script,
 * install them in input port 0 and log the resolved action table. Runs after
 * `Modules_Open` (the keyboard and mouse devices exist) and after the scene
 * placed the camera. `model_radius` is the model bound the camera framed
 * (0: 1.0). Returns 0 when the camera input is live, -1 when it is off. */
int viewer_camera_init(const ViewerSceneConfig *config, float model_radius);

/* Read one frame of input through the game's own input path and move the
 * scene camera. A no-op when the input is off (the camera then stays exactly
 * where the scene placed it, so a capture without input is unchanged). */
void viewer_camera_frame(void);

#endif
