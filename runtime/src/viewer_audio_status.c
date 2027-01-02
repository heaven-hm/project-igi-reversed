/* Game Runtime viewer: the audio and on-screen text half.
 *
 * The `[viewer]` section's `sound` plays through the game's sound system.
 * `message` cannot: the game's HUD status message is level-bound (see
 * viewer_message_show), and a level-less viewer has none of the state it reads.
 *
 * A normal run has a level, and `LevelStart` is what loads the sound tables.
 * The viewer has no level, so it loads the sound list and definitions itself
 * before the first sound, and drives the sound controller from the frame hook,
 * because the viewer's frame loop runs no game task loop.
 */
#include "runtime.h"
#include "viewer.h"
#include "../../src/igi.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* The game-root task manager pointer: Game + 0x44 (the owner the status
 * message task is parented to when there is no level task to parent it to). */
#define GAME_ROOT_OFFSET 0x44u

/* The sound directory the sound definitions and the sound list are loaded
 * from, as LevelStart loads them: the game's own strings "LOCAL:common/sounds"
 * and "LOCAL:common/sounds/" in its data segment (LevelStart's arguments to
 * SoundLoad and SoundSys_LoadDefs). */
#define GAME_SOUND_LIST_DIR 0x00539738u
#define GAME_SOUND_DEF_DIR 0x005396C8u

static uint32_t viewer_message_screen;

static void viewer_feature_log(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fputs("viewer-audio: ", stdout);
    vfprintf(stdout, format, arguments);
    va_end(arguments);
    fputc('\n', stdout);
    fflush(stdout);
}

/* One recovered native through the guest call path: the same dispatch the
 * game's own calls take, so an active C11 native and a guest body both work. */
static uint32_t viewer_call(const char *symbol_name, int argument_count, const uint32_t *arguments)
{
    Ctx *context = rt_current_ctx();
    uint32_t address = src_symbol_address(symbol_name);
    if (!context || address == 0u) {
        viewer_feature_log("no recovered symbol named %s", symbol_name ? symbol_name : "(null)");
        return 0u;
    }
    return guest_call(context, address, argument_count, arguments);
}

static uint32_t viewer_game(void)
{
    return viewer_call("Game_Get", 0, NULL);
}

static uint32_t viewer_game_root(void)
{
    uint32_t game = viewer_game();
    if (game == 0u)
        return 0u;
    return *(uint32_t *)igi_ptr((uintptr_t)(game + GAME_ROOT_OFFSET));
}

/* ---- sound -------------------------------------------------------------- */

static void viewer_sound_start(const char *sound_name)
{
    uint32_t owner = viewer_game_root();
    uint32_t list_directory = GAME_SOUND_LIST_DIR;
    uint32_t def_directory = GAME_SOUND_DEF_DIR;

    /* LevelStart's two sound loads: the list of sound files, then the sound
     * definitions the lookup by name needs. Both are skipped in a level-less
     * run, so the viewer runs them. */
    viewer_call("SoundLoad", 1, &list_directory);
    uint32_t def_arguments[2] = { owner, def_directory };
    uint32_t defs = viewer_call("SoundSys_LoadDefs", 2, def_arguments);
    viewer_feature_log("sound defs task %08X, sound system ready %u", defs,
                       viewer_call("Sound_IsReady", 0, NULL));

    uint32_t name_address = scratch_strdup_permanent(sound_name);
    uint32_t hash_bucket = viewer_call("Sound_HashBucket", 1, &name_address);
    uint32_t hash_name = (uint32_t)viewer_call("Sound_HashName", 1, &name_address);
    uint32_t find_arguments[2] = { hash_bucket, hash_name };
    uint32_t loaded_sound = viewer_call("Sound_Find", 2, find_arguments);
    viewer_feature_log("sound '%s' bucket %u name %u, loaded sound %08X", sound_name,
                       hash_bucket, hash_name, loaded_sound);
    if (loaded_sound == 0u) {
        /* Sound_PlayName queues a request for any name, even one Sound_Find
         * cannot resolve; do not request a play for a sound the game does not
         * have, and report the miss instead. */
        viewer_feature_log("sound '%s' not found in the game sound data; no play requested",
                           sound_name);
        return;
    }

    uint32_t play_arguments[3] = { name_address, 0u, 0u };
    uint32_t started = viewer_call("Sound_PlayName", 3, play_arguments);
    viewer_feature_log("sound '%s' play request -> %u", sound_name, started);
}

static void viewer_sound_frame(void)
{
    static int last_voice_count = -1;
    /* The sound controller is what turns a queued SoundInst into a voice and
     * keeps it alive; nothing else in the viewer advances it. */
    viewer_call("SoundSysController_Run", 0, NULL);
    int voices = (int)viewer_call("Sound_GetVoiceCount", 0, NULL);
    if (voices != last_voice_count) {
        last_voice_count = voices;
        viewer_feature_log("sound voices playing: %d", voices);
    }
}

/* ---- status message ----------------------------------------------------- */

static int viewer_message_show(const char *text, uint32_t owner)
{
    if (viewer_game() == 0u) {
        /* The game's HUD status message is level-bound: its font comes from
         * the LevelFlow MenuManager and its calling flow reaches the HUD
         * through StatusScreen_Get(). A level-less viewer has neither, so the
         * line is reported and not drawn. */
        viewer_feature_log("message \"%s\" blocked: no Game/LevelFlow in a level-less viewer", text);
        return 0;
    }

    if (viewer_message_screen == 0u) {
        uint32_t screen_arguments[1] = { owner };
        viewer_message_screen = viewer_call("StatusMessageScreen_New", 1, screen_arguments);
        if (viewer_message_screen == 0u) {
            viewer_feature_log("StatusMessageScreen_New returned no screen");
            return 0;
        }
        viewer_call("StatusMessageScreen_Create", 1, &viewer_message_screen);
    }

    uint32_t text_address = scratch_strdup_permanent(text);
    uint32_t portrait = scratch_strdup_permanent("");
    uint32_t voice = scratch_strdup_permanent("");
    uint32_t show_arguments[4] = { owner, text_address, portrait, voice };
    uint32_t message_task = viewer_call("StatusMessageShow", 4, show_arguments);
    viewer_feature_log("message \"%s\" task %08X", text, message_task);
    if (message_task == 0u)
        return 0;

    /* StatusMessage_Run is the flow that adds the task to the screen, but it
     * reaches the screen through StatusScreen_Get() (the HUD task the level
     * creates) and that task does not exist in the viewer. Add the message to
     * the screen directly instead: same native, same screen. */
    uint32_t add_arguments[2] = { viewer_message_screen, message_task };
    viewer_call("StatusMessageScreen_AddMessage", 2, add_arguments);
    return 1;
}

static void viewer_message_frame(void)
{
    if (viewer_message_screen == 0u)
        return;
    viewer_call("StatusMessageScreen_Run", 1, &viewer_message_screen);
    viewer_call("StatusMessageScreen_Draw", 1, &viewer_message_screen);
}

/* ---- viewer hooks ------------------------------------------------------- */

void viewer_features_start(void)
{
    const ViewerConfig *config = viewer_config();
    if (!config)
        return;
    uint32_t owner = viewer_game_root();

    if (config->message && config->message[0])
        viewer_message_show(config->message, owner);
    if (config->sound && config->sound[0])
        viewer_sound_start(config->sound);
}

void viewer_features_frame(void)
{
    const ViewerConfig *config = viewer_config();
    if (!config)
        return;
    if (config->sound && config->sound[0])
        viewer_sound_frame();
    if (config->message && config->message[0])
        viewer_message_frame();
}
