/* Reversed Mods - Code below here updated to add mods to original game: the
 * Reversed Mods menu.
 *
 * A small wrapper over the game's own MenuManager natives
 * (MenuManager_Create, MenuManager_AddItems, MenuManager_CollectItems,
 * MenuManager_Activate, MenuManager_RequestScreen, MenuManager_LeaveMenus,
 * MenuManager_FocusItem, MenuManager_EnableInput/DisableInput and
 * MenuManager_AddResource).  A caller describes a screen with create_screen,
 * add_row, add_toggle and add_action; the runtime bridge creates the matching
 * MenuScreen/MenuFrame/MenuText tasks in C through the game's Task_New and
 * requests and leaves the screen through those natives.
 *
 * The task shapes follow the known-good menu script of project-igi-mod-base
 * (src/ui/menu_script.cpp: Task_New "MenuScreen"/"MenuFrame"/"MenuText"/
 * "ToggleBox"/"ListBox", Task_DeclareParameters, the row pitch and the
 * MenuManager_RequestScreen(id, FALSE) / MenuManager_LeaveMenus(900, 9)
 * command strings) with the widget and focus layout documented by
 * project-igi-dev (runtime/src/igi_fixes.c: menu cursor, widget array and
 * activation; runtime/src/igi_controls.c: menu_text / show_row).
 *
 * Everything here is a UI wrapper: the mods themselves stay in the recovered C
 * bodies and only the toolkit flags are flipped from the menu rows.
 */
#ifndef IGI_TOOLKIT_MENU_H
#define IGI_TOOLKIT_MENU_H

#include <stddef.h>
#include <stdint.h>

#if defined(IGI_MODS_ADVANCED)
/* Advanced edition: the Weapons and Player Controls pages add two screens. */
#define TOOLKIT_MENU_MAX_SCREENS 7
#define TOOLKIT_MENU_SCREEN_SLOTS 7
#else
#define TOOLKIT_MENU_MAX_SCREENS 5
#define TOOLKIT_MENU_SCREEN_SLOTS 5
#endif
#define TOOLKIT_MENU_MAX_ROWS 24
#define TOOLKIT_MENU_LABEL_CHARS 48

/* Screen ids: the Reversed Mods pages use free MenuScreen task ids chosen
 * from this range at menu build time so they never collide with retail menu
 * screens.  The in-game screen id is the retail 900 resume target. */
#define TOOLKIT_MENU_SCREEN_ID_MIN 3000
#define TOOLKIT_MENU_SCREEN_ID_MAX 4095
#define TOOLKIT_MENU_IN_GAME_SCREEN_ID 900
int toolkit_menu_root_screen_id(void);
int toolkit_menu_overlay_screen_id(void);
int toolkit_menu_console_screen_id(void);
int toolkit_menu_experimental_screen_id(void);
int toolkit_menu_cheats_screen_id(void);
void toolkit_menu_set_screen_ids(int root, int overlay, int console);
void toolkit_menu_set_experimental_screen_id(int screen_id);
void toolkit_menu_set_cheats_screen_id(int screen_id);

#if defined(IGI_MODS_ADVANCED)
int toolkit_menu_weapons_screen_id(void);
int toolkit_menu_player_screen_id(void);
void toolkit_menu_set_advanced_screen_ids(int weapons, int player);
#endif

/* Toggle identifiers are shared between the model, the script callbacks and
 * the cheat setters in runtime/src/toolkit_cheats.c. */
#define TOOLKIT_MENU_TOGGLE_HEALTH 0
#define TOOLKIT_MENU_TOGGLE_AMMO 1
#define TOOLKIT_MENU_TOGGLE_SLOW 2
#define TOOLKIT_MENU_TOGGLE_MAGZ 3
#define TOOLKIT_MENU_TOGGLE_OVERLAY 4
#define TOOLKIT_MENU_TOGGLE_OVERLAY_BOX 5
#define TOOLKIT_MENU_TOGGLE_ANACONDA 6
#define TOOLKIT_MENU_TOGGLE_HARDCORE 7
#define TOOLKIT_MENU_TOGGLE_WININPUT 8
#define TOOLKIT_MENU_TOGGLE_COUNT 9

/* Action identifiers handled by the runtime (toolkit_menu.c calls the C cheat
 * and console functions; the recovered game bodies own the behaviour). */
