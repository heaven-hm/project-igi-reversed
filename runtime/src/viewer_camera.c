/* Game Runtime viewer free camera.
 *
 * The keys are the player's own: `Config_Read("LOCAL:config.qsc")` runs the
 * game's configuration script (compiled from `config.qvm`) through the script
 * VM, which fills the active profile's key table; the viewer reads the action
 * names and their masks out of the game's configuration action table
 * (`Config_GetAction`), matches them against that profile table and installs
 * the table in input port 0. Each frame the game's own `Keyboard_Update`,
 * `Mouse_Update` and `Controller_Update` turn the DirectInput keyboard and
 * mouse state into the action mask and the mouse axes the game's cameras read
 * (`HumanPlayerInput_ReadChannels`).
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

/* Recovered US retail entry points the free camera drives. */
#define ADDR_CONFIG_READ              0x00405850u /* Config_Read(const char *path) */
#define ADDR_CONFIG_GET_ACTION        0x00406280u /* Config_GetAction(index, &bits, &name) */
#define ADDR_CONFIG_GET_ACTION_COUNT  0x004062B0u /* Config_GetActionCount(void) */
#define ADDR_CONFIG_GET_KEY           0x00406240u /* Config_GetKey(index, &value, &name) */
#define ADDR_CONFIG_GET_KEY_COUNT     0x00406270u /* Config_GetKeyCount(void) */
#define ADDR_PROFILE_GET_KEYS         0x004061C0u /* Profile_GetKeys(void) */
#define ADDR_PROFILE_GET_KEY_COUNT    0x004061E0u /* Profile_GetKeyCount(void) */
#define ADDR_INPUT_PORT_SETUP         0x004ED5E0u /* InputPort_Setup(port, count, bindings, analog, ...) */
#define ADDR_KEYBOARD_UPDATE          0x00490230u /* Keyboard_Update(void) */
#define ADDR_MOUSE_UPDATE             0x0048FC20u /* Mouse_Update(void) */
#define ADDR_CONTROLLER_UPDATE        0x00507EC0u /* Controller_Update(controller, data) */
#define ADDR_CAMERA_CONTROL_INPUT     0x00483390u /* HumanCamera_MovementControlInput(camera) */

/* Input port 0's controller record: the word `HumanPlayerInput_ReadChannels`
 * reads for the mouse look (`g_mouse_dx`/`g_mouse_dy`) and the action mask
 * `InputPort_InputHandler` writes for the bindings pressed this frame. */
#define ADDR_INPUT_PORT_CONTROLLER    0x00BC20F0u
#define CONTROLLER_AXIS_X             0x04u
#define CONTROLLER_AXIS_Y             0x08u
#define CONTROLLER_ACTION_MASK        0x1Cu

/* The analog mode `InputPort_InputHandler` reads the two mouse deltas in
 * (mouse look), and the port the viewer drives. */
#define INPUT_PORT_VIEWER             0
#define INPUT_ANALOG_MOUSE            3

/* One profile binding (`InputBinding`): the action mask it raises, the device
 * (1 keyboard, 2 mouse) and the key/button code on that device. */
#define BINDING_BYTES                 12u
#define BINDING_ACTIONS               0u
#define BINDING_DEVICE                4u
#define BINDING_KEY                   8u

/* The look record `HumanCamera_MovementControlInput` turns the controller's
 * mouse axes into: the game's own camera yaw (+0x10c) and pitch (+0x108)
 * fields, with the game's own constants, pitch clamp and invert-mouse switch.
 * The two distance fields (+0x110 target, +0x114 current) are the game's zoom
 * distance, left at zero. */
#define CAMERA_LOOK_RECORD_BYTES      0x120u
#define CAMERA_LOOK_PITCH             0x108u
#define CAMERA_LOOK_YAW               0x10Cu

#define CAMERA_PI 3.14159265358979323846
#define CAMERA_DEFAULT_SPEED_SCALE 0.02f /* of the model bound, per frame */
#define CAMERA_MIN_FOV 5.0f
#define CAMERA_MAX_FOV 150.0f

