/* VM Runtime viewer: the game's own HUD for a `kind = hud` section.
 *
 * The section names what a player watches, never a label, and carries no demo
 * values: a key left out resolves from the game or the file being run.
 *
 *     [hud]
 *     kind   = hud
 *     weapon = <game weapon id (WeaponType_Find) or model key>; left out, the
 *              weapon of the WEAPONS/<name> script being run
 *     ammo   = <rounds in the magazine>; left out, the weapon's own clipSize
 *     mag    = <rounds in reserve> (0 = the count alone)
 *     health = <health percent>; left out, the game's full starting health
 *              (a fresh player has damageTotal 0: the HUD's 1 - damage/max = 1)
 *
 * `weapon` is looked up with the game's own `WeaponType_Find` (numeric id) or
 * `WeaponType_FindByKey` (the weapon's model key) after `WeaponType_LoadAll`
 * has read the weapon definitions.  When the section names no weapon, the
 * weapon comes from the file being run: the `WEAPONS/<name>/WEAPON.QVM` script
 * the section runs (or the one staged in the shadow directory).  Its
 * `DefineWeaponType` call registers `name = "WEAPON_ID_<NAME>"`, so the folder
 * names the definition the HUD shows.  Everything the HUD shows about the
 * weapon comes from that definition, the same fields the game's own HUD reads:
 *
 *   name   - the localized `weapons_strings_s<id>` resource when the language
 *            resource holds it, else the definition's own display name
 *            (Gun_HudHandler's fallback)
 *   icon   - the STATUSSCREEN sprite `Gun_HudHandler` selects from the weapon id
 *   clip   - the definition's magazine size (`clipSize`)
 *   style  - the definition's ammo display kind (`ammoDisplay`)
 *
 * The HUD itself is the game's: `StatusScreen_New` runs `StatusScreen_Create`,
 * which loads the STATUSSCREEN sprites (power bar, weapon icons) and the HUD's
 * text grid; every frame draws the health bar with `Draw_Sprite` +
 * `QVertex_DrawQuadUV` (the pair `Human_RenderHandler` uses) and the weapon
 * name, icon and count with `Text_SetString` + `Text_DrawAlt` +
 * `Draw_Sprite`, at the anchors `Gun_HudHandler` / `Gun_DrawAmmoCount` compute.
 *
 * The game's layout is the 640x480 one. A larger display mode scales it
 * uniformly (`viewer_hud_scale`, min(width/640, height/480)): the anchors keep
 * the same margins from the screen edges and every sprite and text glyph is
 * drawn that much larger, so the HUD covers the same share of the screen at
 * 640x480, 1280x1024 and any other mode. At the design resolution the game's
 * own `Draw_Sprite` / `Text_DrawAlt` calls draw it unchanged; elsewhere the
 * same sprites and glyph frames are drawn through the game's `QVertex_DrawQuadUV`.
 *
 * Gap: the game's own HUD handlers (`StatusScreen_Draw`, `Human_RenderHandler`,
 * `Gun_HudHandler`) read the level's Game object and a Gun task the world
 * creates, and a viewer run boots no level.  The viewer therefore drives the
 * same HUD object's drawing natives directly.
 */
#include "runtime.h"
#include "runtime_shadow.h"
#include "viewer.h"
#include "../../src/igi.h"
#include "../../src/us_guest_types.h"

#include <ctype.h>
#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* StatusScreen members (StatusScreen_Create): the 2D scene and the power bar's
 * background and fill sprites; the text grid the HUD writes into is read
 * through the GuestStatusScreen view. */
#define HUD_SCENE 0x20u
#define HUD_POWERBAR_BACKGROUND 0x8cu
#define HUD_POWERBAR_FILL 0xa4u

/* The format the game's HUD formats the ammo count with (Gun_DrawAmmoCount:
 * Game_DataSymbolLoad(buf, "%d", count)). */
#define HUD_AMMO_FORMAT "%d"
#define HUD_AMMO_MAG_FORMAT "%d / %d"

/* The game's HUD layout is the 640x480 one: its handlers put the weapon HUD
 * 10 px from the right edge (630 = 640 * 0.984375) and 50 px above the bottom
 * (430 = 480 * 0.8958333), and the power bar's centre 40 px from the left
 * (640 * 0.0625).  A larger display mode keeps that same share of the screen:
 * every margin, gap and element size is multiplied by the uniform HUD scale
 * min(width / 640, height / 480), so the layout is the game's own at 640x480
 * and scales with the display at every other mode and aspect ratio. */