#define TOOLKIT_MENU_ACTION_TELEPORT 0
#define TOOLKIT_MENU_ACTION_WEAPON 1
#define TOOLKIT_MENU_ACTION_OPEN_OVERLAY 2
#define TOOLKIT_MENU_ACTION_OPEN_CONSOLE 3
#define TOOLKIT_MENU_ACTION_RESUME 4
#define TOOLKIT_MENU_ACTION_BACK 5
/* Clicking Slow Motion steps the percentage 100 -> 75 -> 50 -> 25 -> 100. */
#define TOOLKIT_MENU_ACTION_SLOW_CYCLE 6
/* Back to stock: every gate off, clock at 100%, no armed grant. */
#define TOOLKIT_MENU_ACTION_RESET 7
/* Slow Motion strip arrows: decrement / increment by TOOLKIT_MENU_SLOW_STEP. */
#define TOOLKIT_MENU_ACTION_SLOW_DOWN 8
#define TOOLKIT_MENU_ACTION_SLOW_UP 9
#define TOOLKIT_MENU_ACTION_FPS_DOWN 10
#define TOOLKIT_MENU_ACTION_FPS_UP 11
/* Toggle rows run IGI_RM_Action(TOOLKIT_MENU_ACTION_TOGGLE_BASE + toggle id). */
#define TOOLKIT_MENU_ACTION_TOGGLE_BASE 12
/* Experimental page: open it, and its heuristic player save / load rows. */
#define TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL (TOOLKIT_MENU_ACTION_TOGGLE_BASE + TOOLKIT_MENU_TOGGLE_COUNT)
#define TOOLKIT_MENU_ACTION_SAVE_STATE (TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL + 1)
#define TOOLKIT_MENU_ACTION_LOAD_STATE (TOOLKIT_MENU_ACTION_OPEN_EXPERIMENTAL + 2)

#if defined(IGI_MODS_ADVANCED)
/* Advanced edition pages: open Weapons / Player Controls and run the
 * recovered weapon and player natives from their rows. */
#define TOOLKIT_MENU_ACTION_OPEN_WEAPONS (TOOLKIT_MENU_ACTION_LOAD_STATE + 1)
#define TOOLKIT_MENU_ACTION_OPEN_PLAYER (TOOLKIT_MENU_ACTION_OPEN_WEAPONS + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_INFO (TOOLKIT_MENU_ACTION_OPEN_PLAYER + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM (TOOLKIT_MENU_ACTION_WEAPON_INFO + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_CYCLE (TOOLKIT_MENU_ACTION_WEAPON_STOP_ANIM + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM (TOOLKIT_MENU_ACTION_WEAPON_CYCLE + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_EQUIP_ALL (TOOLKIT_MENU_ACTION_WEAPON_DRAW_ANIM + 1)
#define TOOLKIT_MENU_ACTION_WEAPON_EVENTS (TOOLKIT_MENU_ACTION_WEAPON_EQUIP_ALL + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_APPLY (TOOLKIT_MENU_ACTION_WEAPON_EVENTS + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_RESET (TOOLKIT_MENU_ACTION_PLAYER_APPLY + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_RELOAD (TOOLKIT_MENU_ACTION_PLAYER_RESET + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_SAVE_PHYSICS (TOOLKIT_MENU_ACTION_PLAYER_RELOAD + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_READ_PHYSICS (TOOLKIT_MENU_ACTION_PLAYER_SAVE_PHYSICS + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_RESET_DAMAGE (TOOLKIT_MENU_ACTION_PLAYER_READ_PHYSICS + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_SNAP_GROUND (TOOLKIT_MENU_ACTION_PLAYER_RESET_DAMAGE + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_STATUS (TOOLKIT_MENU_ACTION_PLAYER_SNAP_GROUND + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_COLLISION_ON (TOOLKIT_MENU_ACTION_PLAYER_STATUS + 1)
#define TOOLKIT_MENU_ACTION_PLAYER_COLLISION_OFF (TOOLKIT_MENU_ACTION_PLAYER_COLLISION_ON + 1)
#endif

/* Weather strip arrows: cycle Off -> Rain -> Snow.  The action sits above the
 * edition-only actions so it keeps one value in both editions. */
