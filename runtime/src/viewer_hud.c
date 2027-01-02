/* Game Runtime viewer: the game's own HUD for a `kind = hud` section.
 *
 * The section names what a player watches, never a label:
 *
 *     [hud]
 *     kind   = hud
 *     weapon = 4            ; the game's weapon id (WeaponType_Find) or model key
 *     ammo   = 30           ; rounds in the magazine (default: the weapon's own)
 *     mag    = 120          ; rounds in reserve (0 = the count alone)
 *     health = 55           ; health percent
 *
 * `weapon` is looked up with the game's own `WeaponType_Find` (numeric id) or
 * `WeaponType_FindByKey` (the weapon's model key, e.g. 108_01_1) after
 * `WeaponType_LoadAll` has read the weapon definitions.  Everything the HUD
 * shows about the weapon comes from that definition, the same fields the
 * game's own HUD reads:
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
 * Gap: the game's own HUD handlers (`StatusScreen_Draw`, `Human_RenderHandler`,
 * `Gun_HudHandler`) read the level's Game object and a Gun task the world
 * creates, and a viewer run boots no level.  The viewer therefore drives the
 * same HUD object's drawing natives directly.
 */
#include "runtime.h"
#include "viewer.h"
#include "viewer_script.h"
#include "../../src/igi.h"
#include "../../src/us_guest_types.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* StatusScreen members (StatusScreen_Create): the 2D scene, the power bar's
 * background and fill sprites and the text grid the HUD writes into. */
#define HUD_SCENE 0x20u
#define HUD_POWERBAR_BACKGROUND 0x8cu
#define HUD_POWERBAR_FILL 0xa4u
#define HUD_MAIN_TEXT 0x4e0u

/* The format the game's HUD formats the ammo count with (Gun_DrawAmmoCount:
 * Game_DataSymbolLoad(buf, "%d", count)). */
#define HUD_AMMO_FORMAT "%d"
#define HUD_AMMO_MAG_FORMAT "%d / %d"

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

static float viewer_hud_display_width(void)
{
    uint32_t display = viewer_hud_call("Display_GetMode", 0, NULL);
    return display ? (float)(int32_t)(*(uint32_t *)igi_ptr((uintptr_t)(display + 4u))) : 0.0f;
}