#define HUD_DESIGN_WIDTH 640.0f
#define HUD_DESIGN_HEIGHT 480.0f
#define HUD_RIGHT_MARGIN 10.0f
#define HUD_BOTTOM_MARGIN 50.0f
#define HUD_HEALTH_CENTRE_X 40.0f

static uint32_t g_hud_screen;
static uint32_t g_hud_ammo_buffer;
static uint32_t g_hud_weapon_name;   /* guest pointer to the name text */
static uint32_t g_hud_weapon_icon;   /* StatusScreen sprite, 0 = none */
static int g_hud_weapon_id;
static int g_hud_magazine_size;
static int g_hud_ammo_style;
static int g_hud_ammo;
static int g_hud_mag;
static float g_hud_health_fraction;

static void viewer_hud_log(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fputs("viewer-hud: ", stdout);
    vfprintf(stdout, format, arguments);
    va_end(arguments);
    fputc('\n', stdout);
    fflush(stdout);
}

/* One recovered native through the guest call path, so an active C11 native
 * and a recompiled guest body both work. */
static uint32_t viewer_hud_call(const char *symbol_name, int argument_count, const uint32_t *arguments)
{
    Ctx *context = rt_current_ctx();
    uint32_t address = src_symbol_address(symbol_name);
    if (!context || address == 0u) {
        viewer_hud_log("no recovered symbol named %s", symbol_name ? symbol_name : "(null)");
        return 0u;
    }
    return guest_call(context, address, argument_count, arguments);
}

static uint32_t viewer_hud_float_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static const GuestDisplayMode *viewer_hud_display_mode(void)
{
    uint32_t display = viewer_hud_call("Display_GetMode", 0, NULL);
    return display ? (const GuestDisplayMode *)igi_ptr((uintptr_t)display) : NULL;
}

/* The uniform HUD scale for a display mode: the 640x480 layout multiplied by
 * the smaller of the width and height ratios, so neither axis is stretched. */
static float viewer_hud_scale(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f)
        return 1.0f;
    float horizontal = width / HUD_DESIGN_WIDTH;
    float vertical = height / HUD_DESIGN_HEIGHT;
    return horizontal < vertical ? horizontal : vertical;
}

static uint32_t viewer_hud_sprite_width(uint32_t sprite)
{
    return viewer_hud_call("Sprite_Width", 1, &sprite);
}

static uint32_t viewer_hud_sprite_height(uint32_t sprite)
{
    return viewer_hud_call("Sprite_Height", 1, &sprite);
}

/* Draw one sprite at (x, y) in the HUD's 0.5 grey (the colour the game's own
 * HUD draws every icon and bar with). */
static void viewer_hud_draw_sprite(uint32_t sprite, float x, float y)
{
    uint32_t arguments[9] = {
        sprite,
        viewer_hud_float_bits(x),
        viewer_hud_float_bits(y),
        0x43000000u, 0x43000000u, 0x43000000u,
        0u, 0u, 0u
    };
    viewer_hud_call("Draw_Sprite", 9, arguments);
}

/* One sprite frame drawn scaled at (x, y) through the game's own texture quad
 * (QVertex_DrawQuadUV, the call Human_RenderHandler draws the power bar with).
 * The frame's own sub-rect position and its texture coordinates are kept, so a
 * sprite from an atlas draws the same texels as Draw_Sprite does unscaled. */
