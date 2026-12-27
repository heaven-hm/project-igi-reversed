/* Debug support of the hand-decompiled game functions (desktop only).
 *
 * IGI_NATIVE_DUMP=FN:PREFIX[:EVERY[:COUNT[:SKIP]]] writes the guest registers,
 * the x87 state and every non-zero page of guest memory at the entry of the
 * native function FN (hex guest address) to PREFIX_N.bin, for every EVERY-th call
 * (default 200) after the first SKIP ones, up to COUNT files (default 4). With
 * IGI_NATIVE_DUMP_MIN_US=T a state is kept only when that call took at least T
 * microseconds (e.g. objects that are drawn rather than culled). IGI_TERRAIN_DUMP=PREFIX[:...] is
 * the same for the terrain renderer (0x512C30). tools/recomp/nativebench.py
 * (and terrainbench.py for the terrain) replays such a file through the
 * recompiled and the native code and compares the results.
 *
 * IGI_NATIVE_CHECK=N[:FN[:EVERY]] runs N calls (every EVERY-th, default 1) of
 * the native function FN (default: every native function) both natively and
 * with the recompiled code from the same state, and logs the differences:
 * guest memory below CHECK_TOP (the dead stack below esp included: guest code
 * reads uninitialised locals), eax, ecx, edx, esp, the
 * callee-saved registers and the x87 stack top and live registers. The
 * recompiled result is kept.
 *
 * File: "IGTD", version 2, fn, esp, fcw, ftop, fsw, r[8], st[8] (doubles), then
 * {address, length, bytes} records of 4 KiB pages, ended by a zero record, then
 * {thunk address, length, name} records of the host thunks, ended by a zero word.
 * Version 1 (terrain only): "IGTD", 1, esp, eax, ecx, fcw, r[8], pages. */
#include "native.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static char prefix[900];
static uint32_t dump_fn;
static unsigned every = 200, count = 4, skip, calls, written;
static double min_us;

/* IGI_LIVE_TRACE=PREFIX[:MAX_TOTAL[:PER_FN[:STRIDE[:AFTER_MS]]]] records the entry
 * state of sampled active native calls during a real, scripted live run. The
 * recorded files use the IGTD format below; tools/live_state_trace.py turns them
 * into the compact committed corpus that the offline Unicorn differential
 * replays without launching the game. Each sample runs the native once inside
 * the hook so the live C11 result is recorded beside the state; the adapter is
 * told the call already ran. */
static char live_prefix[900];
static char live_meta_path[1000];
static char live_only[1024];
static unsigned live_max_total = 80, live_per_fn = 2, live_stride = 2000, live_after_ms = 10000;
static unsigned live_written;
static int live_enabled, live_busy;
static uint32_t *live_calls, *live_kept;
static double live_started_ms;
static FILE *live_meta;

/* IGI_NATIVE_CHECK: run the native and the recompiled version from the same
 * guest state and log the differences. The recompiled result is kept. Initial
 * rollback top; see grow_snapshot for why it may grow. */
#define CHECK_TOP 0x10000000u

static uint32_t check_fn, check_every = 1, check_calls;
static unsigned check_left;
static int checking;
static uint8_t *snap, *res_native;
static uint32_t snap_top;
static uint8_t heap_snap[MEM_STATE_SIZE];

static void wr(FILE *f, uint32_t v)
{
    fwrite(&v, 4, 1, f);
}

/* Writes the state (guest memory at mem, registers of c with esp, ecx, eax). */
static void write_capture_named(const char *base, unsigned serial, uint32_t fn, const uint8_t *mem,
                                const Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s_%u.bin", base, serial);
    FILE *f = fopen(path, "wb");
    if (!f) {
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "capture: cannot write %s", path);
        return;
    }
    uint32_t r[8];
    memcpy(r, c->r, sizeof(r));
    r[0] = eax;
    r[1] = ecx;
    r[4] = esp;
    wr(f, 0x44544749u);   /* "IGTD" */
    wr(f, 2);
    wr(f, fn);
    wr(f, esp);
    wr(f, c->fcw);
    wr(f, c->ftop);
    wr(f, c->fsw);
    for (int i = 0; i < 8; i++)
        wr(f, r[i]);
    fwrite(c->st, 8, 8, f);
    static const uint8_t zero[4096];
    uint32_t pages = 0;
    for (uint32_t a = GUEST_NULL_GUARD; a < g_guest_mem_size && a >= GUEST_NULL_GUARD; a += 4096u) {
        if (memcmp(mem + a, zero, 4096) == 0)
            continue;
        wr(f, a);
        wr(f, 4096);
        fwrite(mem + a, 4096, 1, f);
        pages++;
    }
    wr(f, 0);
    wr(f, 0);
    /* Host thunk names (the replay needs their argument sizes). */
    for (uint32_t t = THUNK_BASE; t < THUNK_BASE + THUNK_MAX * THUNK_STRIDE; t += THUNK_STRIDE) {
        const char *name = thunk_name(t);
        if (strcmp(name, "?") == 0)
            break;
        uint32_t len = (uint32_t)strlen(name);
        wr(f, t);
        wr(f, len);
        fwrite(name, 1, len, f);
    }
    wr(f, 0);
    fclose(f);
    rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "capture: %s (%08X call %u, %u pages, esp %08X)", path, fn, calls, pages, esp);
}

