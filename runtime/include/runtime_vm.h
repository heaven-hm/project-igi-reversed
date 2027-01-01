/*
 * project-igi-reversed — Game Runtime CLI host (igi1vm).
 *
 * The Game Runtime is the runtime with its own job: a window, the display and
 * the game's own renderer, and one asset (a model, a sound, a material, a
 * status message).  It starts from the command line (`igi1vm --runtime <name>`)
 * and from the GUI's Runtime pane later, both through the same entry.
 *
 * The section named on the command line is read from igi1vm.ini, one block per
 * runtime:
 *
 *     [model]                ; igi1vm --runtime model
 *     kind   = model         ; what the runtime shows
 *     asset  = human         ; the asset's name
 *     capture = out.png      ; frame to save (--capture overrides)
 *     width  = 1280          ; viewport size (0 = the ini's [runtime] default)
 *     height = 960
 *     seconds = 0            ; run time (0 = until closed)
 *
 * The ini is a second file beside igi-mods.ini on purpose: igi-mods.ini is the
 * mods build's switches, igi1vm.ini is which runtime the CLI host opens.
 */
#ifndef RUNTIME_VM_H
#define RUNTIME_VM_H

#define RT_VM_NAME_MAX 64
#define RT_VM_KIND_MAX 32
#define RT_VM_ASSET_MAX 256
#define RT_VM_CAPTURE_MAX 512

/* One [<name>] block of igi1vm.ini. */
typedef struct RtVmSection {
    char name[RT_VM_NAME_MAX];
    char kind[RT_VM_KIND_MAX];       /* model | sound | material | status */
    char asset[RT_VM_ASSET_MAX];
    char capture[RT_VM_CAPTURE_MAX]; /* "" = no capture */
    int width;
    int height;
    int frames;                      /* frames to draw (0 = until closed) */
    int seconds;
} RtVmSection;

/* Read <game_dir>/igi1vm.ini and resolve `section_name` (NULL or "" picks the
 * [runtime] block's `active` key).  Returns 0 on success, -1 with the message
 * in rt_vm_error(). */
int rt_vm_load(const char *game_dir, const char *section_name);

/* The resolved section, or NULL when the host was not started with --runtime. */
const RtVmSection *rt_vm_section(void);

/* 1 when igi1vm was started with a runtime section. */
int rt_vm_active(void);

/* --capture <path>: override the section's own capture path. */
void rt_vm_set_capture(const char *path);

/* Why the last rt_vm_load failed ("" when it succeeded). */
const char *rt_vm_error(void);

#endif