/* The camera actions the viewer uses, by the game's own action names. */
enum {
    CAMERA_ACTION_FORWARD,
    CAMERA_ACTION_BACK,
    CAMERA_ACTION_LEFT,
    CAMERA_ACTION_RIGHT,
    CAMERA_ACTION_RISE,
    CAMERA_ACTION_SINK,
    CAMERA_ACTION_FAST,
    CAMERA_ACTION_ZOOM_IN,
    CAMERA_ACTION_ZOOM_OUT,
    CAMERA_ACTION_COUNT
};

static const char *const g_camera_action_names[CAMERA_ACTION_COUNT] = {
    "MoveUp",        /* walk forward */
    "MoveDown",      /* walk back */
    "MoveLeft",      /* strafe left */
    "MoveRight",     /* strafe right */
    "Jump",          /* rise */
    "Crouch",        /* sink */
    "ToggleWalkRun", /* fast move while held */
    "ZoomIn",        /* narrower field of view */
    "ZoomOut",       /* wider field of view */
};

static int g_camera_live;
static uint32_t g_action_masks[CAMERA_ACTION_COUNT];
static float g_move_speed;
static float g_fast_scale;
static float g_zoom_step;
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

/* The game's name for a key code (`Config_GetKey`'s table: KEY_W, MOUSE_BUTTON_1,
 * MOUSE_WHEEL_UP, ...). Returns the slot's guest string or NULL. */
static const char *viewer_camera_key_name(uint32_t key, uint32_t value_slot, uint32_t name_slot)
{
    const int key_count = (int)viewer_camera_call(ADDR_CONFIG_GET_KEY_COUNT, 0u, NULL);
    for (int index = 0; index < key_count; index++) {

        uint32_t arguments[3] = { (uint32_t)index, value_slot, name_slot };
        viewer_camera_call(ADDR_CONFIG_GET_KEY, 3u, arguments);
        /* The table carries the keyboard flag (0x40000000) in its high bits. */
        if ((RD32(value_slot) & 0xFFFFu) == key) {
            uint32_t name_address = RD32(name_slot);
            if (name_address != 0u)
                return (const char *)igi_ptr(name_address);
        }
    }
    return NULL;
}

/* Resolves the game's configuration action table (`Config_GetAction`) against
 * the profile's key table (`Profile_GetKeys`) and logs what each camera action
 * is bound to. Returns the number of camera actions that resolved to a mask. */
static int viewer_camera_resolve_actions(uint32_t keys, int key_count,
                                         uint32_t bits_slot, uint32_t name_slot,
                                         uint32_t value_slot, uint32_t key_name_slot)
{
    const int action_count = (int)viewer_camera_call(ADDR_CONFIG_GET_ACTION_COUNT, 0u, NULL);
    for (int index = 0; index < action_count; index++) {
        uint32_t arguments[3] = { (uint32_t)index, bits_slot, name_slot };
        viewer_camera_call(ADDR_CONFIG_GET_ACTION, 3u, arguments);
        uint32_t name_address = RD32(name_slot);
        if (name_address == 0u)
            continue;
        const char *name = (const char *)igi_ptr(name_address);
        for (int action = 0; action < CAMERA_ACTION_COUNT; action++) {
            if (strcmp(g_camera_action_names[action], name) == 0)
                g_action_masks[action] = RD32(bits_slot);
        }
    }

    int resolved = 0;
    for (int action = 0; action < CAMERA_ACTION_COUNT; action++) {
        const uint32_t mask = g_action_masks[action];
        if (mask == 0u)
            continue;
        int found = 0;
        for (int index = 0; index < key_count; index++) {
            uint32_t entry = keys + (uint32_t)index * BINDING_BYTES;
            if (RD32(entry + BINDING_ACTIONS) != mask)
                continue;
            const uint32_t device = RD32(entry + BINDING_DEVICE);
            const uint32_t key = RD32(entry + BINDING_KEY);
            const char *key_name = viewer_camera_key_name(key, value_slot, key_name_slot);
            viewer_camera_print("viewer: camera action %s (mask %08X) = %s (device %u, code 0x%02X)",
                                g_camera_action_names[action], mask,
                                key_name ? key_name : "?", device, key);
            found = 1;
        }
        if (found)
            resolved++;
        else
            viewer_camera_print("viewer: camera action %s (mask %08X) has no key bound",
                                g_camera_action_names[action], mask);
    }
    return resolved;
}