static void viewer_hud_draw_scaled_frame(uint32_t sprite, uint32_t frame, float x, float y,
                                         float scale, uint32_t flags)
{
    const GuestSprite *sprite_view = (const GuestSprite *)igi_ptr((uintptr_t)sprite);
    const GuestSpriteFrame *frame_view = (const GuestSpriteFrame *)igi_ptr(
        (uintptr_t)(sprite_view->frames + frame * (uint32_t)sizeof(GuestSpriteFrame)));
    float left = x + (float)frame_view->x * scale;
    float top = y + (float)frame_view->y * scale;
    float right = left + (float)frame_view->w * scale;
    float bottom = top + (float)frame_view->h * scale;
    uint32_t arguments[25] = {
        sprite,
        viewer_hud_float_bits(left), viewer_hud_float_bits(top),
        viewer_hud_float_bits(right), viewer_hud_float_bits(top),
        viewer_hud_float_bits(left), viewer_hud_float_bits(bottom),
        viewer_hud_float_bits(right), viewer_hud_float_bits(bottom),
        viewer_hud_float_bits(frame_view->uv[0]), viewer_hud_float_bits(frame_view->uv[1]),
        viewer_hud_float_bits(frame_view->uv[2]), viewer_hud_float_bits(frame_view->uv[1]),
        viewer_hud_float_bits(frame_view->uv[0]), viewer_hud_float_bits(frame_view->uv[3]),
        viewer_hud_float_bits(frame_view->uv[2]), viewer_hud_float_bits(frame_view->uv[3]),
        0x43000000u, 0x43000000u, 0x43000000u,
        viewer_hud_float_bits(0.0f), viewer_hud_float_bits(1.0f),
        frame, flags, 0u
    };
    viewer_hud_call("QVertex_DrawQuadUV", 25, arguments);
}

/* Format the ammo count the way Gun_DrawAmmoCount does (Game_DataSymbolLoad
 * with the game's own "%d" format) and write it into the HUD's text grid.
 * Returns the glyph grid's width and height in pixels. */
static void viewer_hud_set_ammo_text(uint32_t text_object, uint32_t buffer,
                                     int ammo, int mag, uint32_t *width_out, uint32_t *height_out)
{
    if (mag > 0)
        viewer_hud_call("Game_DataSymbolLoad", 4,
                        (uint32_t[]){ buffer, scratch_strdup_permanent(HUD_AMMO_MAG_FORMAT),
                                      (uint32_t)ammo, (uint32_t)mag });
    else
        viewer_hud_call("Game_DataSymbolLoad", 3,
                        (uint32_t[]){ buffer, scratch_strdup_permanent(HUD_AMMO_FORMAT),
                                      (uint32_t)ammo });
    uint32_t text_addresses[2] = { text_object, buffer };
    viewer_hud_call("Text_SetString", 2, text_addresses);
    uint32_t text_argument = text_object;
    *width_out = viewer_hud_call("Text_GetWidth", 1, &text_argument);
    *height_out = viewer_hud_call("Text_GetHeight", 1, &text_argument);
}

static void viewer_hud_set_text(uint32_t text_object, uint32_t guest_text,
                                uint32_t *width_out, uint32_t *height_out)
{
    uint32_t text_addresses[2] = { text_object, guest_text };
    viewer_hud_call("Text_SetString", 2, text_addresses);
    uint32_t text_argument = text_object;
    *width_out = viewer_hud_call("Text_GetWidth", 1, &text_argument);
    *height_out = viewer_hud_call("Text_GetHeight", 1, &text_argument);
}

/* Draw the HUD text grid scaled: the same glyph frames at the same pen
 * positions Grid_Draw (Text_DrawAlt) lays out, each glyph quad multiplied by
 * the HUD scale through the game's QVertex_DrawQuadUV.  The grid's fixed and
 * proportional spacing both advance exactly as Grid_Draw advances them. */
static void viewer_hud_draw_text_scaled(uint32_t text_object, float x, float y, float scale)
{
    const GuestText *text = (const GuestText *)igi_ptr((uintptr_t)text_object);
    const GuestGrid *grid = (const GuestGrid *)igi_ptr((uintptr_t)text->grid);
    const GuestSprite *font = (const GuestSprite *)igi_ptr((uintptr_t)grid->sprite);
    const GuestSpriteFrame *metrics = (const GuestSpriteFrame *)igi_ptr(
        (uintptr_t)(font->frames + (uint32_t)font->nframes * (uint32_t)sizeof(GuestSpriteFrame)));
    uint32_t flags = text->flags | 0x40000000u;
    float row_y = y;
    for (int row = 0; row < (int)grid->rows; row++) {
        float pen_x = x;
        for (int column = 0; column < (int)grid->cols; column++) {
            uint8_t cell = grid->cells[row * (int)grid->cols + column];
            float advance = (float)metrics->w;
            if (grid->proportional) {
                advance = (float)metrics->advance;
                if (cell != 0) {
                    const GuestSpriteFrame *glyph = (const GuestSpriteFrame *)igi_ptr(
                        (uintptr_t)(font->frames + (uint32_t)(cell - 1) * (uint32_t)sizeof(GuestSpriteFrame)));
                    advance = (float)glyph->advance;
                }
            }
            if (cell != 0)
                viewer_hud_draw_scaled_frame(grid->sprite, (uint32_t)(cell - 1), pen_x, row_y, scale, flags);
            pen_x += advance * scale;
        }
        row_y += (float)metrics->h * scale;
    }
}