static void write_capture(uint32_t fn, const uint8_t *mem, const Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax)
{
    write_capture_named(prefix, written++, fn, mem, c, esp, ecx, eax);
}

static double now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec * 1e-3;
}

/* Compact live capture: the IGTD header plus only the pages a replay can need
 * -- the image's static data window, the call's stack window and a window
 * around each pointer argument. A full-memory capture at gameplay is ~64 MiB
 * per call and would make the committed corpus and the capture run unusable;
 * the offline builder discovers any missing page from the oracle's stray-read
 * diagnostic and drops cases whose state is genuinely incomplete. */
static uint8_t live_page_seen[1u << 18];   /* 1 GiB / 4 KiB pages */

static uint32_t live_emit_page(FILE *f, uint32_t address, uint32_t *page_count)
{
    address &= ~4095u;
    if (address < GUEST_NULL_GUARD || address + 4096u > g_guest_mem_size)
        return 0;
    uint32_t slot = address >> 12;
    if (live_page_seen[slot])
        return 0;
    live_page_seen[slot] = 1;
    wr(f, address);
    wr(f, 4096);
    fwrite(g_mem + address, 4096, 1, f);
    (*page_count)++;
    return 1;
}

static void write_live_capture(const char *base, unsigned serial, uint32_t fn, const Ctx *c,
                               uint32_t esp, uint32_t ecx, uint32_t eax, const SrcFuncMeta *meta)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s_%u.bin", base, serial);
    FILE *f = fopen(path, "wb");
    if (!f) {
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "live-trace: cannot write %s", path);
        return;
    }
    uint32_t r[8];
    memcpy(r, c->r, sizeof(r));
    r[0] = eax;
    r[1] = ecx;
    r[4] = esp;
    wr(f, 0x44544749u);
    wr(f, 2);
    wr(f, fn);
    wr(f, esp);
    wr(f, c->fcw);
    wr(f, c->ftop);
    wr(f, c->fsw);
    for (int index = 0; index < 8; index++)
        wr(f, r[index]);
    fwrite(c->st, 8, 8, f);
    memset(live_page_seen, 0, sizeof(live_page_seen));
    static const uint8_t zero[4096];
    uint32_t pages = 0;
    for (uint32_t address = 0x00530000u; address < 0x00C40000u; address += 4096u) {
        if (address + 4096u > g_guest_mem_size)
            break;
        if (memcmp(g_mem + address, zero, 4096) != 0)
            live_emit_page(f, address, &pages);
    }
    uint32_t stack_lo = (esp - 0x400u) & ~4095u;
    for (uint32_t address = stack_lo; address <= (esp + 0x400u); address += 4096u)
        live_emit_page(f, address, &pages);
    for (uint32_t index = 0; meta && index < meta->nargs && index < 8u; index++) {
        uint32_t argument = RD32(esp + 4u + 4u * index);
        int is_pointer = ((meta->arg_is_ptr >> index) & 1u) != 0u;
        if (!is_pointer && !(argument >= 0x02000000u && argument < 0x40000000u))
            continue;
        if (argument < GUEST_NULL_GUARD || argument + 4096u > g_guest_mem_size)
            continue;
        uint32_t page = argument & ~4095u;
        live_emit_page(f, page, &pages);
        live_emit_page(f, page + 4096u, &pages);
    }
    wr(f, 0);
    wr(f, 0);
    for (uint32_t thunk = THUNK_BASE; thunk < THUNK_BASE + THUNK_MAX * THUNK_STRIDE; thunk += THUNK_STRIDE) {
        const char *name = thunk_name(thunk);
        if (strcmp(name, "?") == 0)
            break;
        uint32_t length = (uint32_t)strlen(name);
        wr(f, thunk);
        wr(f, length);
        fwrite(name, 1, length, f);
    }
    wr(f, 0);
    fclose(f);
    rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "live-trace: %s (%08X %s, %u pages, esp %08X)",
               path, fn, meta && meta->name ? meta->name : "?", pages, esp);
}

