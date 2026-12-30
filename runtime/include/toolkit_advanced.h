/* Reversed Mods - advanced edition pages (Camera, Vehicles, AI Controls).
 *
 * Compiled only when IGI_MODS_ADVANCED is defined (CMake
 * -DIGI_MODS_ADVANCED=ON). The basic igi1-mods binary never registers these
 * pages, their toggles or their console commands: the registration lives
 * behind one macro in toolkit_menu.c and toolkit_console.c.
 *
 * The page actions call the recovered US retail natives through the guest
 * dispatcher (the same path toolkit_state.c uses), so the behaviour stays
 * in the first-party recovered bodies: HumanViewCam for the camera view,
 * Car_Explode / Vehicle_ResetControls for vehicles, Human_DisableCollision /
 * Human_EnableCollision / Human_ResetDamage for the NPCs.
 */
#ifndef IGI_TOOLKIT_ADVANCED_H
#define IGI_TOOLKIT_ADVANCED_H

#include "toolkit_menu.h"

/* Add the Camera, Vehicles and AI Controls rows to the root page and build
 * their three screens. Called from toolkit_menu_define_default_pages. */
void toolkit_advanced_define_pages(ToolkitMenuScreen *root);

/* Mode actions (explode/reset vehicles, reset NPC damage). Returns the number
 * of objects changed, or -1 when the action id is not an advanced action. */
int toolkit_advanced_action(int action_id);

/* Camera "Third Person" and AI "Disable NPC Collision" toggle boxes. */
int toolkit_advanced_toggle_value(int toggle_id);
int toolkit_advanced_set_toggle(int toggle_id, int enabled);
const char *toolkit_advanced_toggle_label(int toggle_id);

/* Back to stock: first person, NPC collision enabled. */
void toolkit_advanced_reset(void);

/* Console commands: `camera first|third`, `vehicles explode|reset`,
 * `ai collide on|off`, `ai resetdamage`. Returns 1 when the command was ours
 * and stores the console result code in *result. */
int toolkit_advanced_console(int token_count, char **tokens, int *result);
const char *toolkit_advanced_console_help(void);

#endif