static float viewer_hud_display_height(void)
{
    uint32_t display = viewer_hud_call("Display_GetMode", 0, NULL);
    return display ? (float)(int32_t)(*(uint32_t *)igi_ptr((uintptr_t)(display + 8u))) : 0.0f;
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

/* Place the HUD's text grid at (x, y) and draw it with the game's HUD font. */
static void viewer_hud_draw_text(uint32_t text_object, float x, float y)
{
    GuestText *text = (GuestText *)igi_ptr((uintptr_t)text_object);
    text->x = viewer_hud_float_bits(x);
    text->y = viewer_hud_float_bits(y);
    uint32_t text_argument = text_object;
    viewer_hud_call("Text_DrawAlt", 1, &text_argument);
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

    /* The compiled weapon image the section runs defines its own weapon id
     * through the game's own DefineWeaponType; the section's `weapon` key is
     * the fallback when the image does not define one.  There is no default
     * weapon: a section that names neither draws no weapon. */
    uint32_t weapon_type = 0u;
    int script_weapon_id = viewer_script_weapon_id();
    if (script_weapon_id > 0) {
        uint32_t weapon_id = (uint32_t)script_weapon_id;
        weapon_type = viewer_hud_call("WeaponType_Find", 1, &weapon_id);
        if (weapon_type == 0u)
            viewer_hud_log("weapon id %d defined by the script has no loaded definition",
                           script_weapon_id);
    } else if (config->hud_weapon != NULL && config->hud_weapon[0] != '\0') {
        weapon_type = viewer_hud_find_weapon(config->hud_weapon);
    }
    if (weapon_type == 0u) {
        viewer_hud_log("no weapon definition for '%s' (weapon id or model key)",
                       config->hud_weapon ? config->hud_weapon : "");
    } else {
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
    g_hud_health_fraction = (float)config->hud_health / 100.0f;
    if (g_hud_health_fraction > 1.0f)
        g_hud_health_fraction = 1.0f;
    if (g_hud_health_fraction < 0.0f)
        g_hud_health_fraction = 0.0f;

    g_hud_ammo_buffer = scratch_alloc_permanent(48u, 4u);
    viewer_hud_log("HUD screen %08X: weapon %d '%s' clip %d ammo %d mag %d health %d%%",
                   g_hud_screen, g_hud_weapon_id,
                   g_hud_weapon_name ? (const char *)igi_ptr((uintptr_t)g_hud_weapon_name) : "",
                   g_hud_magazine_size, g_hud_ammo, g_hud_mag, config->hud_health);
}

void viewer_hud_frame(void)
{
    if (g_hud_screen == 0u)
        return;

    /* The frame bracket the game's own draw runs in: next frame resets the
     * frame arena and the scene, end frame draws every queued primitive. */
    viewer_hud_call("Display_NextFrame", 0, NULL);

    float width = viewer_hud_display_width();
    float height = viewer_hud_display_height();
    uint32_t scene = g_hud_screen + HUD_SCENE;
    uint32_t select = 1u;
    viewer_hud_call("Scene_Select", 2, (uint32_t[]){ scene, select });

    /* The weapon HUD, laid out as Gun_HudHandler lays it out: the name above
     * the ammo count at the right edge, the weapon icon above the name. */
    uint32_t weapon_text = *(uint32_t *)igi_ptr((uintptr_t)(g_hud_screen + HUD_MAIN_TEXT));
    uint32_t name_width = 0u, name_height = 0u;
    if (g_hud_weapon_name != 0u) {
        viewer_hud_set_text(weapon_text, g_hud_weapon_name, &name_width, &name_height);
        viewer_hud_draw_text(weapon_text,
                             width * 0.984375f - (float)name_width,
                             height * 0.8958333f - 2.0f - (float)name_height);
    }
    uint32_t ammo_width = 0u, ammo_height = 0u;
    viewer_hud_set_ammo_text(weapon_text, g_hud_ammo_buffer, g_hud_ammo, g_hud_mag, &ammo_width, &ammo_height);
    viewer_hud_draw_text(weapon_text,
                         width * 0.984375f - 4.0f - (float)ammo_width,
                         height * 0.8958333f + 4.0f);

    if (g_hud_weapon_icon != 0u) {
        uint32_t icon_width = viewer_hud_sprite_width(g_hud_weapon_icon);
        uint32_t icon_height = viewer_hud_sprite_height(g_hud_weapon_icon);
        viewer_hud_draw_sprite(g_hud_weapon_icon,
                               width * 0.984375f - (float)icon_width,
                               ((height * 0.8958333f - 2.0f) - 2.0f) - (float)icon_height - (float)name_height);
    }

    /* The health bar, drawn as Human_RenderHandler draws it: the power bar's
     * background sprite, then the fill sprite clipped to the health left.  The
     * handler measures damage (HumanDamage.total / max), so its clip starts at
     * the damage share and runs to the bottom: full health draws the whole
     * fill, an emptied bar draws none. */
    float centre_x = width * 0.0625f;
    float centre_y = height * 0.8958333f;
    uint32_t background = g_hud_screen + HUD_POWERBAR_BACKGROUND;
    viewer_hud_draw_sprite(background,
                           centre_x - (float)viewer_hud_sprite_width(background) * 0.5f,
                           centre_y - (float)viewer_hud_sprite_height(background) * 0.5f);
    if (g_hud_health_fraction > 0.0f) {
        float damage_fraction = 1.0f - g_hud_health_fraction;
        uint32_t fill = g_hud_screen + HUD_POWERBAR_FILL;
        float fill_x = centre_x - 2.0f;
        float fill_y = centre_y - 2.0f;
        float fill_width = (float)viewer_hud_sprite_width(fill);
        float fill_height = (float)viewer_hud_sprite_height(fill);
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