/* Place the HUD's text grid at (x, y): the game's own Text_DrawAlt at the
 * 640x480 design resolution, the scaled glyph quads on a larger display. */
static void viewer_hud_draw_text(uint32_t text_object, float x, float y, float scale)
{
    GuestText *text = (GuestText *)igi_ptr((uintptr_t)text_object);
    text->x = viewer_hud_float_bits(x);
    text->y = viewer_hud_float_bits(y);
    if (scale == 1.0f) {
        uint32_t text_argument = text_object;
        viewer_hud_call("Text_DrawAlt", 1, &text_argument);
        return;
    }
    viewer_hud_draw_text_scaled(text_object, x, y, scale);
}

/* The STATUSSCREEN weapon sprite Gun_HudHandler selects for the weapon id. */
static uint32_t viewer_hud_weapon_icon(int weapon_id)
{
    switch (weapon_id) {
    case 1: return 0x254u;                              /* glock       */
    case 3: return 0x20cu;                              /* deserteagle */
    case 4: return 0x2ccu;                              /* m16         */
    case 5: return 0x1c4u;                              /* ak47        */
    case 6: case 0xd: return 0x374u;                    /* uzi / uzix2 */
    case 7: return 0x2e4u;                              /* mp5 sd3     */
    case 8: return 0x32cu;                              /* spas 12     */
    case 9: return 0x284u;                              /* jackhammer  */
    case 10: return 0x314u;                             /* minimi      */
    case 0xb: return 0x224u;                            /* dragunov    */
    case 0xc: return 0x2b4u;                            /* law 80      */
    case 0xe: return 0x344u;                            /* hand grenade */
    case 0xf: return 0x23cu;                            /* flashbang   */
    case 0x10: return 0x2fcu;                           /* proximitymine */
    case 0x12: return 0x1dcu;                           /* binoculars  */
    case 0x13: return 0x26cu;                           /* medipack    */
    case 0x15: return 0x1f4u;                           /* colt        */
    case 0x2a: return 0x35cu;                           /* stationary  */
    default: return 0u;
    }
}

/* Resolve the section's weapon through the game's own weapon definitions:
 * a numeric value is the weapon id (`WeaponType_Find`), anything else is the
 * weapon's model key (`WeaponType_FindByKey`). */
static uint32_t viewer_hud_find_weapon(const char *weapon)
{
    if (!weapon || !weapon[0])
        return 0u;
    int numeric = 1;
    for (const char *character = weapon; *character; character++) {
        if (!isdigit((unsigned char)*character)) {
            numeric = 0;
            break;
        }
    }
    if (numeric) {
        uint32_t weapon_id = (uint32_t)atoi(weapon);
        return viewer_hud_call("WeaponType_Find", 1, &weapon_id);
    }
    uint32_t key = scratch_strdup_permanent(weapon);
    return viewer_hud_call("WeaponType_FindByKey", 1, &key);
}

/* The name the game's HUD shows for a weapon: the localized resource
 * `weapons_strings_s<id>` when the language resource holds it, else the
 * definition's own display name (Gun_HudHandler's fallback). */
static uint32_t viewer_hud_weapon_name(const GuestWeaponType *type)
{
    uint32_t symbol = scratch_alloc_permanent(128u, 4u);
    uint32_t format = scratch_strdup_permanent("weapons_strings_s%d");
    viewer_hud_call("Game_DataSymbolLoad", 3,
                    (uint32_t[]){ symbol, format, (uint32_t)type->id });
    uint32_t resource = viewer_hud_call("Resource_Find", 1, &symbol);
    if (resource != 0u)
        return viewer_hud_call("Resource_Load", 2, (uint32_t[]){ symbol, 0u });
    return (uint32_t)igi_guest_addr((const void *)(type->displayName));
}

static int viewer_hud_equals_ignore_case(const char *left, const char *right)
{
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right))
            return 0;
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

/* The WEAPONS/<name>/WEAPON.QVM folder name in a script path, or "" when the
 * path names no weapon definition script. */
