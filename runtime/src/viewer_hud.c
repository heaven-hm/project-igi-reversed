/* Game Runtime viewer: the game's own HUD for a `kind = hud` section.
 *
 * The section names the values a player would see change while playing:
 *
 *     [hud]
 *     kind   = hud
 *     weapon = m16          ; the weapon the HUD names and shows the icon of
 *     ammo   = 30           ; rounds in the magazine
 *     mag    = 120          ; rounds in reserve
 *     health = 55           ; health percent
 *
 * The picture is the game's own HUD, never a host overlay.  `StatusScreen_New`
 * creates the game's HUD task (StatusScreen_Create loads the STATUSSCREEN
 * sprites: the power bar, every weapon icon, and the two HUD text grids), and
 * the frame draws it with the drawing natives the game's own HUD handlers use:
 * `Draw_Sprite` + `QVertex_DrawQuadUV` for the power bar (the two calls
 * Human_RenderHandler makes for the player's health) and `Text_SetString` +
 * `Text_DrawAlt` in the HUD's text grid for the weapon name and ammo count
 * (the calls Gun_DrawAmmoCount and Gun_HudHandler make), at the same anchors
 * they compute from the display mode.
 *
 * The HUD's own draw entry (StatusScreen_Draw, Human_RenderHandler,
 * Gun_HudHandler) is bound to a level: the HUD's task is created by
 * GameScreen_New inside LevelStart and those handlers read the Game object,
 * which only a level load creates.  The viewer therefore builds the same HUD
 * task through StatusScreen_New and calls the drawing natives directly.
 */
#include "runtime.h"
#include "viewer.h"
#include "../../src/igi.h"
#include "../../src/us_guest_types.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* StatusScreen members (StatusScreen_Create): the 2D scene, the power bar's
 * background and fill sprites and the text grid the HUD writes into. */
#define HUD_SCENE 0x20u
#define HUD_POWERBAR_BACKGROUND 0x8cu
#define HUD_POWERBAR_FILL 0xa4u
#define HUD_MAIN_TEXT 0x4e0u

/* Weapon icons StatusScreen_Create loads, by the weapon the section names. */
typedef struct HudWeaponIcon {
    const char *name;
    uint32_t sprite_offset;
} HudWeaponIcon;

static const HudWeaponIcon g_hud_weapon_icons[] = {
    { "ak47", 0x1c4u },
    { "binoculars", 0x1dcu },
    { "colt", 0x1f4u },
    { "deserteagle", 0x20cu },
    { "dragunov", 0x224u },
    { "flashgrenade", 0x23cu },
    { "glock", 0x254u },
    { "health", 0x26cu },
    { "jackhammer", 0x284u },
    { "knife", 0x29cu },
    { "law80", 0x2b4u },
    { "m16", 0x2ccu },
    { "m16a2", 0x2ccu },
    { "mp5", 0x2e4u },
    { "proximity", 0x2fcu },
    { "saw", 0x314u },
    { "spaz", 0x32cu },
    { "splintgrenade", 0x344u },
    { "stationary", 0x35cu },
    { "uzi", 0x374u },
};

static uint32_t g_hud_screen;
static uint32_t g_hud_weapon_name;
static uint32_t g_hud_ammo_text;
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

/* Write `guest_text` (a guest string) into the HUD's text grid and return the
 * glyph grid's width and height in pixels. */
static void viewer_hud_measure_text(uint32_t text_object, uint32_t guest_text,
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

/* The weapon icon the HUD shows for the named weapon (StatusScreen_Create's
 * sprite table), or 0 when the section names no weapon the HUD has an icon for. */
static uint32_t viewer_hud_weapon_icon(const char *weapon_name)
{
    if (!weapon_name || !weapon_name[0])
        return 0u;
    for (size_t index = 0; index < sizeof(g_hud_weapon_icons) / sizeof(g_hud_weapon_icons[0]); index++) {
        if (strcasecmp(g_hud_weapon_icons[index].name, weapon_name) == 0)
            return g_hud_screen + g_hud_weapon_icons[index].sprite_offset;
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

    /* StatusScreen_New runs the game's own StatusScreen_Create: it loads the
     * STATUSSCREEN sprites (power bar, weapon icons) and creates the HUD's
     * text grids.  No parent task: the viewer has no task tree. */
    uint32_t no_parent = 0u;
    g_hud_screen = viewer_hud_call("StatusScreen_New", 1, &no_parent);
    if (g_hud_screen == 0u) {
        viewer_hud_log("StatusScreen_New returned no HUD screen");
        return;
    }

    char ammo_text[48];
    if (config->hud_mag > 0)
        snprintf(ammo_text, sizeof(ammo_text), "%d / %d", config->hud_ammo, config->hud_mag);
    else
        snprintf(ammo_text, sizeof(ammo_text), "%d", config->hud_ammo);
    g_hud_weapon_name = scratch_strdup_permanent(config->hud_weapon && config->hud_weapon[0]
                                                      ? config->hud_weapon : "");
    g_hud_ammo_text = scratch_strdup_permanent(ammo_text);
    g_hud_health_fraction = (float)config->hud_health / 100.0f;
    if (g_hud_health_fraction > 1.0f)
        g_hud_health_fraction = 1.0f;
    if (g_hud_health_fraction < 0.0f)
        g_hud_health_fraction = 0.0f;

    viewer_hud_log("HUD screen %08X: weapon '%s' ammo '%s' health %d%%",
                   g_hud_screen, config->hud_weapon ? config->hud_weapon : "",
                   ammo_text, config->hud_health);
}

void viewer_hud_frame(void)
{
    if (g_hud_screen == 0u)
        return;
    const ViewerConfig *config = viewer_config();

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
    if (config && config->hud_weapon && config->hud_weapon[0]) {
        viewer_hud_measure_text(weapon_text, g_hud_weapon_name, &name_width, &name_height);
        viewer_hud_draw_text(weapon_text,
                             width * 0.984375f - (float)name_width,
                             height * 0.8958333f - 2.0f - (float)name_height);
    }
    uint32_t ammo_width = 0u, ammo_height = 0u;
    viewer_hud_measure_text(weapon_text, g_hud_ammo_text, &ammo_width, &ammo_height);
    viewer_hud_draw_text(weapon_text,
                         width * 0.984375f - 4.0f - (float)ammo_width,
                         height * 0.8958333f + 4.0f);

    uint32_t icon = viewer_hud_weapon_icon(config ? config->hud_weapon : "");
    if (icon != 0u) {
        uint32_t icon_width = viewer_hud_sprite_width(icon);
        uint32_t icon_height = viewer_hud_sprite_height(icon);
        viewer_hud_draw_sprite(icon,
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