#if defined(IGI_MODS_ADVANCED)
#define TOOLKIT_MENU_ACTION_WEATHER_DOWN (TOOLKIT_MENU_ACTION_PLAYER_COLLISION_OFF + 1)
#else
#define TOOLKIT_MENU_ACTION_WEATHER_DOWN (TOOLKIT_MENU_ACTION_LOAD_STATE + 1)
#endif
#define TOOLKIT_MENU_ACTION_WEATHER_UP (TOOLKIT_MENU_ACTION_WEATHER_DOWN + 1)
/* Built-in cheat page: the country strip arrows and opening the page. */
#define TOOLKIT_MENU_ACTION_OPEN_CHEATS (TOOLKIT_MENU_ACTION_WEATHER_UP + 1)
#define TOOLKIT_MENU_ACTION_COUNTRY_DOWN (TOOLKIT_MENU_ACTION_OPEN_CHEATS + 1)
#define TOOLKIT_MENU_ACTION_COUNTRY_UP (TOOLKIT_MENU_ACTION_COUNTRY_DOWN + 1)

/* Overlay style selector (Status / Dialogue) on the F9 page. */
#define TOOLKIT_MENU_ACTION_OVERLAY_MODE_DOWN (TOOLKIT_MENU_ACTION_COUNTRY_UP + 1)
#define TOOLKIT_MENU_ACTION_OVERLAY_MODE_UP (TOOLKIT_MENU_ACTION_OVERLAY_MODE_DOWN + 1)

/* Slow-motion step used by the cycle action (the gate clamps to 25..100). */
#define TOOLKIT_MENU_SLOW_MOTION_STEP 25
/* One click of the Slow Motion strip's arrow buttons. */
#define TOOLKIT_MENU_SLOW_STEP 5

/* List identifiers for the dynamic list boxes (Debug overlay lines, console
 * scrollback). */
#define TOOLKIT_MENU_LIST_OVERLAY 0
#define TOOLKIT_MENU_LIST_CONSOLE 1
#define TOOLKIT_MENU_LIST_WEAPONS 2
#define TOOLKIT_MENU_LIST_COUNT 3

/* Input identifiers for InputBox rows (console command entry). */
#define TOOLKIT_MENU_INPUT_CONSOLE 0
#define TOOLKIT_MENU_INPUT_TELEPORT_X 1
#define TOOLKIT_MENU_INPUT_TELEPORT_Y 2
#define TOOLKIT_MENU_INPUT_TELEPORT_Z 3
#define TOOLKIT_MENU_INPUT_WEAPON_AMMO 4
#define TOOLKIT_MENU_INPUT_JUMP 5
#define TOOLKIT_MENU_INPUT_SPEED 6
#if defined(IGI_MODS_ADVANCED)
/* Player Controls page: the six DefineHumanPlayerGeneral parameters from
 * project-igi-mod-base, plus the Weapons page's Ammo Amount box (its own id
 * so the input mirror belongs to one row). */
#define TOOLKIT_MENU_INPUT_MOVE_SPEED 7
#define TOOLKIT_MENU_INPUT_JUMP_SPEED 8
#define TOOLKIT_MENU_INPUT_JUMP_HEIGHT 9
#define TOOLKIT_MENU_INPUT_AIR_SPEED 10
#define TOOLKIT_MENU_INPUT_DAMAGE_SCALE 11
#define TOOLKIT_MENU_INPUT_FENCE_DAMAGE 12
#define TOOLKIT_MENU_INPUT_WEAPONS_AMMO 13
#define TOOLKIT_MENU_INPUT_COUNT 14
#else
#define TOOLKIT_MENU_INPUT_COUNT 7
#endif

/* Numeric strips: a label, a '<' and '>' button and the current value. */
#define TOOLKIT_MENU_STRIP_SLOW 0
#define TOOLKIT_MENU_STRIP_FPS 1
#define TOOLKIT_MENU_STRIP_WEATHER 2
#define TOOLKIT_MENU_STRIP_COUNTRY 3
#define TOOLKIT_MENU_STRIP_OVERLAY_MODE 4
#define TOOLKIT_MENU_STRIP_COUNT 5
#define TOOLKIT_MENU_FPS_DEFAULT 30

typedef enum ToolkitMenuRowKind {
    TOOLKIT_MENU_ROW_ACTION = 0,
    TOOLKIT_MENU_ROW_TOGGLE = 1,
    TOOLKIT_MENU_ROW_LIST = 2,
    TOOLKIT_MENU_ROW_INPUT = 3,
    TOOLKIT_MENU_ROW_LABEL = 4,
    TOOLKIT_MENU_ROW_STRIP = 5
} ToolkitMenuRowKind;

typedef struct ToolkitMenuRow {
    ToolkitMenuRowKind kind;
    char label[TOOLKIT_MENU_LABEL_CHARS];
    int identifier;     /* action id, toggle id, list id or input id */
    int widget_id;      /* task id used by the script only */
} ToolkitMenuRow;

