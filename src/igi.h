/*
 * Project I.G.I. (2000) - shared declarations for the reconstruction.
 *
 * The retail executable is 32-bit x86 Windows code built by MSVC 6. Ghidra
 * prints its own placeholder types; the aliases below give them fixed-width
 * C11 names, and the helpers replace Ghidra's byte-manipulation pseudocode
 * with ordinary calls that can be read and checked.
 *
 * Compiles on any host: the Windows boundary lives in win32.h, the data
 * symbols the code names live in globals.h, and platform/ supplies the
 * imported functions at link time.
 */
#ifndef IGI_H
#define IGI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "win32.h"
#include "recovered_types.h"

/* Engine fixed-point scale for world positions: DefineHumanPlayerGeneral and
 * Debug_printf store/print positions in 1/4096 world units. */
#define IGI_WORLD_METRES 4096.0
/* DefineHumanPlayerGeneral @ 0x00410070 stores human jump and forward
 * parameters as arg * 4.096e6 * 9.259259e-6 (4096.0 / 108.0). */
#define IGI_JUMP_UNIT (4.096e6 * 9.259259e-6)

/* Address of an indirect call target in the retail image. */
typedef uint32_t (*CodePointer)();

/* Base pointer of the 4 GiB-aligned 32-bit guest memory space (runtime/src/cpu.c). */
extern uint8_t *g_mem;

/* Guest-visible scratch memory for recovered call temporaries (runtime/src/memory.c). */
uint32_t scratch_alloc(uint32_t size, uint32_t align);

/* Current bump pointer of the guest scratch area (runtime/src/memory.c). */
uint32_t scratch_top_address(void);

/* Resolve a 32-bit guest address (or an already-resolved host pointer) to a host pointer. */
static inline void *igi_ptr(uintptr_t value) {
    if (value == 0) {
        return NULL;
    }
    if (value < 0x100000000ULL) {
        return (void *)(g_mem + (uint32_t)value);
    }
    return (void *)value;
}

/* Convert a host pointer inside the 4 GiB-aligned guest space back to a 32-bit guest address. */
static inline uint32_t igi_addr(const void *pointer) {
    if (!pointer) {
        return 0u;
    }
    return (uint32_t)(uintptr_t)pointer;
}

/* Convert a 32-bit guest address to a host pointer. */
static inline void *igi_guest_ptr(uint32_t value) {
    return igi_ptr((uintptr_t)value);
}

/* Convert a host pointer to its 32-bit guest address. */
static inline uint32_t igi_guest_addr(const void *pointer) {
    return (uint32_t)(uintptr_t)pointer;
}

/* ---- calls through a guest address -----------------------------------------
 *
 * A recovered body sometimes has to call a function whose address it knows only
 * as a guest value: a callback stored in a global, a virtual method, the window
 * procedure USER32 invokes. `igi_call_guest` is the one place such a call may be
 * made, because every such call has to say which side executed it:
 *
 *   IGI_CALL_NATIVE    a registered C11 native ran
 *   IGI_CALL_GUEST     the guest implements it and the interpreter ran it
 *   IGI_CALL_REFUSED   nothing ran: the target was null, or strict native mode
 *                      refused a guest target (AGENTS.md section 13)
 *
 * A guest resolution is never reported as native execution. A refused call
 * returns 0 with the reason logged, so a caller never continues with a stale EAX.
 *
 * `tools/abi_model.resolve_guest_call` is the build-time form of the same
 * predicate -- NATIVE when the address has a registered hook, GUEST otherwise --
 * and `igi_call_kind` here is its runtime witness, so both sides answer one
 * question rather than two.
 */
#define IGI_CALL_NATIVE 1u
#define IGI_CALL_GUEST 2u
#define IGI_CALL_REFUSED 3u

static inline uint32_t igi_call_kind(uint32_t guest_address, int native_active) {
    if (guest_address == 0u) {
        return IGI_CALL_REFUSED;
    }
    return native_active ? IGI_CALL_NATIVE : IGI_CALL_GUEST;
}

