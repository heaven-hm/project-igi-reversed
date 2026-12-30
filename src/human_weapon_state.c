/* Reversed Mods - first-party accessors for the player weapon state machine.
 *
 * These helpers read and restore the fields of the HumanPlayer weapon state
 * machine (HumanPlayerSM weapon at HumanPlayer + 0xCF8) and the weapon
 * animation counters that follow it.  They are first-party helpers, not
 * recovered US-retail functions: no address in the retail image implements
 * them, so they carry no retail address header and no golden vector.
 *
 * The offsets are the recovered HumanPlayer layout (src/recovered_types.h):
 *   +0xD00 input bits, +0xD04 previous state, +0xD08 state id,
 *   +0xD0C run handler, +0xD58 weaponAnim, +0xD5C weaponAnimReq,
 *   +0xD60 actionFrames, +0xD64 actionFrame.
 *
 * Human_SetWeaponState mirrors the transition the HumanPlayer_Weapon* handlers
 * perform: previous <- state, state <- new state, run <- states[new state].
 */
#include "igi.h"
#include "human_weapon_state.h"

#include <stddef.h>
#include <stdint.h>

extern uint32_t g_guest_mem_size;

#define HUMAN_WEAPON_NULL_GUARD 0x00010000u
/* The weapon state handler table at 0x00538678 has 13 entries (states 0..12). */
#define HUMAN_WEAPON_STATE_COUNT 13

typedef struct GuestHumanWeaponMachine {
    uint8_t prefix[0xCF8];
    uint32_t update;              /* 0xCF8 */
    uint32_t states;              /* 0xCFC */
    uint32_t input;               /* 0xD00 */
    int32_t previous;             /* 0xD04 */
    int32_t state;                /* 0xD08 */
    uint32_t run;                 /* 0xD0C */
    int32_t combo_count;          /* 0xD10 */
    int32_t combo;                /* 0xD14 */
    uint32_t combos;              /* 0xD18 */
    uint8_t combo_progress[0x28]; /* 0xD1C */
    uint8_t weapon_lock;          /* 0xD44 */
    uint8_t unkD45;
    uint8_t unkD46[2];
    int32_t cycle_index;          /* 0xD48 */
    int32_t next_weapon;          /* 0xD4C */
    int32_t weapon_category;      /* 0xD50 */
    int32_t weapon_cycle;         /* 0xD54 */
    int32_t anim_frame;           /* 0xD58 */
    int32_t anim_request;         /* 0xD5C */
    int32_t timer_frames;         /* 0xD60 */
    int32_t timer_frame;          /* 0xD64 */
} GuestHumanWeaponMachine;

_Static_assert(offsetof(GuestHumanWeaponMachine, update) == 0xCF8, "weapon SM update");
_Static_assert(offsetof(GuestHumanWeaponMachine, states) == 0xCFC, "weapon SM states");
_Static_assert(offsetof(GuestHumanWeaponMachine, input) == 0xD00, "weapon SM input");
_Static_assert(offsetof(GuestHumanWeaponMachine, previous) == 0xD04, "weapon SM previous");
_Static_assert(offsetof(GuestHumanWeaponMachine, state) == 0xD08, "weapon SM state");
_Static_assert(offsetof(GuestHumanWeaponMachine, run) == 0xD0C, "weapon SM run");
_Static_assert(offsetof(GuestHumanWeaponMachine, anim_frame) == 0xD58, "weapon anim frame");
_Static_assert(offsetof(GuestHumanWeaponMachine, anim_request) == 0xD5C, "weapon anim request");
_Static_assert(offsetof(GuestHumanWeaponMachine, timer_frames) == 0xD60, "weapon timer total");
_Static_assert(offsetof(GuestHumanWeaponMachine, timer_frame) == 0xD64, "weapon timer frame");

static int human_weapon_machine(const HumanPlayer *humanPlayer, GuestHumanWeaponMachine **out)
{
    uint32_t address = igi_guest_addr((const void *)humanPlayer);
    if (!g_mem || address < HUMAN_WEAPON_NULL_GUARD || address > g_guest_mem_size ||
        sizeof(GuestHumanWeaponMachine) > g_guest_mem_size - address)
        return 0;
    *out = (GuestHumanWeaponMachine *)igi_ptr((uintptr_t)address);
    return 1;
}

static int human_weapon_read_u32(uint32_t address, uint32_t *out)
{
    if (!g_mem || address < HUMAN_WEAPON_NULL_GUARD || address > g_guest_mem_size ||
        4u > g_guest_mem_size - address)
        return 0;
    *out = *(const uint32_t *)igi_ptr((uintptr_t)address);
    return 1;
}

int Human_GetWeaponState(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return -1;
    return machine->state;
}

int Human_SetWeaponState(HumanPlayer *humanPlayer, int state)
{
    GuestHumanWeaponMachine *machine;
    if (state < 0 || state >= HUMAN_WEAPON_STATE_COUNT)
        return 0;
    if (!human_weapon_machine(humanPlayer, &machine))
        return 0;
    uint32_t handler = 0u;
    if (!human_weapon_read_u32(machine->states + (uint32_t)state * 4u, &handler) || handler == 0u)
        return 0;
    machine->previous = machine->state;
    machine->state = state;
    machine->run = handler;
    return 1;
}

uint32_t Human_GetWeaponInput(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return 0u;
    return machine->input;
}

int Human_SetWeaponInput(HumanPlayer *humanPlayer, uint32_t input)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return 0;
    machine->input = input;
    return 1;
}

int Human_GetWeaponTimer(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return -1;
    return machine->timer_frames;
}

int Human_SetWeaponTimer(HumanPlayer *humanPlayer, int frames)
{
    GuestHumanWeaponMachine *machine;
    if (frames < 0 || !human_weapon_machine(humanPlayer, &machine))
        return 0;
    machine->timer_frames = frames;
    return 1;
}

int Human_GetWeaponTimerFrame(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return -1;
    return machine->timer_frame;
}

int Human_SetWeaponTimerFrame(HumanPlayer *humanPlayer, int frame)
{
    GuestHumanWeaponMachine *machine;
    if (frame < 0 || !human_weapon_machine(humanPlayer, &machine))
        return 0;
    machine->timer_frame = frame;
    return 1;
}

int Human_GetWeaponAnimFrame(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return -1;
    return machine->anim_frame;
}

int Human_SetWeaponAnimFrame(HumanPlayer *humanPlayer, int frame)
{
    GuestHumanWeaponMachine *machine;
    if (frame < 0 || !human_weapon_machine(humanPlayer, &machine))
        return 0;
    machine->anim_frame = frame;
    return 1;
}

int Human_GetWeaponAnimRequest(const HumanPlayer *humanPlayer)
{
    GuestHumanWeaponMachine *machine;
    if (!human_weapon_machine(humanPlayer, &machine))
        return -1;
    return machine->anim_request;
}

int Human_SetWeaponAnimRequest(HumanPlayer *humanPlayer, int request)
{
    GuestHumanWeaponMachine *machine;
    if (request < 0 || !human_weapon_machine(humanPlayer, &machine))
        return 0;
    machine->anim_request = request;
    return 1;
}