static void viewer_hud_weapon_folder_from_path(const char *path, char *folder, size_t folder_size)
{
    folder[0] = '\0';
    if (!path || !path[0] || folder_size == 0)
        return;
    const char *segment = path;
    while (*segment) {
        const char *slash = strchr(segment, '/');
        const char *backslash = strchr(segment, '\\');
        const char *end = slash;
        if (backslash && (!end || backslash < end))
            end = backslash;
        if (!end)
            end = segment + strlen(segment);
        size_t length = (size_t)(end - segment);
        if (length == 7 && strncasecmp(segment, "WEAPONS", 7) == 0 && *end) {
            const char *name = end + 1;
            const char *name_end = name;
            while (*name_end && *name_end != '/' && *name_end != '\\')
                name_end++;
            size_t name_length = (size_t)(name_end - name);
            if (name_length > 0 && name_length < folder_size) {
                memcpy(folder, name, name_length);
                folder[name_length] = '\0';
            }
            return;
        }
        if (!*end)
            break;
        segment = end + 1;
    }
}

/* The WEAPONS/<name>/WEAPON.QVM staged in the shadow directory is the edited
 * file the run shows; its folder names the weapon definition. */
static int viewer_hud_weapon_folder_from_shadow(char *folder, size_t folder_size)
{
    const char *shadow = rt_shadow_dir();
    if (!shadow || !shadow[0] || folder_size == 0)
        return 0;
    char weapons[RT_SHADOW_PATH_MAX + 16];
    snprintf(weapons, sizeof(weapons), "%s/WEAPONS", shadow);
    DIR *directory = opendir(weapons);
    if (!directory)
        return 0;
    int found = 0;
    struct dirent *entry;
    while (!found && (entry = readdir(directory)) != NULL) {
        if (entry->d_name[0] == '.')
            continue;
        char script[RT_SHADOW_PATH_MAX + 280];
        snprintf(script, sizeof(script), "%s/%s/WEAPON.QVM", weapons, entry->d_name);
        FILE *probe = fopen(script, "rb");
        if (probe != NULL) {
            fclose(probe);
            snprintf(folder, folder_size, "%s", entry->d_name);
            found = 1;
        }
    }
    closedir(directory);
    return found;
}

/* The loaded weapon definition whose DefineWeaponType name is
 * WEAPON_ID_<folder> (the game's own naming for the folder a weapon script
 * lives in). */
static uint32_t viewer_hud_weapon_from_folder(const char *folder)
{
    char wanted[160];
    snprintf(wanted, sizeof(wanted), "WEAPON_ID_%s", folder);
    uint32_t count = viewer_hud_call("WeaponType_GetCount", 0, NULL);
    for (uint32_t index = 0; index < count; index++) {
        uint32_t index_argument = index;
        uint32_t entry = viewer_hud_call("WeaponType_Get", 1, &index_argument);
        if (entry == 0u)
            continue;
        const GuestWeaponType *type = (const GuestWeaponType *)igi_ptr((uintptr_t)entry);
        if (viewer_hud_equals_ignore_case(type->name, wanted))
            return entry;
    }
    return 0u;
}