/* Call `guest_address` with `argument_count` dword arguments; returns its EAX. */
uint32_t igi_call_guest(uint32_t guest_address, uint32_t argument_count,
                        const uint32_t *argument_words);

/* How the most recent igi_call_guest resolved: NATIVE, GUEST or REFUSED. */
uint32_t igi_call_guest_last_kind(void);

/* ---- guest code pointers ----------------------------------------------------
 *
 * A guest code pointer is a recovered function's 32-bit retail address held in a
 * guest slot (a callback field or a handler table). It is not a host function
 * pointer: `CodePointer` is that host-pointer decompiler artifact and never
 * appears in an active C11 body. A body obtains a guest code pointer in exactly
 * two ways -- the retail address of a recovered function by name, or the 32-bit
 * word stored at a guest address -- and calls it only through igi_call_guest()
 * above, which reports whether a registered native or the guest ran it.
 */
typedef uint32_t GuestCodePointer;

/* Retail address of a recovered function; the source bridge checks the literal
 * names a symbol in symbols/symbols.tsv. Returns 0 (and logs) for an unknown name. */
uint32_t igi_guest_function(const char *function_name);

/* Read the 32-bit guest code pointer stored at guest address `slot_address`. */
static inline GuestCodePointer igi_guest_code_pointer(uint32_t slot_address) {
    uint32_t address;
    memcpy(&address, g_mem + slot_address, sizeof address);
    return address;
}

/* Per-entry logging hook called at the start of every active recovered C11 function.
 * The definition lives in runtime/src/main.c and follows [logging] native_methods. */
void rt_native_method_enter(uint32_t addr, const char *name, unsigned arg_count, ...);

#include "globals.h"
#include "typed_globals.h"
#if defined(_WIN32)
/* CRT routines reconstructed from the retail image keep their paths; rename the
 * two that collide with the Windows C library declarations. */
#define _fsopen igi_src_fsopen
#define _output igi_src_output
#endif
#include "natives.h"

/* Read the 8-bit subpiece at byte offset 0..3 of a value. */
static inline uint8_t igi_subpiece8(const void *base, unsigned offset) {
    uint8_t result;
    memcpy(&result, (const uint8_t *)base + offset, sizeof result);
    return result;
}

/* Read the 16-bit subpiece at an even byte offset of a value. */
static inline uint16_t igi_subpiece16(const void *base, unsigned offset) {
    uint16_t result;
    memcpy(&result, (const uint8_t *)base + offset, sizeof result);
    return result;
}

/* Read the 32-bit subpiece at byte offset 0..3 of a value. */
static inline uint32_t igi_subpiece32(const void *base, unsigned offset) {
    uint32_t result;
    memcpy(&result, (const uint8_t *)base + offset, sizeof result);
    return result;
}

/* Read the 64-bit subpiece at byte offset 0..3 of a value. */
static inline uint64_t igi_subpiece64(const void *base, unsigned offset) {
    uint64_t result;
    memcpy(&result, (const uint8_t *)base + offset, sizeof result);
    return result;
}

/* Read the 80-bit x87 value at a byte offset of a wider value. */
static inline long double igi_subpiece80(const void *base, unsigned offset) {
    unsigned char buffer[16] = {0};
    long double result;
    memcpy(buffer, (const uint8_t *)base + offset, 10);
    memcpy(&result, buffer, sizeof result);
    return result;
}

/* Write a 32-bit subpiece at a byte offset of a wider value. */
static inline void igi_store_subpiece8(void *base, unsigned offset, uint8_t value) {
    memcpy((uint8_t *)base + offset, &value, sizeof value);
}

/* Write a 16-bit subpiece at a byte offset of a wider value. */
static inline void igi_store_subpiece16(void *base, unsigned offset, uint16_t value) {
    memcpy((uint8_t *)base + offset, &value, sizeof value);
}