int viewer_camera_init(const ViewerSceneConfig *config, float model_radius)
{
    g_camera_live = 0;
    memset(g_action_masks, 0, sizeof(g_action_masks));
    if (!config || !config->input) {
        viewer_camera_print("viewer: free camera off (input = 0)");
        return -1;
    }

    /* The game's own configuration script: the player's bindings come from the
     * game directory's config.qvm, not from this module. */
    uint32_t read_arguments[1];
    read_arguments[0] = scratch_strdup_permanent("LOCAL:config.qsc");
    viewer_camera_call(ADDR_CONFIG_READ, 1u, read_arguments);

    const uint32_t keys = viewer_camera_call(ADDR_PROFILE_GET_KEYS, 0u, NULL);
    const int key_count = (int)viewer_camera_call(ADDR_PROFILE_GET_KEY_COUNT, 0u, NULL);
    if (keys == 0u || key_count <= 0) {
        viewer_camera_print("viewer: free camera: the configuration loaded no key bindings");
        return -1;
    }

    const uint32_t bits_slot = heap_alloc(4u);
    const uint32_t name_slot = heap_alloc(4u);
    const uint32_t value_slot = heap_alloc(4u);
    const uint32_t key_name_slot = heap_alloc(4u);
    if (bits_slot == 0u || name_slot == 0u || value_slot == 0u || key_name_slot == 0u) {
        viewer_camera_print("viewer: free camera: cannot allocate the configuration scratch slots");
        return -1;
    }
    const int resolved = viewer_camera_resolve_actions(keys, key_count, bits_slot, name_slot,
                                                       value_slot, key_name_slot);
    viewer_camera_print("viewer: free camera bindings from config.qvm: %d of %d camera actions, %d profile keys",
                        resolved, (int)CAMERA_ACTION_COUNT, key_count);
    if (resolved == 0) {
        viewer_camera_print("viewer: free camera: no camera action is bound in the configuration");
        return -1;
    }

    /* Install the profile's key table in input port 0 the way the game's own
     * flow and level start do, with the mouse-delta analog mode its cameras
     * read their look axes from. */
    uint32_t setup_arguments[16];
    memset(setup_arguments, 0, sizeof(setup_arguments));
    setup_arguments[0] = (uint32_t)INPUT_PORT_VIEWER;
    setup_arguments[1] = (uint32_t)key_count;
    setup_arguments[2] = keys;
    setup_arguments[3] = (uint32_t)INPUT_ANALOG_MOUSE;
    viewer_camera_call(ADDR_INPUT_PORT_SETUP, 16u, setup_arguments);

    const float radius = model_radius > 0.0f ? model_radius : 1.0f;
    g_look_record = heap_alloc(CAMERA_LOOK_RECORD_BYTES);
    if (g_look_record == 0u) {
        viewer_camera_print("viewer: free camera: cannot allocate the look record");
        return -1;
    }
    for (uint32_t offset = 0; offset < CAMERA_LOOK_RECORD_BYTES; offset += 4u)
        WR32(g_look_record + offset, 0u);
    double eye[3];
    double forward[3];
    float fov = 0.0f;
    viewer_scene_camera_state(eye, forward, &fov);
    WRF32(g_look_record + CAMERA_LOOK_YAW, (float)atan2(forward[0], forward[2]));
    WRF32(g_look_record + CAMERA_LOOK_PITCH,
          (float)asin(fmin(1.0, fmax(-1.0, forward[1]))));

    g_move_speed = config->move_speed > 0.0f ? config->move_speed : radius * CAMERA_DEFAULT_SPEED_SCALE;
    g_fast_scale = config->fast_scale > 0.0f ? config->fast_scale : 4.0f;
    g_zoom_step = config->zoom_step > 1.0f ? config->zoom_step : 1.25f;
    g_camera_live = 1;
    viewer_camera_print("viewer: free camera live (move %.2f/frame, fast x%.1f, zoom x%.2f; look by the game's HumanCamera_MovementControlInput)",
                        g_move_speed, g_fast_scale, g_zoom_step);
    return 0;
}