void viewer_hud_start(void)
{
    const ViewerConfig *config = viewer_config();
    if (!config || !config->hud)
        return;

    /* The HUD's text font lives in the computer resources (ComputerRes_Load)
     * under the LANGUAGE alias Config_Apply sets; neither is loaded by a
     * level-less run. */
    viewer_hud_call("Config_Apply", 0, NULL);
    viewer_hud_call("ComputerRes_Load", 0, NULL);
    /* The weapon definitions the weapon HUD resolves through (the menu flow
     * loads them; the viewer has no flow). */
    viewer_hud_call("WeaponType_LoadAll", 0, NULL);

    /* StatusScreen_New runs the game's own StatusScreen_Create: it loads the
     * STATUSSCREEN sprites (power bar, weapon icons) and creates the HUD's
     * text grids.  No parent task: the viewer has no task tree. */
    uint32_t no_parent = 0u;
    g_hud_screen = viewer_hud_call("StatusScreen_New", 1, &no_parent);
    if (g_hud_screen == 0u) {
        viewer_hud_log("StatusScreen_New returned no HUD screen");
        return;
    }

    /* The section names the weapon, or the file being run does: the
     * WEAPONS/<name>/WEAPON.QVM script (or the shadowed copy) registers its
     * definition as WEAPON_ID_<NAME>. */
    uint32_t weapon_type = 0u;
    if (config->hud_weapon && config->hud_weapon[0]) {
        weapon_type = viewer_hud_find_weapon(config->hud_weapon);
        if (weapon_type == 0u)
            viewer_hud_log("no weapon definition for '%s' (weapon id or model key)",
                           config->hud_weapon);
    } else {
        char folder[128] = "";
        viewer_hud_weapon_folder_from_path(config->script, folder, sizeof(folder));
        if (!folder[0])
            viewer_hud_weapon_folder_from_shadow(folder, sizeof(folder));
        if (folder[0]) {
            weapon_type = viewer_hud_weapon_from_folder(folder);
            if (weapon_type == 0u)
                viewer_hud_log("no weapon definition loaded for the folder '%s' being run", folder);
        } else {
            viewer_hud_log("no weapon named: the section names none and no weapon script is being run");
        }
    }
    if (weapon_type != 0u) {
        const GuestWeaponType *type = (const GuestWeaponType *)igi_ptr((uintptr_t)weapon_type);
        g_hud_weapon_id = type->id;
        g_hud_magazine_size = type->clipSize;
        g_hud_ammo_style = type->ammoDisplay;
        g_hud_weapon_name = viewer_hud_weapon_name(type);
        uint32_t icon_offset = viewer_hud_weapon_icon(type->id);
        g_hud_weapon_icon = icon_offset ? g_hud_screen + icon_offset : 0u;
    }

    /* The magazine count is the section's, or the weapon's own magazine size
     * when the section leaves it out. */
    g_hud_ammo = config->hud_ammo > 0 ? config->hud_ammo : g_hud_magazine_size;
    g_hud_mag = config->hud_mag;
    /* A section that names no health shows a fresh player's health: the game
     * starts a player with damageTotal 0, so Human_RenderHandler's
     * 1 - damageTotal/damageMax is the full bar (100%). */
    int health_percent = config->hud_health >= 0 ? config->hud_health : 100;
    g_hud_health_fraction = (float)health_percent / 100.0f;
    if (g_hud_health_fraction > 1.0f)
        g_hud_health_fraction = 1.0f;
    if (g_hud_health_fraction < 0.0f)
        g_hud_health_fraction = 0.0f;

    g_hud_ammo_buffer = scratch_alloc_permanent(48u, 4u);
    const GuestDisplayMode *display_mode = viewer_hud_display_mode();
    float display_width = display_mode ? (float)display_mode->width : 0.0f;
    float display_height = display_mode ? (float)display_mode->height : 0.0f;
    viewer_hud_log("HUD layout: display %dx%d scale %.3f", (int)display_width, (int)display_height,
                   viewer_hud_scale(display_width, display_height));
    viewer_hud_log("HUD screen %08X: weapon %d '%s' clip %d ammo %d mag %d health %d%%",
                   g_hud_screen, g_hud_weapon_id,
                   g_hud_weapon_name ? (const char *)igi_ptr((uintptr_t)g_hud_weapon_name) : "",
                   g_hud_magazine_size, g_hud_ammo, g_hud_mag, health_percent);
}