/* Write a 32-bit subpiece at a byte offset of a wider value. */
static inline void igi_store_subpiece32(void *base, unsigned offset, uint32_t value) {
    memcpy((uint8_t *)base + offset, &value, sizeof value);
}

/* Write a 64-bit subpiece at a byte offset of a wider value. */
static inline void igi_store_subpiece64(void *base, unsigned offset, uint64_t value) {
    memcpy((uint8_t *)base + offset, &value, sizeof value);
}

/* Write an 80-bit x87 subpiece at a byte offset of a wider value. */
static inline void igi_store_subpiece80(void *base, unsigned offset, long double value) {
    unsigned char buffer[16] = {0};
    memcpy(buffer, &value, sizeof value < 16 ? sizeof value : 10);
    memcpy((uint8_t *)base + offset, buffer, 10);
}

/* Join two 32-bit halves into the 80-bit x87 value Ghidra prints as CONCAT44. */
static inline long double concatExtended(uint32_t high, uint32_t low) {
    unsigned char buffer[16] = {0};
    long double result;
    memcpy(buffer, &low, 4);
    memcpy(buffer + 4, &high, 4);
    memcpy(&result, buffer, sizeof result);
    return result;
}

/* The decompiler prints `(float)pointer` where the target reinterprets the
 * pointer's value as a floating-point number. */
static inline float igi_pointer_float(const void *pointer) {
    return (float)(uintptr_t)pointer;
}

static inline double igi_pointer_double(const void *pointer) {
    return (double)(uintptr_t)pointer;
}

/* Read a pointer stored in the low 32 bits of a value. */
static inline void *igi_read_pointer32(const void *base, unsigned offset) {
    return (void *)(uintptr_t)igi_subpiece32(base, offset);
}

/* Reinterpret a float's bit pattern. */
static inline uint32_t igi_float_bits(float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* Shift an x87 extended-precision value treated as a 128-bit bit string. */
static inline uint64_t igi_extended_shift(long double value, unsigned shift) {
    unsigned char bytes[16] = {0};
    uint64_t low;
    uint64_t high;
    memcpy(bytes, &value, sizeof value < sizeof bytes ? sizeof value : sizeof bytes);
    memcpy(&low, bytes, sizeof low);
    memcpy(&high, bytes + sizeof low, sizeof high);
    if (shift >= 64) {
        return shift >= 128 ? 0 : high >> (shift - 64);
    }
    if (shift == 0) {
        return low;
    }
    return (low >> shift) | (high << (64 - shift));
}

/* Copy the value of an expression into a byte array. */
static inline void igi_assign_bytes(void *target, size_t targetSize,
                                    const void *source, size_t sourceSize) {
    size_t size = targetSize < sourceSize ? targetSize : sourceSize;
    memcpy(target, source, size);
    if (targetSize > size) {
        memset((uint8_t *)target + size, 0, targetSize - size);
    }
}



/* ---- reversed toolkit cheat gates ------------------------------------------ *
 * runtime/src/toolkit_cheats.c defines these switches and the console's
 * `cheat` command flips them.  A harness that links one recovered body without
 * the runtime sees a weak, absent symbol: the gate reads as off and the body
 * takes the retail path unchanged.
 *
 * MinGW's PE linker cannot bind a weak-undefined call to the runtime's own
 * definition (ld reports IMAGE_REL_AMD64_REL32 against an undefined symbol for
 * every `toolkit_cheat_*` gate), so Windows declares the gates strong: every
 * igi1 link carries runtime/src/toolkit_cheats.c, and the presence checks
 * vanish because the gate is always there. */
#if defined(_WIN32)
#define IGI_GATE_WEAK
#define IGI_GATE_PRESENT(gate) 1
#elif defined(__GNUC__) || defined(__clang__)
#define IGI_GATE_WEAK __attribute__((weak))
#define IGI_GATE_PRESENT(gate) ((gate) != NULL)
#else
#define IGI_GATE_WEAK
#define IGI_GATE_PRESENT(gate) ((gate) != NULL)
#endif
extern int toolkit_cheat_health_enabled(void) IGI_GATE_WEAK;
extern int toolkit_cheat_ammo_enabled(void) IGI_GATE_WEAK;
extern int toolkit_cheat_magz_enabled(void) IGI_GATE_WEAK;
static inline int igi_magz_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_magz_enabled) && toolkit_cheat_magz_enabled();
}
extern int toolkit_cheat_anaconda_enabled(void) IGI_GATE_WEAK;
/* Colt Anaconda ammo-pool fix: 1 when the Anaconda should use the .44 magnum
 * pool instead of the pool its retail weapon record shares with the Desert
 * Eagle. */