static int live_name_allowed(const char *name)
{
    if (!live_only[0] || !name)
        return 1;
    const char *cursor = live_only;
    size_t length = strlen(name);
    while (*cursor) {
        const char *comma = strchr(cursor, ',');
        size_t token_length = comma ? (size_t)(comma - cursor) : strlen(cursor);
        if (token_length == length && strncmp(cursor, name, length) == 0)
            return 1;
        if (!comma)
            break;
        cursor = comma + 1;
    }
    return 0;
}

/* Runs the sampled native here after dumping its entry state, so a single live
 * pass records both the real gameplay state and the C11 result observed on it.
 * Returns -1 to let the adapter run the call itself. */
static int live_hook(uint32_t fn, Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    if (!live_enabled || live_busy || live_written >= live_max_total)
        return -1;
    if (rt_config_exec_mode() == RT_EXEC_ORIGINAL || !g_igi_src_native)
        return -1;
    if (now_us() * 1e-3 - live_started_ms < (double)live_after_ms)
        return -1;
    const SrcFuncMeta *meta = src_active_lookup(fn);
    if (!meta || meta->nargs > 8u || !live_name_allowed(meta->name))
        return -1;
    if (!live_calls) {
        live_calls = calloc(g_src_active_meta_count ? g_src_active_meta_count : 1u, sizeof(uint32_t));
        live_kept = calloc(g_src_active_meta_count ? g_src_active_meta_count : 1u, sizeof(uint32_t));
        if (!live_calls || !live_kept)
            return -1;
    }
    uint32_t idx = (uint32_t)(meta - g_src_active_meta);
    uint32_t seen = ++live_calls[idx];
    if (live_kept[idx] >= live_per_fn)
        return -1;
    if (seen != 1u && (seen - 1u) % live_stride != 0u)
        return -1;
    unsigned serial = live_written++;
    live_kept[idx]++;
    write_live_capture(live_prefix, serial, fn, c, esp, ecx, eax, meta);
    live_busy = 1;
    uint64_t result = rt_call_indirect(c, fn, esp, ecx, eax);
    live_busy = 0;
    if (live_meta) {
        fprintf(live_meta, "%u\t%08X\t%s\t%08X\t%08X\n", serial, fn, meta->name,
                (uint32_t)result, (uint32_t)(result >> 32));
        fflush(live_meta);
    }
    *ret = result;
    return 1;
}

/* Returns -1 (continue) or 1 when the call ran here (IGI_NATIVE_DUMP_MIN_US: the
 * state is kept only when the call took that long). */
static int capture(uint32_t fn, Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    if (fn != dump_fn || written >= count || calls++ < skip || (calls - skip) % every != 0)
        return -1;
    if (!min_us) {
        write_capture(fn, g_mem, c, esp, ecx, eax);
        return -1;
    }
    static uint8_t *dump_snap;
    if (!dump_snap && !(dump_snap = malloc(g_guest_mem_size)))
        return -1;
    memcpy(dump_snap + GUEST_NULL_GUARD, g_mem + GUEST_NULL_GUARD, g_guest_mem_size - GUEST_NULL_GUARD);
    Ctx c0 = *c;
    checking = 1;
    double t0 = now_us();
    *ret = rt_call_indirect(c, fn, esp, ecx, eax);
    double t = now_us() - t0;
    checking = 0;
    if (t >= min_us)
        write_capture(fn, dump_snap, &c0, esp, ecx, eax);
    return 1;
}

/* Make the rollback region cover every heap block the guest arena has produced.
 *
 * The comparison rolls the guest back by copying [GUEST_NULL_GUARD, snap_top) out
 * of a snapshot and restoring the allocator's host-side state. The arena itself
 * runs to mem_heap_limit() (1 GiB), so a fixed 256 MB top silently left every
 * block above it un-restored: the native's allocations stayed live, the recompiled
 * run then walked a heap whose bookkeeping and contents disagreed, and the damage
 * surfaced later as a retail allocation failure at teardown. Growing the region to
 * the arena's high-water mark keeps the rollback complete however much the game
 * allocates, and the region is only ever as large as the game actually reached. */
static int grow_snapshot(uint32_t top)
{
    if (top <= snap_top)
        return 1;
    uint8_t *s = realloc(snap, top);
    if (!s)
        return 0;
    snap = s;
    uint8_t *r = realloc(res_native, top);
    if (!r)
        return 0;
    res_native = r;
    memset(snap + snap_top, 0, top - snap_top);
    memset(res_native + snap_top, 0, top - snap_top);
    rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO,
               "check: rollback region %08X -> %08X (guest heap high-water %08X)", snap_top, top,
               heap_high_water_mark());
    snap_top = top;
    return 1;
}

