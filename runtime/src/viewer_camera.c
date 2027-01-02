/* Game Runtime viewer camera look.
 *
 * The camera the scene framed can be turned with the player's own mouse,
 * through the game's own code:
 *
 *   Config_Read("LOCAL:config.qsc")  the game's configuration script
 *                                    (compiled from config.qvm) fills the
 *                                    active profile's key table
 *   InputPort_Setup(0, ...)          installs that table in input port 0
 *   Keyboard_Update, Mouse_Update,   read the keyboard and the mouse; the
 *   Controller_Update                controller keeps the mouse axes at
 *                                    +0x4/+0x8 (the game's g_mouse_dx/dy)
 *   HumanCamera_MovementControlInput turns the axes into the camera yaw
 *                                    (+0x10c) and pitch (+0x108) with the
 *                                    game's constants, its pitch clamp and
 *                                    the profile's invert-mouse switch
 *
 * Moving the camera is not implemented: the game's own movement
 * (`HumanCamera_MovementUpdate`) collides against a level and the game's free
 * camera (`FreeCamera_Run`) reads no input, so there is no level-less path to
 * call and no substitute is written here (see viewer_camera.h).
 *
 * The addresses are the US retail v1.0 addresses (IGI.EXE SHA-256
 * dea34892d417715873ea61d7b2ba5556655f1ad65385104348146f9679915a01).
 */
#include "viewer_camera.h"
#include "viewer_scene.h"
#include "runtime.h"
#include "recomp.h"
#include "native.h"
#include "../../src/igi.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Recovered US retail entry points the camera look drives. */
#define ADDR_CONFIG_READ              0x00405850u /* Config_Read(const char *path) */
#define ADDR_PROFILE_GET_KEYS         0x004061C0u /* Profile_GetKeys(void) */
#define ADDR_PROFILE_GET_KEY_COUNT    0x004061E0u /* Profile_GetKeyCount(void) */
#define ADDR_INPUT_PORT_SETUP         0x004ED5E0u /* InputPort_Setup(port, count, bindings, analog, ...) */
#define ADDR_KEYBOARD_UPDATE          0x00490230u /* Keyboard_Update(void) */
#define ADDR_MOUSE_UPDATE             0x0048FC20u /* Mouse_Update(void) */
#define ADDR_CONTROLLER_UPDATE        0x00507EC0u /* Controller_Update(controller, data) */
#define ADDR_CAMERA_CONTROL_INPUT     0x00483390u /* HumanCamera_MovementControlInput(camera) */

/* Input port 0 (the port the game's flow and level start configure): its
 * controller record carries the mouse axes the game's cameras read. */
#define ADDR_INPUT_PORT_CONTROLLER    0x00BC20F0u
#define CONTROLLER_AXIS_X             0x04u
#define CONTROLLER_AXIS_Y             0x08u

/* The analog mode `InputPort_InputHandler` reads the two mouse deltas in. */
#define INPUT_PORT_VIEWER             0
#define INPUT_ANALOG_MOUSE            3

/* The look record `HumanCamera_MovementControlInput` writes: the game's own
 * camera yaw and pitch fields (the two distance fields at +0x110/+0x114 are
 * its zoom distance and stay zero — the viewer does not zoom). */
#define CAMERA_LOOK_RECORD_BYTES      0x120u
#define CAMERA_LOOK_PITCH             0x108u
#define CAMERA_LOOK_YAW               0x10Cu

#define CAMERA_PI 3.14159265358979323846

static int g_camera_live;
static uint32_t g_look_record;

static void viewer_camera_print(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}

static uint32_t viewer_camera_call(uint32_t address, uint32_t argument_count, const uint32_t *arguments)
{
    return igi_call_guest(address, argument_count, arguments);
}

static uint32_t viewer_camera_call1(uint32_t address, uint32_t argument)
{
    uint32_t arguments[1];
    arguments[0] = argument;
    return viewer_camera_call(address, 1u, arguments);
}

static uint32_t viewer_camera_call2(uint32_t address, uint32_t argument0, uint32_t argument1)
{
    uint32_t arguments[2];
    arguments[0] = argument0;
    arguments[1] = argument1;
    return viewer_camera_call(address, 2u, arguments);
}