static inline int igi_anaconda_ammo_fix(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_anaconda_enabled) &&
           toolkit_cheat_anaconda_enabled();
}
extern int toolkit_cheat_teleport_take(double *x, double *y, double *z) IGI_GATE_WEAK;
/* Weather selection: 0 off (retail path), 1 rain, 2 snow. */
extern int toolkit_cheat_weather_mode(void) IGI_GATE_WEAK;
static inline int igi_weather_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_weather_mode) ? toolkit_cheat_weather_mode() : 0;
}
/* Alarm and security-camera switches: 1 is the retail path (alarms and
 * cameras active).  0 disables the alarm system and parks the security
 * cameras so they stop detecting the player.  With no runtime linked the
 * gates read 1, so the recovered bodies keep their retail behaviour. */
extern int toolkit_cheat_alarm_enabled(void) IGI_GATE_WEAK;
static inline int igi_alarm_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_alarm_enabled) ? toolkit_cheat_alarm_enabled() : 1;
}
extern int toolkit_cheat_scamera_enabled(void) IGI_GATE_WEAK;
static inline int igi_scamera_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_scamera_enabled) ? toolkit_cheat_scamera_enabled() : 1;
}
/* The alarm/camera gates report the state they changed so a live run shows
 * the switch taking effect: the lens target mask before and after it was
 * cleared or restored, and an alarm flag the off switch cleared. */
extern void toolkit_cheat_note_camera_mask(uint32_t lens, uint32_t previous_mask,
                                           uint32_t new_mask) IGI_GATE_WEAK;
static inline void igi_note_camera_mask(uint32_t lens, uint32_t previous_mask,
                                        uint32_t new_mask) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_camera_mask))
        toolkit_cheat_note_camera_mask(lens, previous_mask, new_mask);
}
extern void toolkit_cheat_note_alarm_state(uint32_t control, uint32_t cleared_alarm) IGI_GATE_WEAK;
static inline void igi_note_alarm_state(uint32_t control, uint32_t cleared_alarm) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_alarm_state))
        toolkit_cheat_note_alarm_state(control, cleared_alarm);
}
/* The Camera switch drives the same activation flag the in-game console's
 * timed camera-offline expression drives (SCamera +0x168), so a live run shows
 * the camera leaving the engine's active lens path. */
extern void toolkit_cheat_note_camera_active(uint32_t camera, uint32_t previous_active,
                                             uint32_t new_active) IGI_GATE_WEAK;
static inline void igi_note_camera_active(uint32_t camera, uint32_t previous_active,
                                          uint32_t new_active) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_camera_active))
        toolkit_cheat_note_camera_active(camera, previous_active, new_active);
}
/* Report a live AlarmControl task so the runtime can drive the game's own
 * AlarmControl_Deactivate / AlarmControl_Activate on it. */