/* Initial rollback top. IGI_NATIVE_CHECK_TOP exists so a test can start below the
 * heap's high-water mark and observe grow_snapshot take a real allocation in; in
 * normal use the region only ever grows to what the game actually allocated. */
static uint32_t initial_top(void)
{
    const char *env = getenv("IGI_NATIVE_CHECK_TOP");
    if (env && *env) {
        char *end = NULL;
        unsigned long v = strtoul(env, &end, 0);
        if (end != env && end && *end == '\0' && v > GUEST_NULL_GUARD && v <= 0x40000000ul)
            return (uint32_t)v;
    }
    return CHECK_TOP;
}

static int check(uint32_t fn, Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    if (!snap_top)
        snap_top = initial_top();
    uint32_t need = heap_high_water_mark() + 0x10000u;
    if (need > snap_top && !grow_snapshot(need)) {
        check_left = 0;
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO,
                   "check: cannot grow the rollback region to %08X, so no further call is compared",
                   need);
        return -1;
    }
    if (!snap) {
        snap = malloc(snap_top);
        res_native = malloc(snap_top);
        if (!snap || !res_native) {
            check_left = 0;
            return -1;
        }
    }
    check_left--;
    Ctx c0 = *c;
    memcpy(snap + GUEST_NULL_GUARD, g_mem + GUEST_NULL_GUARD, snap_top - GUEST_NULL_GUARD);
    mem_state_save(heap_snap);
    checking = 1;
    uint32_t saved_decline = g_native_decline;
    g_native_decline = 0;
    uint64_t rn = rt_call_indirect(c, fn, esp, ecx, eax);
    Ctx cn = *c;
    /* The native may have grown the arena while it ran; take its blocks in too. */
    if (heap_high_water_mark() + 0x10000u > snap_top)
        grow_snapshot(heap_high_water_mark() + 0x10000u);
    uint32_t ntop = snap_top;
    memcpy(res_native + GUEST_NULL_GUARD, g_mem + GUEST_NULL_GUARD, ntop - GUEST_NULL_GUARD);
    memcpy(g_mem + GUEST_NULL_GUARD, snap + GUEST_NULL_GUARD, ntop - GUEST_NULL_GUARD);
    mem_state_restore(heap_snap);
    *c = c0;
    g_native_decline = fn;
    g_native_allow_guest_ref = 1;
    uint64_t rr = rt_call_indirect(c, fn, esp, ecx, eax);
    g_native_allow_guest_ref = 0;
    g_native_decline = saved_decline;
    checking = 0;

    unsigned n = 0;
    uint32_t rmask = src_ret_mask_for(fn);
    /* Native and src/ C11 functions use the host C stack for their own locals,
     * so skip the dead guest stack region [GUEST_STACK_BASE .. esp). */
    for (uint32_t a = GUEST_NULL_GUARD; a < ntop; a += 4u) {
        if (a == GUEST_STACK_BASE && esp > GUEST_STACK_BASE && esp <= GUEST_STACK_BASE + GUEST_STACK_SIZE) {
            a = (esp & ~3u);
            if (a >= ntop)
                break;
        }
        if (memcmp(res_native + a, g_mem + a, 4) != 0 && n++ < 24)
            rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: mem %08X native %08X recompiled %08X", fn, a, *(uint32_t *)(res_native + a), RD32(a));
    }
    static const int regs[] = { 3, 5, 6, 7 };   /* callee-saved: ebx, ebp, esi, edi */
    for (unsigned i = 0; i < sizeof(regs) / sizeof(regs[0]); i++)
        if (cn.r[regs[i]] != c->r[regs[i]] && n++ < 48)
            rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: r%d native %08X recompiled %08X", fn, regs[i], cn.r[regs[i]], c->r[regs[i]]);
    if ((rn >> 32) != (rr >> 32) && n++ < 48)
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: esp native %08X recompiled %08X", fn, (uint32_t)(rn >> 32), (uint32_t)(rr >> 32));
    if ((((uint32_t)rn ^ (uint32_t)rr) & rmask) != 0u && n++ < 48)
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: eax(mask %08X) native %08X recompiled %08X", fn, rmask, (uint32_t)rn, (uint32_t)rr);
    if (cn.ftop != c->ftop && n++ < 48)
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: x87 top native %u recompiled %u", fn, cn.ftop, c->ftop);
    /* Registers live at the entry (the function leaves them alone). */
    for (uint32_t k = c0.ftop; k != 0 && k < 8u && cn.ftop == c->ftop; k++)
        if (memcmp(&cn.st[k], &c->st[k], 8) != 0 && n++ < 48)
            rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: st phys %u differs", fn, k);
    rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check %08X: call %u %s (%u differences, eax %08X/%08X)", fn, check_calls, n ? "DIFFERENT" : "identical",
           n, (uint32_t)rn, (uint32_t)rr);
    if (n)
        src_stats_record_mismatch(fn);
    *ret = rr;
    return 1;
}