void viewer_camera_frame(void)
{
    if (!g_camera_live)
        return;

    viewer_camera_call(ADDR_KEYBOARD_UPDATE, 0u, NULL);
    viewer_camera_call(ADDR_MOUSE_UPDATE, 0u, NULL);
    viewer_camera_call2(ADDR_CONTROLLER_UPDATE, ADDR_INPUT_PORT_CONTROLLER, 0u);

    const uint32_t actions = RD32(ADDR_INPUT_PORT_CONTROLLER + CONTROLLER_ACTION_MASK);
    double delta_x = (double)RDF32(ADDR_INPUT_PORT_CONTROLLER + CONTROLLER_AXIS_X);
    double delta_y = (double)RDF32(ADDR_INPUT_PORT_CONTROLLER + CONTROLLER_AXIS_Y);

    int forward = (actions & g_action_masks[CAMERA_ACTION_FORWARD]) != 0u;
    int back = (actions & g_action_masks[CAMERA_ACTION_BACK]) != 0u;
    int left = (actions & g_action_masks[CAMERA_ACTION_LEFT]) != 0u;
    int right = (actions & g_action_masks[CAMERA_ACTION_RIGHT]) != 0u;
    int rise = (actions & g_action_masks[CAMERA_ACTION_RISE]) != 0u;
    int sink = (actions & g_action_masks[CAMERA_ACTION_SINK]) != 0u;
    int fast = (actions & g_action_masks[CAMERA_ACTION_FAST]) != 0u;
    int zoom_in = (actions & g_action_masks[CAMERA_ACTION_ZOOM_IN]) != 0u;
    int zoom_out = (actions & g_action_masks[CAMERA_ACTION_ZOOM_OUT]) != 0u;
    if (!forward && !back && !left && !right && !rise && !sink && !zoom_in && !zoom_out &&
        delta_x == 0.0 && delta_y == 0.0)
        return;

    double eye[3];
    double forward_vector[3];
    float fov = 0.0f;
    viewer_scene_camera_state(eye, forward_vector, &fov);

    /* The game's own camera look: `HumanCamera_MovementControlInput` turns the
     * controller's mouse axes into yaw and pitch with the game's constants, its
     * pitch clamp and the player's invert-mouse profile switch. */
    if (delta_x != 0.0 || delta_y != 0.0)
        viewer_camera_call1(ADDR_CAMERA_CONTROL_INPUT, g_look_record);
    const double yaw = (double)RDF32(g_look_record + CAMERA_LOOK_YAW);
    const double pitch = (double)RDF32(g_look_record + CAMERA_LOOK_PITCH);

    forward_vector[0] = sin(yaw) * cos(pitch);
    forward_vector[1] = sin(pitch);
    forward_vector[2] = cos(yaw) * cos(pitch);

    double right_vector[3] = { cos(yaw), 0.0, -sin(yaw) };
    double speed = (double)g_move_speed * (fast ? (double)g_fast_scale : 1.0);
    for (int axis = 0; axis < 3; axis++) {
        double step = 0.0;
        if (forward && !back)
            step += forward_vector[axis] * speed;
        else if (back && !forward)
            step -= forward_vector[axis] * speed;
        if (right && !left)
            step += right_vector[axis] * speed;
        else if (left && !right)
            step -= right_vector[axis] * speed;
        eye[axis] += step;
    }
    if (rise && !sink)
        eye[1] += speed;
    else if (sink && !rise)
        eye[1] -= speed;

    if (zoom_in && !zoom_out) {
        double half = tan((double)fov * 0.5 * CAMERA_PI / 180.0) / (double)g_zoom_step;
        fov = (float)(2.0 * atan(half) * 180.0 / CAMERA_PI);
    } else if (zoom_out && !zoom_in) {
        double half = tan((double)fov * 0.5 * CAMERA_PI / 180.0) * (double)g_zoom_step;
        fov = (float)(2.0 * atan(half) * 180.0 / CAMERA_PI);
    }
    fov = fmin(CAMERA_MAX_FOV, fmax(CAMERA_MIN_FOV, fov));

    viewer_scene_camera_move(eye, forward_vector, fov);
    viewer_camera_print("viewer: camera free eye (%.2f %.2f %.2f) yaw %.1f pitch %.1f fov %.1f deg",
                        eye[0], eye[1], eye[2], yaw * 180.0 / CAMERA_PI, pitch * 180.0 / CAMERA_PI, fov);
}