extern void toolkit_cheat_note_alarm_control(uint32_t control) IGI_GATE_WEAK;
static inline void igi_note_alarm_control(uint32_t control) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_alarm_control))
        toolkit_cheat_note_alarm_control(control);
}
extern int toolkit_cheat_alarm_expr_hidden(uint32_t varstring) IGI_GATE_WEAK;
static inline int igi_alarm_expr_hidden(uint32_t varstring) {
    return IGI_GATE_PRESENT(toolkit_cheat_alarm_expr_hidden) &&
           toolkit_cheat_alarm_expr_hidden(varstring);
}
/* Report a live AlarmLight task so the alarm switch can force it off. */
extern void toolkit_cheat_note_alarm_light(uint32_t light) IGI_GATE_WEAK;
static inline void igi_note_alarm_light(uint32_t light) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_alarm_light))
        toolkit_cheat_note_alarm_light(light);
}
static inline int igi_health_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_health_enabled) && toolkit_cheat_health_enabled();
}
static inline int igi_ammo_mode(void) {
    return IGI_GATE_PRESENT(toolkit_cheat_ammo_enabled) && toolkit_cheat_ammo_enabled();
}
/* 1 when a teleport target is armed; writes the target in world units. */
static inline int igi_teleport_take(double *x, double *y, double *z) {
    return IGI_GATE_PRESENT(toolkit_cheat_teleport_take) &&
           toolkit_cheat_teleport_take(x, y, z);
}
/* The active native bodies cannot spell a float or double (bridge safety
 * rule), so the position vector's 1/4096 double scaling happens here beside
 * the gate.  The bits are stored as uint64_t by the active body. */
static inline int igi_teleport_take_scaled_bits(uint64_t *x, uint64_t *y, uint64_t *z) {
    double teleport_x, teleport_y, teleport_z;
    if (!(IGI_GATE_PRESENT(toolkit_cheat_teleport_take) &&
          toolkit_cheat_teleport_take(&teleport_x, &teleport_y, &teleport_z)))
        return 0;
    teleport_x *= IGI_WORLD_METRES;
    teleport_y *= IGI_WORLD_METRES;
    teleport_z *= IGI_WORLD_METRES;
    memcpy(x, &teleport_x, sizeof(teleport_x));
    memcpy(y, &teleport_y, sizeof(teleport_y));
    memcpy(z, &teleport_z, sizeof(teleport_z));
    return 1;
}
/* Report a teleport the recovered body applied, so the runtime can log it. */
extern void toolkit_cheat_note_teleport(double x, double y, double z) IGI_GATE_WEAK;
static inline void igi_note_teleport_applied(double x, double y, double z) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_teleport))
        toolkit_cheat_note_teleport(x, y, z);
}
static inline void igi_note_teleport_scaled_bits(uint64_t x, uint64_t y, uint64_t z) {
    double teleport_x, teleport_y, teleport_z;
    memcpy(&teleport_x, &x, sizeof(teleport_x));
    memcpy(&teleport_y, &y, sizeof(teleport_y));
    memcpy(&teleport_z, &z, sizeof(teleport_z));
    igi_note_teleport_applied(teleport_x / IGI_WORLD_METRES, teleport_y / IGI_WORLD_METRES,
                              teleport_z / IGI_WORLD_METRES);
}

/* Weapon grant: 1 when a weapon/ammo grant is armed; writes the id and amount. */
extern int toolkit_cheat_weapon_take(int *weapon_id, int *amount) IGI_GATE_WEAK;
static inline int igi_weapon_take(int *weapon_id, int *amount) {
    return IGI_GATE_PRESENT(toolkit_cheat_weapon_take) &&
           toolkit_cheat_weapon_take(weapon_id, amount);
}
extern void toolkit_cheat_note_weapon(int weapon_id, int amount, int equipped) IGI_GATE_WEAK;
static inline void igi_note_weapon_applied(int weapon_id, int amount, int equipped) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_weapon))
        toolkit_cheat_note_weapon(weapon_id, amount, equipped);
}
/* HumanPlayer_LoadParameters has just run the humanplayer script and filled
 * the HumanPlayer parameter globals; capture their stock values and re-apply
 * any Jump/Speed override the owner set. */
