"""Reversed Mods - Code below here updated to add mods to original game cheat tests.

Each cheat writes a field the recovered game code already reads, so the
portable test compiles the cheat module with the host compiler and checks the
exact guest-memory effect against a seeded image: health mode sets the engine's
invulnerability byte at Game+0xe1 that PlayerXPHit reads in every damage
handler.  The console command that drives it is checked in the same harness.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit_cheats.h"
#include "toolkit_console.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

#define TEST_HUMAN_DAMAGE_OFFSET 0x254u
#define TEST_HUMAN_POSITION_OFFSET 0x20u
#define TEST_HUMAN_STATE_OFFSET 0x2FCu
#define TEST_HUMAN_DEAD_OFFSET 0x33Cu
#define TEST_AMMO_FLAG_ADDRESS 0x0056E214u

void *Game_Get(void)
{
    return NULL;
}

static char console_output[8192];
static size_t console_output_used;

void toolkit_status_message(const char *text)
{
    (void)text;
}

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat;
    (void)sev;
    va_list arguments;
    va_start(arguments, fmt);
    int written = vsnprintf(console_output + console_output_used,
                            sizeof(console_output) - console_output_used, fmt, arguments);
    va_end(arguments);
    if (written > 0) {
        size_t room = sizeof(console_output) - console_output_used;
        console_output_used += (size_t)written < room ? (size_t)written : room - 1u;
        if (console_output_used + 1u < sizeof(console_output))
            console_output[console_output_used++] = '\n';
    }
}

const SrcFuncMeta g_src_active_meta[] = { { 0, "", "", 0, 0, 0 } };
const uint32_t g_src_active_meta_count = 0u;

const SrcFuncMeta *src_active_lookup(uint32_t address)
{
    (void)address;
    return NULL;
}

static Ctx fake_context;
static uint32_t last_call_address;
static int last_call_argument_count;
static uint32_t last_call_arguments[8];

int Human_GetState(void *human)
{
    return (int)RD32((uint32_t)(uintptr_t)human + TEST_HUMAN_STATE_OFFSET);
}

uint8_t Human_IsDead(int32_t human)
{
    return (uint8_t)RD32((uint32_t)human + TEST_HUMAN_DEAD_OFFSET);
}

uint32_t scratch_strdup_permanent(const char *text)
{
    static uint32_t scratch = 0x00400000u;
    uint32_t length = (uint32_t)strlen(text) + 1u;
    uint32_t address = scratch;
    scratch += (length + 15u) & ~15u;
    if (scratch >= g_guest_mem_size)
        return 0;
    memcpy(g_mem + address, text, length);
    return address;
}

uint32_t src_symbol_address(const char *function_name)
{
    if (strcmp(function_name, "AppContext_GetCountry") == 0)
        return 0x0048F2F0u;
    if (strcmp(function_name, "AppContext_IsGerman") == 0)
        return 0x0048F2C0u;
    if (strcmp(function_name, "AppContext_GetWinInput") == 0)
        return 0x0048F270u;
    if (strcmp(function_name, "AppContext_SetCountry") == 0)
        return 0x0048F300u;
    if (strcmp(function_name, "AppContext_SetGerman") == 0)
        return 0x0048F2B0u;
    if (strcmp(function_name, "AppContext_SetWinInput") == 0)
        return 0x0048F280u;
    if (strcmp(function_name, "Main_ParseGermanyCB") == 0)
        return 0x0048F930u;
    if (strcmp(function_name, "Main_ParseUSACB") == 0)
        return 0x0048F950u;
    if (strcmp(function_name, "Main_ParseHardcoreGermanCB") == 0)
        return 0x0048F960u;
    if (strcmp(function_name, "Main_ParseWinInputCB") == 0)
        return 0x0048F920u;
    if (strcmp(function_name, "Flow_SetRequest") == 0)
        return 0x004028A0u;
    return 0;
}

#define TEST_COUNTRY_ADDRESS 0x005C8C20u
static int fake_german;
static int fake_win_input;
static uint32_t last_flow_request;

typedef struct TestCall {
    uint32_t address;
    int argument_count;
    uint32_t first_argument;
} TestCall;

static TestCall call_log[64];
static int call_log_count;

static void clear_calls(void)
{
    call_log_count = 0;
}

static int called(uint32_t address)
{
    for (int index = 0; index < call_log_count; index++)
        if (call_log[index].address == address)
            return 1;
    return 0;
}

static int called_with(uint32_t address, uint32_t argument)
{
    for (int index = 0; index < call_log_count; index++)
        if (call_log[index].address == address && call_log[index].argument_count == 1 &&
            call_log[index].first_argument == argument)
            return 1;
    return 0;
}

static void write_country(const char *text)
{
    memset(g_mem + TEST_COUNTRY_ADDRESS, 0, 64u);
    memcpy(g_mem + TEST_COUNTRY_ADDRESS, text, strlen(text) + 1u);
}

Ctx *rt_current_ctx(void)
{
    return &fake_context;
}

uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count, const uint32_t *arguments)
{
    (void)context;
    last_call_address = function_address;
    last_call_argument_count = argument_count;
    if (call_log_count < 64) {
        call_log[call_log_count].address = function_address;
        call_log[call_log_count].argument_count = argument_count;
        call_log[call_log_count].first_argument = argument_count > 0 ? arguments[0] : 0u;
        call_log_count++;
    }
    for (int index = 0; index < argument_count && index < 8; index++)
        last_call_arguments[index] = arguments[index];
    switch (function_address) {
    case 0x0048F2F0u: /* AppContext_GetCountry */
        return TEST_COUNTRY_ADDRESS;
    case 0x0048F2C0u: /* AppContext_IsGerman */
        return (uint32_t)fake_german;
    case 0x0048F270u: /* AppContext_GetWinInput */
        return (uint32_t)fake_win_input;
    case 0x0048F300u: /* AppContext_SetCountry */
        write_country((const char *)(g_mem + arguments[0]));
        return 0;
    case 0x0048F2B0u: /* AppContext_SetGerman */
        fake_german = (int)arguments[0];
        return 0;
    case 0x0048F280u: /* AppContext_SetWinInput */
        fake_win_input = (int)arguments[0];
        return 0;
    case 0x0048F930u: /* Main_ParseGermanyCB */
        write_country("Germany");
        fake_german = 1;
        return 0;
    case 0x0048F950u: /* Main_ParseUSACB */
        write_country("USA");
        return 0;
    case 0x0048F960u: /* Main_ParseHardcoreGermanCB */
        fake_german = 0;
        return 0;
    case 0x0048F920u: /* Main_ParseWinInputCB */
        fake_win_input = 1;
        return 0;
    case 0x004028A0u: /* Flow_SetRequest */
        last_flow_request = (uint32_t)arguments[0];
        return 0;
    default:
        return 0x77u;
    }
}

static int failures;

static void check(int condition, const char *what)
{
    if (!condition) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}

static float read_float(uint32_t address)
{
    float value;
    memcpy(&value, g_mem + address, 4u);
    return value;
}

static double read_double(uint32_t address)
{
    double value;
    memcpy(&value, g_mem + address, 8u);
    return value;
}

int main(void)
{
    g_guest_mem_size = 0x600000u;
    g_mem = calloc(1, g_guest_mem_size);
    if (!g_mem)
        return 2;
    uint32_t human = 0x00200000u;

    /* Defaults: nothing armed. */
    check(!toolkit_cheat_health_enabled(), "health mode off by default");

    /* Health mode sets the engine invulnerability byte at Game+0xe1 that
     * PlayerXPHit reads in every damage handler (PlayerXPHit returns it). */
    const uint32_t game = 0x00300000u;
    memcpy(g_mem + 0x0057BABCu, &game, 4u);
    float damage = 12.5f;
    memcpy(g_mem + human + TEST_HUMAN_DAMAGE_OFFSET, &damage, 4u);
    uint32_t state = 3u;
    memcpy(g_mem + human + TEST_HUMAN_STATE_OFFSET, &state, 4u);
    toolkit_cheats_note_player(human);
    check(g_mem[game + 0xE1u] == 0u, "engine invulnerability flag untouched while health mode is off");
    toolkit_cheat_health(1);
    check(g_mem[game + 0xE1u] == 1u, "health mode sets the engine invulnerability flag PlayerXPHit reads");
    check(read_float(human + TEST_HUMAN_DAMAGE_OFFSET) == 12.5f,
          "the runtime leaves the damage accumulator to the damage handlers");
    g_mem[game + 0xE1u] = 0u; /* a level reset clears the Game byte */
    toolkit_cheats_note_player(human);
    check(g_mem[game + 0xE1u] == 1u, "health mode reasserts the engine flag each observed frame");
    toolkit_cheat_health(0);
    check(g_mem[game + 0xE1u] == 0u, "disabling health clears the engine invulnerability flag");

    /* Unlimited ammo is a branch in the weapon state bodies, so the runtime
     * only owns the flag and leaves the game's own 0x0056E214 field alone. */
    check(!toolkit_cheat_ammo_enabled(), "unlimited ammo off by default");
    toolkit_cheat_ammo(1);
    check(toolkit_cheat_ammo_enabled(), "unlimited ammo flag is set");
    check(g_mem[TEST_AMMO_FLAG_ADDRESS] == 0, "the game's ammo field is left to the bodies");
    toolkit_cheat_ammo(0);
    check(g_mem[TEST_AMMO_FLAG_ADDRESS] == 0, "disabling clears the flag");

    /* Teleport: the runtime arms a target and the write lives in the
     * HumanPlayer_Update body, so the runtime only hands the target over. */
    check(!toolkit_cheat_teleport_pending(), "no teleport pending by default");
    toolkit_cheat_teleport(10.0, 2.0, -30.0);
    check(toolkit_cheat_teleport_pending(), "teleport is armed");
    double teleport_x = 0.0, teleport_y = 0.0, teleport_z = 0.0;
    check(toolkit_cheat_teleport_take(&teleport_x, &teleport_y, &teleport_z) == 1,
          "the armed target is taken once");
    check(teleport_x == 10.0 && teleport_y == 2.0 && teleport_z == -30.0,
          "the target reaches the body in world units");
    check(!toolkit_cheat_teleport_pending(), "the request is cleared after taking");
    check(toolkit_cheat_teleport_take(&teleport_x, &teleport_y, &teleport_z) == 0,
          "no second take without arming");
    double sentinel = 7.0;
    memcpy(g_mem + human + TEST_HUMAN_POSITION_OFFSET, &sentinel, 8u);
    toolkit_cheats_note_player(human);
    check(read_double(human + TEST_HUMAN_POSITION_OFFSET) == 7.0,
          "the runtime leaves the position field to the body");

    /* Slow motion scales the GetTickCount clock. */
    check(toolkit_cheat_slow_percent() == 100, "slow motion normal by default");
    check(toolkit_cheat_scale_ms(1000u) == 1000u, "100%% is the identity");
    toolkit_cheat_slow(50);
    check(toolkit_cheat_scale_ms(1000u) == 500u, "50%% halves the clock");
    check(toolkit_cheat_scale_ms(33u) == 16u, "fractions truncate");
    toolkit_cheat_slow(200);
    check(toolkit_cheat_slow_percent() == 100, "percent clamps at 100");
    toolkit_cheat_slow(0);
    check(toolkit_cheat_slow_percent() == 1, "percent clamps at 1");
    toolkit_cheat_slow(25);
    check(toolkit_cheat_scale_ms(1u) == 1u, "a scaled 1 ms tick still advances the clock");
    check(toolkit_cheat_scale_ms(40u) == 10u, "25%% of 40 ms is 10 ms");
    check(toolkit_cheat_scale_ms(0u) == 0u, "zero stays zero");
    toolkit_cheat_slow(100);

    /* Weather: the runtime owns the mode, the recovered rain bodies read it
     * through igi_weather_mode(). */
    check(toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_OFF, "weather off by default");
    check(toolkit_cheat_weather(TOOLKIT_WEATHER_RAIN) == TOOLKIT_WEATHER_RAIN,
          "weather selects rain");
    check(strcmp(toolkit_cheat_weather_name(), "rain") == 0, "weather name is rain");
    check(toolkit_cheat_weather(TOOLKIT_WEATHER_SNOW) == TOOLKIT_WEATHER_SNOW,
          "weather selects snow");
    check(strcmp(toolkit_cheat_weather_name(), "snow") == 0, "weather name is snow");
    check(toolkit_cheat_weather(9) == TOOLKIT_WEATHER_OFF, "weather clamps to off");
    check(strcmp(toolkit_cheat_weather_name(), "off") == 0, "weather name is off");

    /* Weapon grant is armed by the runtime and added by the HumanPlayer_Update
     * body through the recovered AmmoList_Add. */
    toolkit_cheat_weapon(3, 90);
    check(toolkit_cheat_weapon_pending(), "weapon grant is armed");
    toolkit_cheats_note_player(human);
    check(toolkit_cheat_weapon_pending(), "the runtime does not consume the grant");
    int weapon_id = 0, weapon_amount = 0;
    check(toolkit_cheat_weapon_take(&weapon_id, &weapon_amount) == 1,
          "the armed grant is taken once by the body");
    check(weapon_id == 3 && weapon_amount == 90, "weapon id and amount reach the body");
    check(!toolkit_cheat_weapon_pending(), "the request is cleared after taking");
    check(toolkit_cheat_weapon_take(&weapon_id, &weapon_amount) == 0,
          "no second take without arming");

    /* Jump and Speed provide the values the active HumanPlayer native writes
     * into the parameter globals; Jump uses DefineHumanPlayerGeneral's script
     * units, whose stock parameter 27 is stored as 27 * 4.096e6 * 9.259259e-6. */
    float speed_stock = 1.75f;
    float forward_stock = 663.70368512f;
    float jump_stock = 1024.0f;
    memcpy(g_mem + 0x0056E1E8u, &speed_stock, 4u);
    memcpy(g_mem + 0x0056E1ECu, &forward_stock, 4u);
    memcpy(g_mem + 0x0056E1F0u, &jump_stock, 4u);
    toolkit_cheat_capture_human_parameters();
    check(toolkit_cheat_speed_value() == 1.75 && toolkit_cheat_jump_value() > 26.99 &&
              toolkit_cheat_jump_value() < 27.01,
          "capture records the stock parameters in script units");
    toolkit_cheat_speed(30.0);
    toolkit_cheat_jump(70.0);
    float speed_out = 0.0f, jump_out = 0.0f, forward_out = 0.0f;
    check(toolkit_cheat_human_parameters_apply(&speed_out, &jump_out, &forward_out) == 1,
          "the native gate supplies overridden parameters");
    check(speed_out == 30.0f, "speed 30 is provided literally");
    check(jump_out > 2654.81f && jump_out < 2654.82f,
          "jump 70 is scaled to DefineHumanPlayerGeneral's stored parameter");
    check(forward_out > 1720.70f && forward_out < 1720.73f,
          "the forward impulse scales with the jump ratio");
    memcpy(g_mem + 0x0056E1E8u, &speed_out, 4u);
    memcpy(g_mem + 0x0056E1F0u, &jump_out, 4u);
    check(read_float(0x0056E1E8u) == 30.0f && read_float(0x0056E1F0u) == jump_out,
          "the native reads the same supplied values");
    check(toolkit_cheat_speed_value() == 30.0 && toolkit_cheat_jump_value() == 70.0,
          "the UI reads the entered values back");
    toolkit_cheat_speed_off();
    toolkit_cheat_jump_off();
    check(toolkit_cheat_human_parameters_apply(&speed_out, &jump_out, &forward_out) == 1,
          "off supplies the captured stock values once");
    check(speed_out == 1.75f && jump_out > 1023.9f && jump_out < 1024.1f &&
              forward_out > 663.69f && forward_out < 663.72f,
          "off restores the captured stock values");
    memcpy(g_mem + 0x0056E1E8u, &speed_out, 4u);
    memcpy(g_mem + 0x0056E1F0u, &jump_out, 4u);
    check(read_float(0x0056E1E8u) == 1.75f && read_float(0x0056E1F0u) > 1023.9f &&
              read_float(0x0056E1F0u) < 1024.1f,
          "the native receives the stock values on off");
    check(toolkit_cheat_human_parameters_apply(&speed_out, &jump_out, &forward_out) == 0,
          "once restored the default gate writes nothing");
    check(toolkit_cheat_jump_enabled() == 0 && toolkit_cheat_speed_enabled() == 0,
          "off leaves both mods disabled");

    /* Built-in cheats call the game's own C11 natives and read back the
     * observable state through the getters. */
    write_country("US");
    fake_german = 0;
    fake_win_input = 0;
    last_flow_request = 0;
    check(toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_STOCK,
          "country starts at stock");
    clear_calls();
    check(toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_GERMANY) ==
              TOOLKIT_CHEAT_COUNTRY_GERMANY,
          "country germany selects the German country");
    check(called(0x0048F930u),
          "country germany calls Main_ParseGermanyCB");
    check(strcmp(toolkit_cheat_country_value(), "Germany") == 0,
          "the country read back is Germany");
    check(toolkit_cheat_country_german() == 1 && fake_german == 1,
          "the German flag read back is 1");
    clear_calls();
    check(toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_USA) == TOOLKIT_CHEAT_COUNTRY_USA,
          "country usa selects the USA country");
    check(called(0x0048F950u),
          "country usa calls Main_ParseUSACB");
    check(strcmp(toolkit_cheat_country_value(), "USA") == 0,
          "the country read back is USA");
    clear_calls();
    check(toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_STOCK) ==
              TOOLKIT_CHEAT_COUNTRY_STOCK,
          "country stock restores the captured country");
    check(called_with(0x0048F2B0u, 0u),
          "restoring the country calls AppContext_SetGerman with the stock flag");
    check(strcmp(toolkit_cheat_country_value(), "US") == 0 && fake_german == 0,
          "stock country and German flag are restored through the setters");

    clear_calls();
    check(toolkit_cheat_hardcore(1) == 1 && toolkit_cheat_hardcore_enabled(),
          "hardcore on is enabled");
    check(called(0x0048F960u),
          "hardcore on calls Main_ParseHardcoreGermanCB");
    check(toolkit_cheat_country_german() == 0,
          "hardcore on clears the German flag");
    toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_GERMANY);
    clear_calls();
    check(toolkit_cheat_hardcore(0) == 0 && called_with(0x0048F2B0u, 0u),
          "hardcore off calls AppContext_SetGerman with the stock flag");
    check(fake_german == 0, "hardcore off restores the stock German flag");

    clear_calls();
    check(toolkit_cheat_win_input(1) == 1 && toolkit_cheat_win_input_enabled(),
          "wininput on is enabled");
    check(called(0x0048F920u),
          "wininput on calls Main_ParseWinInputCB");
    check(toolkit_cheat_win_input_value() == 1,
          "the WinInput flag read back is 1");
    clear_calls();
    check(toolkit_cheat_win_input(0) == 0 && called_with(0x0048F280u, 0u),
          "wininput off calls AppContext_SetWinInput");
    check(toolkit_cheat_win_input_value() == 0 && fake_win_input == 0,
          "wininput off restores the stock flag");

    /* Reset restores the built-in switches to their captured stock state. */
    toolkit_cheat_country(TOOLKIT_CHEAT_COUNTRY_GERMANY);
    toolkit_cheat_win_input(1);
    toolkit_cheats_reset();
    check(toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_STOCK &&
              strcmp(toolkit_cheat_country_value(), "US") == 0,
          "reset restores the stock country");
    check(toolkit_cheat_win_input_enabled() == 0 && fake_win_input == 0,
          "reset restores the stock WinInput flag");
    check(toolkit_cheat_hardcore_enabled() == 0, "reset clears the hardcore toggle");

    /* Console command drives the cheat. */
    toolkit_cheats_reset();
    toolkit_console_reset();
    g_rt_config.toolkit_enabled = 1;
    g_rt_config.toolkit_console = 1;
    console_output_used = 0;
    console_output[0] = '\0';
    check(toolkit_console_execute("health on") == 0 && toolkit_cheat_health_enabled(), "health on");
    check(toolkit_console_execute("health off") == 0 && !toolkit_cheat_health_enabled(), "health off");
    check(toolkit_console_execute("ammo on") == 0 && toolkit_cheat_ammo_enabled(), "ammo on");
    check(toolkit_console_execute("anaconda on") == 0 && toolkit_cheat_anaconda_enabled(),
          "anaconda on");
    check(toolkit_console_execute("slow 25") == 0 && toolkit_cheat_slow_percent() == 25, "slow 25");
    check(toolkit_console_execute("slow off") == 0 && toolkit_cheat_slow_percent() == 100, "slow off");
    check(toolkit_console_execute("slow 0") == -1, "slow below range fails");
    check(toolkit_console_execute("jump 70") == 0 && toolkit_cheat_jump_value() == 70.0,
          "jump 70 sets the literal jump value");
    check(toolkit_console_execute("speed 30") == 0 && toolkit_cheat_speed_value() == 30.0,
          "speed 30 sets the literal speed value");
    check(toolkit_console_execute("jump off") == 0 &&
              toolkit_cheat_jump_value() > 26.99 && toolkit_cheat_jump_value() < 27.01,
          "jump off restores the stock value");
    check(toolkit_console_execute("speed off") == 0 && toolkit_cheat_speed_value() == 1.75,
          "speed off restores the stock value");
    check(toolkit_console_execute("jump") == -1, "jump needs a number or off");
    check(toolkit_console_execute("speed fast") == -1, "speed rejects non-numbers");
    check(strstr(console_output, "jump 70") != NULL &&
              strstr(console_output, "speed 30") != NULL,
          "the console echoes the accepted values");
    check(toolkit_console_execute("health maybe") == -1, "bad toggle fails");
    check(toolkit_console_execute("weather rain") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_RAIN,
          "weather rain from the console");
    check(toolkit_console_execute("weather snow") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_SNOW,
          "weather snow from the console");
    check(toolkit_console_execute("weather off") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_OFF,
          "weather off from the console");
    check(toolkit_console_execute("weather maybe") == -1, "bad weather fails");
    check(toolkit_console_execute("country germany") == 0 &&
              toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_GERMANY,
          "country germany from the console");
    check(strstr(console_output, "country germany via Main_ParseGermanyCB") != NULL,
          "the console logs the native and the read-back country");
    check(toolkit_console_execute("country usa") == 0 &&
              toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_USA,
          "country usa from the console");
    check(toolkit_console_execute("country stock") == 0 &&
              toolkit_cheat_country_mode() == TOOLKIT_CHEAT_COUNTRY_STOCK,
          "country stock from the console");
    check(toolkit_console_execute("country klingon") == -1, "bad country fails");
    check(toolkit_console_execute("hardcore on") == 0 &&
              toolkit_cheat_hardcore_enabled() == 1,
          "hardcore on from the console");
    check(toolkit_console_execute("hardcore off") == 0 &&
              toolkit_cheat_hardcore_enabled() == 0,
          "hardcore off from the console");
    check(toolkit_console_execute("hardcore maybe") == -1, "bad hardcore value fails");
    check(toolkit_console_execute("wininput on") == 0 &&
              toolkit_cheat_win_input_enabled() == 1,
          "wininput on from the console");
    check(toolkit_console_execute("wininput off") == 0 &&
              toolkit_cheat_win_input_enabled() == 0,
          "wininput off from the console");
    check(toolkit_console_execute("wininput maybe") == -1, "bad wininput value fails");
    check(toolkit_console_execute("weapon 5 10") == 0 && toolkit_cheat_weapon_pending(), "weapon command arms");
    check(toolkit_console_execute("weapon x") == -1, "weapon needs a numeric id");
    check(toolkit_console_execute("status") == 0, "cheat status prints");
    check(toolkit_console_execute("slow 50") == 0 && toolkit_cheat_slow_percent() == 50,
          "slow motion set from the console");
    check(toolkit_console_execute("weather rain") == 0 &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_RAIN,
          "weather armed before reset");
    check(toolkit_console_execute("reset") == 0 && toolkit_cheat_slow_percent() == 100 &&
              !toolkit_cheat_health_enabled() && !toolkit_cheat_ammo_enabled() &&
              !toolkit_cheat_anaconda_enabled() &&
              toolkit_cheat_weather_mode() == TOOLKIT_WEATHER_OFF,
          "reset restores every mod to stock");
    check(strstr(console_output,
                 "status health=0 ammo=1 magz=0 anaconda=1 slow=100% teleport=0 weapon=1") != NULL &&
              strstr(console_output, "weather=off") != NULL,
          "cheat status line");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit cheat checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_toolkit_cheats_health_mode_and_console_command(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_cheats_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_cheats_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_cheats.c"),
            str(ROOT / "runtime" / "src" / "toolkit_console.c"),
            str(ROOT / "src" / "toolkit_guest.c"),
            str(ROOT / "runtime" / "src" / "config.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit cheat checks passed" in proc.stdout
