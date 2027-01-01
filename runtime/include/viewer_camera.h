/* Game Runtime viewer camera look.
 *
 * The scene camera (viewer_scene.c) frames the model once; this module turns
 * the player's mouse into the camera's look direction using the game's own
 * code. Nothing about the input is written here:
 *
 *   Config_Read("LOCAL:config.qsc")   runs the game's configuration script
 *                                     (config.qvm) through the script VM so
 *                                     the player's profile holds their keys
 *   InputPort_Setup(0, ...)           installs that profile key table in input
 *                                     port 0, as the game's flow and level
 *                                     start do
 *   Keyboard_Update, Mouse_Update,    read the keyboard array and the mouse
 *   Controller_Update                 deltas and leave the mouse axes at
 *                                     controller+0x4/+0x8 (the words
 *                                     `HumanPlayerInput_ReadChannels` reads)
 *   HumanCamera_MovementControlInput  turns those axes into the camera's yaw
 *                                     and pitch with the game's constants,
 *                                     its pitch clamp and the player's
 *                                     invert-mouse profile switch
 *
 * Gap (owner rule, 2027-01-01: game natives only): translating the camera
 * (walking, strafing, rising, zooming) has no level-less game path to call —
 * the game's own movement is `HumanCamera_MovementUpdate`, which collides the
 * camera against the level through `HumanCamera_IsBlocked`, and its free
 * camera (`FreeCamera_Run`) only submits a camera record and reads no input.
 * So the viewer camera looks around but does not move, and the movement keys
 * bound in config.qvm are reported as a gap rather than reimplemented here.
 */
#ifndef IGI_VIEWER_CAMERA_H
#define IGI_VIEWER_CAMERA_H

#include "viewer_scene.h"

/* Load the player's profile through the game's own configuration script, put
 * it in input port 0 and seed the look record from the camera the scene
 * placed. Runs after `Modules_Open` (the keyboard and mouse devices exist).
 * Returns 0 when the look is live, -1 when it is off. */
int viewer_camera_init(const ViewerSceneConfig *config);

/* Read one frame of input through the game's own input path and apply the
 * game's own camera look to the scene camera. A no-op when the input is off or
 * the mouse did not move, so a capture without input is unchanged. */
void viewer_camera_frame(void);

#endif