extern void toolkit_cheat_capture_human_parameters(void) IGI_GATE_WEAK;
static inline void igi_note_human_parameters(void) {
    if (IGI_GATE_PRESENT(toolkit_cheat_capture_human_parameters))
        toolkit_cheat_capture_human_parameters();
}
extern int toolkit_cheat_human_parameters_apply(float *speed, float *jump, float *forward) IGI_GATE_WEAK;
static inline void igi_apply_human_parameters(void) {
    float speed, jump, forward;
    if (IGI_GATE_PRESENT(toolkit_cheat_human_parameters_apply) &&
        toolkit_cheat_human_parameters_apply(&speed, &jump, &forward)) {
        _globalData_0056e1e8 = *(uint32_t *)&speed;
        _globalData_0056e1ec = *(uint32_t *)&forward;
        _globalData_0056e1f0 = *(uint32_t *)&jump;
    }
}
/* Status message teardown cleanup: 1 when the toolkit is active and the
 * status screen line for a deleted HUD message must be removed before the
 * message task is freed (the HUD display lifetime can outlast the task's
 * 210-tick send lifetime). A harness without the runtime sees the gate off
 * and keeps the retail path unchanged. */
extern int toolkit_status_message_cleanup(void) IGI_GATE_WEAK;
static inline int igi_status_message_cleanup(void) {
    return IGI_GATE_PRESENT(toolkit_status_message_cleanup) &&
           toolkit_status_message_cleanup();
}
/* Debug overlay Dialogue style: the status screen's own draw path forces the
 * boxed line colour green and anchors the plain white path at the bottom of
 * the screen, so the runtime draws its own white font4 lines at the top-left
 * status anchor from the status message draw loop (StatusMessageScreen_Draw
 * calls GetMessage for each live entry). A harness without the runtime sees
 * the gate absent and keeps the retail path unchanged. */
extern void toolkit_overlay_draw_dialogue(void) IGI_GATE_WEAK;
static inline void igi_overlay_draw_dialogue(void) {
    if (IGI_GATE_PRESENT(toolkit_overlay_draw_dialogue))
        toolkit_overlay_draw_dialogue();
}
extern void toolkit_cheat_note_weapon_ammo(int weapon_id, int loaded, int reserve) IGI_GATE_WEAK;
static inline void igi_note_weapon_ammo(int weapon_id, int loaded, int reserve) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_weapon_ammo))
        toolkit_cheat_note_weapon_ammo(weapon_id, loaded, reserve);
}
extern void toolkit_cheat_note_ammo_state(int loaded, int reserve) IGI_GATE_WEAK;
static inline void igi_note_ammo_state(int loaded, int reserve) {
    if (IGI_GATE_PRESENT(toolkit_cheat_note_ammo_state))
        toolkit_cheat_note_ammo_state(loaded, reserve);
}
/* Slow motion: the tick body scales the elapsed milliseconds through the
 * toolkit's clamp (at least 1 ms so the clock always advances). */
extern uint32_t toolkit_cheat_scale_ms(uint32_t milliseconds) IGI_GATE_WEAK;
static inline uint32_t igi_slow_ms(uint32_t milliseconds) {
    if (!IGI_GATE_PRESENT(toolkit_cheat_scale_ms))
        return milliseconds;
    return toolkit_cheat_scale_ms(milliseconds);
}
/* Exit teardown: free the menu screens and HUD message tasks the toolkit
 * created through the game's own delete natives before the memory allocator
 * reports leftover blocks.  A harness without the runtime sees the gate
 * absent and runs the retail shutdown unchanged. */
extern void toolkit_shutdown(void) IGI_GATE_WEAK;
static inline void igi_toolkit_shutdown(void) {
    if (IGI_GATE_PRESENT(toolkit_shutdown))
        toolkit_shutdown();
}
/* Level teardown: release every guest task the toolkit created for the
 * current level before Level_Clear deletes the level's task subtree, so the
 * toolkit never keeps a pointer into freed task memory (CRASH in Task_Delete
 * -> Task_Unlink -> List_Remove after a level change). */
extern void toolkit_release_level_tasks(void) IGI_GATE_WEAK;
static inline void igi_toolkit_release_level_tasks(void) {
    if (IGI_GATE_PRESENT(toolkit_release_level_tasks))
        toolkit_release_level_tasks();
}
/* Message box shown by App_MessageBox on the host: the runtime owns the UI
 * (capable of blocking once for a fatal error) and returns 1 when it showed
 * the formatted text; a harness without the runtime sees 0 and takes the
 * retail MessageBoxA path unchanged. */