void viewer_hud_frame(void)
{
    if (g_hud_screen == 0u)
        return;

    /* The frame bracket the game's own draw runs in: next frame resets the
     * frame arena and the scene, end frame draws every queued primitive. */
    viewer_hud_call("Display_NextFrame", 0, NULL);

    const GuestDisplayMode *display_mode = viewer_hud_display_mode();
    float width = display_mode ? (float)display_mode->width : 0.0f;
    float height = display_mode ? (float)display_mode->height : 0.0f;
    float scale = viewer_hud_scale(width, height);
    /* The 640x480 layout's anchors on this display: the right margin and the
     * bottom line scale with the HUD. */
    float right = width - HUD_RIGHT_MARGIN * scale;
    float bottom = height - HUD_BOTTOM_MARGIN * scale;
    uint32_t scene = g_hud_screen + HUD_SCENE;
    uint32_t select = 1u;
    viewer_hud_call("Scene_Select", 2, (uint32_t[]){ scene, select });

    /* The weapon HUD, laid out as Gun_HudHandler lays it out: the name above
     * the ammo count at the right edge, the weapon icon above the name. */
    const GuestStatusScreen *hud_screen = (const GuestStatusScreen *)igi_ptr((uintptr_t)g_hud_screen);
    uint32_t weapon_text = hud_screen->mainText;
    uint32_t name_width = 0u, name_height = 0u;
    if (g_hud_weapon_name != 0u) {
        viewer_hud_set_text(weapon_text, g_hud_weapon_name, &name_width, &name_height);
        viewer_hud_draw_text(weapon_text,
                             right - (float)name_width * scale,
                             bottom - 2.0f * scale - (float)name_height * scale, scale);
    }
    uint32_t ammo_width = 0u, ammo_height = 0u;
    viewer_hud_set_ammo_text(weapon_text, g_hud_ammo_buffer, g_hud_ammo, g_hud_mag, &ammo_width, &ammo_height);
    viewer_hud_draw_text(weapon_text,
                         right - 4.0f * scale - (float)ammo_width * scale,
                         bottom + 4.0f * scale, scale);

    if (g_hud_weapon_icon != 0u) {
        uint32_t icon_width = viewer_hud_sprite_width(g_hud_weapon_icon);
        uint32_t icon_height = viewer_hud_sprite_height(g_hud_weapon_icon);
        float icon_x = right - (float)icon_width * scale;
        float icon_y = bottom - 4.0f * scale - (float)icon_height * scale - (float)name_height * scale;
        if (scale == 1.0f)
            viewer_hud_draw_sprite(g_hud_weapon_icon, icon_x, icon_y);
        else
            viewer_hud_draw_scaled_frame(g_hud_weapon_icon, 0u, icon_x, icon_y, scale, 0u);
    }

    /* The health bar, drawn as Human_RenderHandler draws it: the power bar's
     * background sprite, then the fill sprite clipped to the health left.  The
     * handler measures damage (HumanDamage.total / max), so its clip starts at
     * the damage share and runs to the bottom: full health draws the whole
     * fill, an emptied bar draws none. */
    float centre_x = HUD_HEALTH_CENTRE_X * scale;
    float centre_y = bottom;
    uint32_t background = g_hud_screen + HUD_POWERBAR_BACKGROUND;
    float background_x = centre_x - (float)viewer_hud_sprite_width(background) * scale * 0.5f;
    float background_y = centre_y - (float)viewer_hud_sprite_height(background) * scale * 0.5f;
    if (scale == 1.0f)
        viewer_hud_draw_sprite(background, background_x, background_y);
    else
        viewer_hud_draw_scaled_frame(background, 0u, background_x, background_y, scale, 0u);
    if (g_hud_health_fraction > 0.0f) {
        float damage_fraction = 1.0f - g_hud_health_fraction;
        uint32_t fill = g_hud_screen + HUD_POWERBAR_FILL;
        float fill_x = centre_x - 2.0f * scale;
        float fill_y = centre_y - 2.0f * scale;
        float fill_width = (float)viewer_hud_sprite_width(fill) * scale;
        float fill_height = (float)viewer_hud_sprite_height(fill) * scale;
        float x0 = fill_x - fill_width * 0.5f;
        float x1 = fill_x + fill_width * 0.5f;
        float y0 = fill_y - fill_height * 0.5f;
        float y1 = fill_y + fill_height * 0.5f;
        float top = fill_height * damage_fraction + y0;
        uint32_t quad_arguments[25] = {
            fill,
            viewer_hud_float_bits(x0), viewer_hud_float_bits(top),
            viewer_hud_float_bits(x1), viewer_hud_float_bits(top),
            viewer_hud_float_bits(x0), viewer_hud_float_bits(y1),
            viewer_hud_float_bits(x1), viewer_hud_float_bits(y1),
            viewer_hud_float_bits(0.0f), viewer_hud_float_bits(damage_fraction),
            viewer_hud_float_bits(1.0f), viewer_hud_float_bits(damage_fraction),
            viewer_hud_float_bits(0.0f), viewer_hud_float_bits(1.0f),
            viewer_hud_float_bits(1.0f), viewer_hud_float_bits(1.0f),
            0x43000000u, 0x43000000u, 0x43000000u,
            viewer_hud_float_bits(0.0f), viewer_hud_float_bits(1.0f),
            0u, 0x80000u, 0u
        };
        viewer_hud_call("QVertex_DrawQuadUV", 25, quad_arguments);
    }

    viewer_hud_call("Display_EndFrame", 0, NULL);
}
