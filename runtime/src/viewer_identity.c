/* Game Runtime viewer: the startup identity line.  See
 * runtime/include/viewer_identity.h for the contract. */
#include "viewer_identity.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static size_t identity_append(char *out, size_t size, size_t used, const char *format, ...)
{
    if (!out || size == 0 || used >= size - 1)
        return used;
    va_list arguments;
    va_start(arguments, format);
    int written = vsnprintf(out + used, size - used, format, arguments);
    va_end(arguments);
    if (written < 0)
        return used;
    size_t remaining = size - used - 1;
    return used + ((size_t)written < remaining ? (size_t)written : remaining);
}

static const char *identity_text(const char *value)
{
    return value ? value : "";
}

/* What the run shows, from the presentation the section's kind selected. */
static size_t identity_append_shows(char *out, size_t size, size_t used,
                                    const ViewerConfig *config)
{
    const ViewerPresentation *presentation = config->presentation;
    used = identity_append(out, size, used, " | shows");
    if (config->human) {
        used = identity_append(out, size, used, " human '%s' view %s anim %d",
                               identity_text(config->model),
                               config->human_view_third ? "third" : "first",
                               config->human_anim);
        return used;
    }
    if (presentation->shows_scene) {
        used = identity_append(out, size, used, " model '%s' dir '%s' file '%s'",
                               identity_text(config->model),
                               identity_text(config->model_dir),
                               identity_text(config->model_file));
    }
    if (presentation->shows_hud) {
        used = identity_append(out, size, used, " weapon '%s' ammo %d mag %d health %d",
                               identity_text(config->hud_weapon), config->hud_ammo,
                               config->hud_mag, config->hud_health);
    }
    if (presentation->shows_sound)
        used = identity_append(out, size, used, " sound '%s'", identity_text(config->sound));
    if (presentation->shows_message)
        used = identity_append(out, size, used, " message '%s'", identity_text(config->message));
    if (presentation->playable)
        used = identity_append(out, size, used, " level %d", config->level);
    if (config->script && config->script[0])
        used = identity_append(out, size, used, " script '%s'", config->script);
    return used;
}

/* Where the section identity came from: the ini file and block, or the
 * command-line name with the ini block it failed to find. */
static size_t identity_append_source(char *out, size_t size, size_t used,
                                     const ViewerConfig *config)
{
    used = identity_append(out, size, used, " | identity from ");
    if (config->section_from_ini && config->ini_path[0])
        return identity_append(out, size, used, "%s [%s]", config->ini_path, config->section);
    used = identity_append(out, size, used, "command line --viewer %s", config->section);
    if (config->ini_path[0])
        return identity_append(out, size, used, " (no [%s] block in %s)", config->section,
                               config->ini_path);
    return identity_append(out, size, used, " (no ini file)");
}

int viewer_identity_line(const ViewerConfig *config, char *out, size_t size)
{
    if (!out || size == 0)
        return 0;
    out[0] = '\0';
    if (!config || !config->presentation)
        return 0;

    const ViewerPresentation *presentation = config->presentation;
    size_t used = identity_append(out, size, 0, "viewer: section [%s] kind %s -> %s",
                                  identity_text(config->section), presentation->kind,
                                  identity_text(presentation->label));
    if (config->kind_defaulted) {
        if (config->kind_text && config->kind_text[0])
            used = identity_append(out, size, used,
                                   " (default: section kind '%s' is unknown)", config->kind_text);
        else
            used = identity_append(out, size, used, " (default: the section names no kind)");
    }
    used = identity_append_shows(out, size, used, config);
    used = identity_append_source(out, size, used, config);
    used = identity_append(out, size, used, " | frames %d capture '%s'", config->frames,
                           identity_text(config->capture));
    return (int)used;
}