static int hook(uint32_t fn, Ctx *c, uint32_t esp, uint32_t ecx, uint32_t eax, uint64_t *ret)
{
    if (checking)
        return -1;
    if (prefix[0] && capture(fn, c, esp, ecx, eax, ret) >= 0)
        return 1;
    if (check_left && (!check_fn || fn == check_fn) && check_calls++ % check_every == check_every - 1)
        return check(fn, c, esp, ecx, eax, ret);
    return -1;
}

void capture_init(void)
{
    const char *live = getenv("IGI_LIVE_TRACE");
    if (live && *live) {
        snprintf(live_prefix, sizeof(live_prefix), "%s", live);
        char *lp = strchr(live_prefix, ':');
        if (lp) {
            *lp++ = 0;
            live_max_total = (unsigned)strtoul(lp, &lp, 10);
            if (*lp == ':') {
                live_per_fn = (unsigned)strtoul(lp + 1, &lp, 10);
                if (*lp == ':') {
                    live_stride = (unsigned)strtoul(lp + 1, &lp, 10);
                    if (*lp == ':')
                        live_after_ms = (unsigned)strtoul(lp + 1, NULL, 10);
                }
            }
        }
        if (!live_max_total)
            live_max_total = 1;
        if (!live_per_fn)
            live_per_fn = 1;
        if (!live_stride)
            live_stride = 1;
        const char *only = getenv("IGI_LIVE_TRACE_ONLY");
        if (only && *only)
            snprintf(live_only, sizeof(live_only), "%s", only);
        snprintf(live_meta_path, sizeof(live_meta_path), "%s.meta", live_prefix);
        live_meta = fopen(live_meta_path, "w");
        live_started_ms = now_us() * 1e-3;
        live_enabled = 1;
        g_native_hook = live_hook;
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO,
                   "live-trace: sampling up to %u entry states (%u per function, stride %u, after %u ms) into %s_N.bin",
                   live_max_total, live_per_fn, live_stride, live_after_ms, live_prefix);
    }
    const char *k = getenv("IGI_NATIVE_CHECK");
    if (k && atoi(k) > 0) {
        char *p;
        check_left = (unsigned)strtoul(k, &p, 10);
        if (*p == ':') {
            check_fn = (uint32_t)strtoul(p + 1, &p, 16);
            if (*p == ':')
                check_every = (uint32_t)strtoul(p + 1, NULL, 10);
        }
        if (!check_every)
            check_every = 1;
        g_native_hook = hook;
        /* Only the bit-exact terrain renderer matches the recompiled code. */
        g_terrain_exact = 1;
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check: comparing native and recompiled code for %u calls of %08X, every %u", check_left, check_fn,
               check_every);
        rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "check: terrain renderer set to bit-exact");
    }
    const char *e = getenv("IGI_NATIVE_DUMP");
    if (e && *e) {
        char *p;
        dump_fn = (uint32_t)strtoul(e, &p, 16);
        if (*p != ':')
            return;
        e = p + 1;
    } else {
        e = getenv("IGI_TERRAIN_DUMP");
        dump_fn = 0x00512C30u;
    }
    if (!e || !*e)
        return;
    snprintf(prefix, sizeof(prefix), "%s", e);
    char *p = strchr(prefix, ':');
    if (p) {
        *p++ = 0;
        every = (unsigned)strtoul(p, &p, 10);
        if (*p == ':') {
            count = (unsigned)strtoul(p + 1, &p, 10);
            if (*p == ':')
                skip = (unsigned)strtoul(p + 1, NULL, 10);
        }
    }
    if (!every)
        every = 1;
    const char *m = getenv("IGI_NATIVE_DUMP_MIN_US");
    if (m)
        min_us = atof(m);
    g_native_hook = hook;
    rt_log_cat(RT_CAT_NATIVE, RT_LOG_INFO, "capture: calls of %08X to %s_N.bin, every %u after %u, up to %u", dump_fn, prefix, every, skip, count);
}