int viewer_camera_init(const ViewerSceneConfig *config)
{
    g_camera_live = 0;
    if (!config || !config->input) {
        viewer_camera_print("viewer: camera look off (input = 0)");
        return -1;
    }

    /* The game's own configuration script: the player's profile and their key
     * bindings come from the game directory's config.qvm, not from this
     * module. */
    uint32_t read_arguments[1];
    read_arguments[0] = scratch_strdup_permanent("LOCAL:config.qsc");
    viewer_camera_call(ADDR_CONFIG_READ, 1u, read_arguments);

    const uint32_t keys = viewer_camera_call(ADDR_PROFILE_GET_KEYS, 0u, NULL);
    const int key_count = (int)viewer_camera_call(ADDR_PROFILE_GET_KEY_COUNT, 0u, NULL);
    if (keys == 0u || key_count <= 0) {
        viewer_camera_print("viewer: camera look: the configuration loaded no key bindings");
        return -1;
    }

    /* Install the profile's key table in input port 0 with the mouse-delta
     * analog mode the game's cameras read their look axes from. */
    uint32_t setup_arguments[16];
    memset(setup_arguments, 0, sizeof(setup_arguments));
    setup_arguments[0] = (uint32_t)INPUT_PORT_VIEWER;
    setup_arguments[1] = (uint32_t)key_count;
    setup_arguments[2] = keys;
    setup_arguments[3] = (uint32_t)INPUT_ANALOG_MOUSE;
    viewer_camera_call(ADDR_INPUT_PORT_SETUP, 16u, setup_arguments);

    g_look_record = heap_alloc(CAMERA_LOOK_RECORD_BYTES);
    if (g_look_record == 0u) {
        viewer_camera_print("viewer: camera look: cannot allocate the look record");
        return -1;
    }
    for (uint32_t offset = 0; offset < CAMERA_LOOK_RECORD_BYTES; offset += 4u)
        WR32(g_look_record + offset, 0u);
    double eye[3];
    double forward[3];
    float fov = 0.0f;
    viewer_scene_camera_state(eye, forward, &fov);
    WRF32(g_look_record + CAMERA_LOOK_YAW, (float)atan2(forward[0], forward[2]));
    WRF32(g_look_record + CAMERA_LOOK_PITCH, (float)asin(fmin(1.0, fmax(-1.0, forward[1]))));

    g_camera_live = 1;
    viewer_camera_print("viewer: camera look live (%d profile keys from config.qvm; look by the game's HumanCamera_MovementControlInput)",
                        key_count);
    return 0;
}

void viewer_camera_frame(void)
{
    if (!g_camera_live)
        return;

    viewer_camera_call(ADDR_KEYBOARD_UPDATE, 0u, NULL);
    viewer_camera_call(ADDR_MOUSE_UPDATE, 0u, NULL);
    viewer_camera_call2(ADDR_CONTROLLER_UPDATE, ADDR_INPUT_PORT_CONTROLLER, 0u);

    const double delta_x = (double)RDF32(ADDR_INPUT_PORT_CONTROLLER + CONTROLLER_AXIS_X);
    const double delta_y = (double)RDF32(ADDR_INPUT_PORT_CONTROLLER + CONTROLLER_AXIS_Y);
    if (delta_x == 0.0 && delta_y == 0.0)
        return;

    /* The game's own camera look: yaw and pitch with the game's constants, its
     * pitch clamp and the player's invert-mouse profile switch. */
    viewer_camera_call1(ADDR_CAMERA_CONTROL_INPUT, g_look_record);
    const double yaw = (double)RDF32(g_look_record + CAMERA_LOOK_YAW);
    const double pitch = (double)RDF32(g_look_record + CAMERA_LOOK_PITCH);

    double eye[3];
    double forward[3];
    float fov = 0.0f;
    viewer_scene_camera_state(eye, forward, &fov);
    forward[0] = sin(yaw) * cos(pitch);
    forward[1] = sin(pitch);
    forward[2] = cos(yaw) * cos(pitch);
    viewer_scene_camera_move(eye, forward, fov);
    viewer_camera_print("viewer: camera look eye (%.2f %.2f %.2f) yaw %.1f pitch %.1f fov %.1f deg",
                        eye[0], eye[1], eye[2], yaw * 180.0 / CAMERA_PI, pitch * 180.0 / CAMERA_PI, fov);
}