typedef struct ToolkitMenuScreen {
    int screen_id;
    char title[TOOLKIT_MENU_LABEL_CHARS];
    int frame_x;
    int frame_y;
    int frame_width;
    int frame_height;
    ToolkitMenuRow rows[TOOLKIT_MENU_MAX_ROWS];
    int row_count;
} ToolkitMenuScreen;

/* ---- menu model ------------------------------------------------------------ */

/* Forget both the model and the game-side bridge state. */
void toolkit_menu_reset(void);
/* Create (or return the existing) screen. Returns NULL when the model is full. */
ToolkitMenuScreen *toolkit_menu_create_screen(int screen_id, const char *title);
ToolkitMenuScreen *toolkit_menu_find_screen(int screen_id);
/* Generic row, then the named helpers the wrapper advertises. */
int toolkit_menu_add_row(ToolkitMenuScreen *screen, const char *label, ToolkitMenuRowKind kind,
                         int identifier);
int toolkit_menu_add_toggle(ToolkitMenuScreen *screen, const char *label, int toggle_id);
int toolkit_menu_add_action(ToolkitMenuScreen *screen, const char *label, int action_id);
int toolkit_menu_add_list(ToolkitMenuScreen *screen, const char *label, int list_id);
int toolkit_menu_add_input(ToolkitMenuScreen *screen, const char *label, int input_id);
int toolkit_menu_add_label(ToolkitMenuScreen *screen, const char *label, int line_id);
int toolkit_menu_add_strip(ToolkitMenuScreen *screen, const char *label, int strip_id);

/* The expression string a row click runs.  Returns the formatted length. */
int toolkit_menu_action_script(int action_id, char *buffer, size_t size);

/* ---- row behaviour (shared with the script callbacks) ---------------------- */

/* Toggle value as the toggle box shows it (1 on, 0 off). */
int toolkit_menu_toggle_value(int toggle_id);
/* Apply a toggle to the toolkit flags: health/ammo/magz modes clear the
 * same gates the recovered bodies read (src/igi.h), slow motion sets the
 * Toolkit percentage (100 = off, 50 = half speed). */
int toolkit_menu_set_toggle(int toggle_id, int enabled);
/* Arm a teleport target and choose the weapon grant. The target is applied by
 * HumanPlayer_Update through igi_teleport_take(). */
void toolkit_menu_set_teleport_target(double x, double y, double z);
/* Parse "x y z" (world units, as the Teleport Target row accepts it). */
int toolkit_menu_set_teleport_text(const char *text);
/* One teleport axis (0 = X, 1 = Y, 2 = Z) from its InputBox row. */
int toolkit_menu_set_teleport_axis_text(int axis, const char *text);
/* Read the live Teleport X/Y/Z InputBoxes into the armed target. */
void toolkit_menu_refresh_teleport_inputs(void);
/* Read the live Ammo Amount InputBox into the weapon grant. */
void toolkit_menu_refresh_weapon_ammo(void);
/* Screen whose model owns an InputBox row, or 0 when no page has it. */
int toolkit_menu_input_screen(int input_id);
#if defined(IGI_MODS_ADVANCED)
/* Apply one typed Player Controls value (param is a TOOLKIT_ADVANCED_PARAM_*). */
int toolkit_menu_set_player_param_text(int param, const char *text);
#endif
/* True once the player entered any teleport axis; suppresses re-prefill. */
int toolkit_menu_teleport_axis_entered(void);
void toolkit_menu_set_weapon_grant(int weapon_id, int amount);
/* Replace the weapon list ids with the game's resolved WEAPON_ID constants. */
void toolkit_menu_set_weapon_ids(const int *ids, int count);
/* Replace the weapon list with the game's full WeaponType entry names and ids. */
void toolkit_menu_set_weapon_list(const int *ids, const char *const *names, int count);
/* Frame-rate cap option (30/60/120/240); applied through the game's FramesSet native. */
int toolkit_menu_fps_limit(void);
void toolkit_menu_set_fps_limit(int fps);
int toolkit_menu_step_fps(int direction);
void toolkit_menu_set_fps_handler(void (*handler)(int fps));
void toolkit_menu_set_reset_handler(void (*handler)(void));
/* Resolve a numeric id or a full weapon name to the script weapon id. */
int toolkit_menu_find_weapon_id(const char *query);
/* Number of weapon entries currently stored in the menu model. */
int toolkit_menu_weapon_count(void);
/* Enumerate the game's WeaponType table into the menu weapon list. */
void toolkit_menu_resolve_weapon_list(void);
/* Step the Slow Motion row through 100 -> 75 -> 50 -> 25 -> 100. Returns the
 * percentage now stored in the toolkit gate (read by igi_slow_ms). */