extern int toolkit_message_box_show(const char *text, const char *caption,
                                    uint32_t message_type) IGI_GATE_WEAK;
static inline int igi_message_box_show(const char *text, const char *caption,
                                       uint32_t message_type) {
    return IGI_GATE_PRESENT(toolkit_message_box_show) &&
           toolkit_message_box_show(text, caption, message_type);
}

/* ---- Reversed Mods sandbox ---------------------------------------------------
 *
 * [sandbox] / [modules] in the ini (runtime/src/toolkit_sandbox.c) switch the
 * game's own modules on and off.  A recovered body asks its gate before doing
 * the module's work: with the sandbox off ([sandbox] enabled = false, the
 * default) every gate reads 1 and the body takes the stock path unchanged;
 * with the sandbox on a gate reads its [modules] toggle, so a module that is
 * off returns before its work and the level runs without it.
 *
 * The module ids mirror TOOLKIT_SANDBOX_* in runtime/include/toolkit_sandbox.h;
 * toolkit_sandbox.c static-asserts that the two lists have the same length.
 */
enum {
    IGI_SANDBOX_MODULE_HUMAN = 0,   /* HumanPlayer_Update */
    IGI_SANDBOX_MODULE_WEAPONS,     /* HumanPlayer_UpdateWeaponInput, Gun_RunHandler, Gun_FireHandler,
                                       Gun_ReloadHandler, Weapon_Fire */
    IGI_SANDBOX_MODULE_AMMO,        /* AmmoPickup_Run, AmmoPickup_Update, AmmoList_Find */
    IGI_SANDBOX_MODULE_AI,          /* Soldier_RunHandler, Soldier_Update, HumanAI_Update */
    IGI_SANDBOX_MODULE_VEHICLES,    /* Vehicle_RunHandler, Car_Run, Heli_Run, Plane_Run, Train_Run,
                                       Rotor_Run, Wheel_Run, CarAI_Run */
    IGI_SANDBOX_MODULE_WORLD,       /* SectorObject_Run, MagicObj_RunHandler, Door_RunHandler,
                                       Switch_RunHandler, Cabinet_Run, Fence_Run, Elevator_RunHandler */
    IGI_SANDBOX_MODULE_SCRIPT,      /* LevelScript_Run, Script_Run */
    IGI_SANDBOX_MODULE_CAMERA,      /* HumanCamera_RunHandler, CameraControl_Run, SCamera_Run */
    IGI_SANDBOX_MODULE_HUD,         /* StatusMessageScreen_Run, StatusMessageScreen_Draw */
    IGI_SANDBOX_MODULE_COUNT
};
enum {
    IGI_SANDBOX_SCENE_RENDER = 0,   /* Scene_DrawAll */
    IGI_SANDBOX_SCENE_MODELS,       /* ModelFile_LoadMeshes */
    IGI_SANDBOX_SCENE_INPUT,        /* HumanPlayer_InputHandler */
    IGI_SANDBOX_SCENE_TIME,         /* Timer_GetMs */
    IGI_SANDBOX_SCENE_COUNT
};
extern int toolkit_sandbox_module_enabled(int module_index) IGI_GATE_WEAK;
extern int toolkit_sandbox_scene_enabled(int scene_index) IGI_GATE_WEAK;
/* 1 when the body should do its module's work (sandbox off, or the switch on). */
static inline int igi_sandbox_module(int module_index) {
    return !IGI_GATE_PRESENT(toolkit_sandbox_module_enabled) ||
           toolkit_sandbox_module_enabled(module_index);
}
static inline int igi_sandbox_scene(int scene_index) {
    return !IGI_GATE_PRESENT(toolkit_sandbox_scene_enabled) ||
           toolkit_sandbox_scene_enabled(scene_index);
}
#endif