int toolkit_menu_cycle_slow_motion(void);
/* Set the slow-motion percentage directly (1..100, 100 = full speed). */
int toolkit_menu_set_slow_percent(int percent);
/* Move the Slow Motion strip by delta percent, clamped to 1..100. */
int toolkit_menu_step_slow_motion(int delta);
/* Cycle the Weather strip (Off -> Rain -> Snow) one step in `direction`. */
int toolkit_menu_step_weather(int direction);
/* Cycle the Country strip (Stock -> Germany -> USA) one step in `direction`. */
int toolkit_menu_step_country(int direction);
/* Cycle the overlay style strip: Status (boxed) <-> Dialogue (white text). */
int toolkit_menu_step_overlay_mode(int direction);
/* Jump / Speed InputBox rows (TOOLKIT_MENU_INPUT_JUMP / _SPEED): set a
 * literal value or "off" to restore stock, and step the literal value. */
int toolkit_menu_set_mod_value_text(int input_id, const char *text);
int toolkit_menu_step_mod_value(int input_id, int direction);
/* Current weapon choice used by the Add Weapon row. */
int toolkit_menu_selected_weapon_id(void);
int toolkit_menu_selected_weapon_amount(void);
/* Reset every mod to stock: gates off, 100% clock, no armed grant. */
void toolkit_menu_reset_mods(void);
int toolkit_menu_run_action(int action_id);

/* Navigation callbacks installed by the live runtime bridge. A pure model
 * test can install its own to see the requested page. */
void toolkit_menu_set_request_handler(void (*handler)(int screen_id));
void toolkit_menu_set_leave_handler(void (*handler)(void));

/* Fill a dynamic list (overlay lines / console scrollback) by calling
 * add_item for each row. Returns the number of rows offered. */
int toolkit_menu_fill_list(int list_id, void (*add_item)(void *context, const char *label, int id),
                           void *context);
/* Frame rate shown in the Debug overlay lines (the renderer's measurement). */
void toolkit_menu_set_frame_rate(double fps);
/* Define the standard Reversed Mods, Debug Overlay and Console pages on the
 * empty model. */
void toolkit_menu_define_default_pages(void);

/* ---- live runtime bridge (runtime/src/toolkit_menu_game.c) ---------------- */

/* Register the script callbacks and the default Reversed Mods pages. Called
 * once after the toolkit configuration is loaded. */
void toolkit_menu_init(void);
/* DirectInput code of the menu key ([toolkit] menu_key, F8 by default). */
uint8_t toolkit_menu_key_dik(void);
/* A toolkit key press: 1 when the menu consumed it. */
int toolkit_menu_key(uint8_t dik, int down);
/* Latest pointer position in game coordinates (from the platform layer). */
void toolkit_menu_pointer_set(int32_t x, int32_t y);
void toolkit_menu_pointer_button_set(int down);
void toolkit_menu_overlay_toggle(void);
int toolkit_menu_overlay_active(void);
/* Overlay style: 0 = Dialogue (white text), 1 = Status (boxed status message). */
int toolkit_menu_overlay_mode(void);
void toolkit_menu_set_overlay_mode(int mode);
/* Frame boundary hook (PeekMessageA): services the pending open/close request
 * and refreshes the dynamic lists while a page is visible. */
void toolkit_menu_tick(void);
/* Exit teardown: delete the menu screens, the registered string nodes and the
 * overlay's status-message tasks through the game's own delete natives, so the
 * memory allocator does not report them as leaked at shutdown. */
void toolkit_menu_shutdown(void);
/* Open / close through the game's MenuManager natives. */
int toolkit_menu_request(int screen_id);
int toolkit_menu_leave(int return_screen_id, int reason);
/* Screen the live MenuManager is showing, or 0 when no menu is up. */
int toolkit_menu_active_screen(void);
/* Bind one ListBox/MenuText script field to a task, guarding nonexistent or
 * colliding widget storage so a bad widget id cannot fault the bridge. */
int toolkit_menu_bind_script_field(uint32_t field, uint32_t task, const char *text);

/* Make the live manager open its current page (used by the key handler). */
int toolkit_menu_handle_key(uint8_t dik, int down);

#endif
