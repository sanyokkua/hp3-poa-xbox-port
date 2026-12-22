/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * clock.c -- the step lock for Harry Potter and the Prisoner of Azkaban (engine/src/common/steplock.c), on by default;
 * HPPOA_STEPLOCK=0 turns it off for comparisons. The overrides that call these are in hooks.c.
 *
 * How the game keeps time (static reads, notes R1/R2 and the time-source census; runtime thread table):
 * - One clock tick per loop pass: the task runner 0x115CE0 ticks the game clock 0x1A7450 (this 0x38BA6C) at 0x115CF4
 *   and passes its ms to each task. The tick reads QueryPerformanceCounter 0x195129 (an rdtsc) through the wrapper
 *   0x1A7610 and steps by real time, at least the floor +0x18 (33 ms NTSC), at most 100 ms (excess dropped). A frame
 *   presents once: Swap 0x26A610 with flags 0 or & 3 (the frame end calls Swap(2), then Swap(4)); the device asks for
 *   two vblanks a present ([0x275F4C] = 0x80000002).
 * - The timed services (table 0x3836D8, dispatch 0x147BC0) run against the 100 Hz clock [0x3836C4]; [0x3836C0] is the
 *   100 Hz tick count (movie clock, package streamer, memory card UI, PathFinder music). Both are counted up by the
 *   thread 0x222B10, woken by the XAPI timer callback 0x222B90 (timeSetEvent, re-armed each time). The loading frames
 *   (service 0x217DC0) tick the game clock and present; the level load's polls are services too.
 * - GetTickCount 0x195190: the Tb sound layer's voice and cue deadlines (game thread), the audio worker's pacing.
 *
 * With the lock:
 * - QueryPerformanceCounter from the wrapper (returns 0x1A7629, 0x1A763D) reads the lock's counter, which moves two
 *   NTSC vblanks at each counted present on the game thread (StepLockAddrs swap_frames, present word 0x275F4C): the
 *   ticks step 33/34 ms, as an Xbox that never misses its flip. Every reader through the wrapper (the tick, the
 *   real-ms getter 0x1A7520, render stats, stopwatches) sees that time; D3D's own perf reads keep the host's.
 * - The load tick rule (hppoa_logic.h hppoa_load_tick): a tick with no counted present since the tick before (the
 *   train load spins without presents; a loading frame ticks inside the main pass) gets one frame of its own: two
 *   vblanks, the host sleeping as long. Without it the floor runs the game ahead of the frozen counter and the next
 *   tick reads the 100 ms cap: the train load's 80-150 s clock jump.
 * - The 100 Hz counters follow the lock: their take-over values plus the lock's 100 Hz count, written on the game
 *   thread at every dispatch, both getters (0x147910, 0x147920) and after each lock step. The XAPI timer's callback is
 *   parked (it neither signals the thread nor re-arms; its 8 callback slots are never written, so nothing else runs
 *   there).
 * - A wait loop on the services (the same dispatch site again with no tick or present between: the cutscene wait
 *   0x611F0, the movie frame fetch, archive waits, ...) moves the lock one 100 Hz tick per poll after its first (the
 *   host sleeps as long), so what it waits for comes on the console's time and not after 2 s of real time.
 * - GetTickCount answers the lock's ms (from the host's value at the first such read) for the Tb sound sites on the
 *   game thread (hppoa_tick_count_locked); the audio worker and the XAPI timer keep the host's.
 *
 * Proof tools (steplock.c's, prefix HPPOA_): HPPOA_STEP_LOG=<file>: one line per task-runner tick from each chapter
 * start (0x115390: New Game, a loaded save, a chapter change): the clock (+0 count, +4 game ms, +8 step, +0x14 fixed
 * step, +0x18 floor), TimeFactor [0x3676D8], the active cutscene [0x365EA8+0x8C], every generator (CRT rand of the game
 * thread [ptd+0x14], Park-Miller [0x300E88], Tb's LCG [0x385D74], the twister's count [0x30B200], cursor [0x38B574] and
 * a hash of its 624 words, the particle LCG [0x300E38]), and the active character ([[0x3660C8]+0xE6] through
 * 0x3BDCF0): its address, position +0x4EC/+0x4F0/+0x4F4 as hex and a hash of its first 0xE40 bytes (pointers left
 * out). HPPOA_PAD_RECORD / HPPOA_PAD_REPLAY: pad 1 by its reads since the chapter start's first tick. HPPOA_SEED=<hex>
 * at the chapter start: every generator set from it (hppoa_logic.h hppoa_seed_values); none is seeded from time, so
 * this only removes the draws the menus made before. */
#define RECOMP_GENERATED_CODE 1
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "recomp_funcs.h"
#include "common/steplock.h"
#include "clock.h"
#include "devtools.h"
#include "guest.h"
#include "hppoa_logic.h"

#define CLOCK         0x0038BA6Cu
#define TICKS100      0x003836C0u
#define SVC_CLOCK     0x003836C4u
#define PRESENT_WORD  0x00275F4Cu
#define TIME_FACTOR   0x003676D8u
#define CUTSCENE_MGR  0x00365EA8u
#define CHAR_MANAGER  0x003660C8u
#define HANDLE_TABLE  0x003BDCF0u
#define PARK_MILLER   0x00300E88u
#define TB_LCG        0x00385D74u
#define MT_STATE      0x0038ABB0u
#define MT_COUNT      0x0030B200u
#define MT_CURSOR     0x0038B574u
#define PARTICLE_LCG  0x00300E38u

#define RET_RUNNER_TICK 0x00115CF9u   /* 0x1A7450 from the task runner */
#define OBJ_HASH_BYTES  0xE40u

int  xbox_gil_suspend(void);
void xbox_gil_resume(int depth);

/* ---- the game thread -------------------------------------------------------------------------------------------- */
static pthread_t s_game;
static _Atomic int s_game_set;

void hppoa_game_thread_start(void)
{
    s_game = pthread_self();
    atomic_store(&s_game_set, 1);
}

int hppoa_on_game_thread(void)
{
    return atomic_load(&s_game_set) && pthread_equal(pthread_self(), s_game);
}

/* HPPOA_LOCK_TRACE=1: every load tick and wait-loop poll (site, poll, lock ms, game ms), for finding host-timed waits. */
static int lock_trace(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("HPPOA_LOCK_TRACE");
        on = e && *e == '1';
    }
    return on;
}

/* ---- the 100 Hz counters ---------------------------------------------------------------------------------------- */
static HppoaHz s_hz;

void hppoa_hz_sync(void)
{
    uint32_t v0, v4;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    hppoa_hz_values(&s_hz, MEM32(TICKS100), MEM32(SVC_CLOCK), (uint32_t)sl_lock_ticks(100), &v0, &v4);
    MEM32(TICKS100) = v0;
    MEM32(SVC_CLOCK) = v4;
}

int hppoa_park_timer(void)
{
    static int said;
    if (!sl_lock_on())
        return 0;
    if (!said++)
        fprintf(stderr, "[lock] the XAPI 100 Hz timer is parked: its counters follow the lock on the game thread\n");
    return 1;
}

/* ---- presents and ticks ----------------------------------------------------------------------------------------- */
static unsigned s_swaps;          /* counted presents on the game thread */
static unsigned long s_pass;      /* ticks and counted presents: a wait loop's polls are in one pass */
static HppoaTickRule s_rule;

int hppoa_qpc(uint32_t ret, uint64_t *out)
{
    /* the timer caller is no frame site here (swap_frames): any non-zero value */
    return hppoa_qpc_locked(ret) && sl_lock_qpc(ret, ret, out);
}

void hppoa_swap(uint32_t flags)
{
    static int said;
    if (!hppoa_swap_is_frame(flags))
        return;
    if (!hppoa_on_game_thread()) {
        if (said++ < 5)
            fprintf(stderr, "[lock] a present off the game thread (flags %u): no frame\n", flags);
        sl_lock_swap_untimed();
        return;
    }
    s_swaps++;
    s_pass++;
    sl_lock_swap();
    hppoa_hz_sync();
}

static void sleep_host_vblank(void)
{
    struct timespec d = { 0, 16683333L };   /* one NTSC vblank; sl_lock_wait_read sleeps the other */
    int depth = xbox_gil_suspend();
    nanosleep(&d, NULL);
    xbox_gil_resume(depth);
}

void hppoa_tick_enter(uint32_t ret)
{
    static unsigned long load_ticks;
    (void)ret;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    s_pass++;
    if (hppoa_load_tick(&s_rule, s_swaps)) {
        /* a frame with no present: two vblanks (sl_lock_wait_read moves the present word's interval) and the host
         * takes as long */
        sleep_host_vblank();
        sl_lock_wait_read();
        hppoa_hz_sync();
        if (++load_ticks <= 3 || load_ticks % 1000 == 0 || lock_trace())
            fprintf(stderr, "[lock] load tick %lu (no present since the last tick, game %u ms): one frame\n",
                    load_ticks, MEM32(CLOCK + 4));
    }
}

/* ---- GetTickCount ----------------------------------------------------------------------------------------------- */
uint32_t hppoa_tick_count(uint32_t ret, uint32_t host)
{
    static int based;
    static uint32_t base;
    static int off_thread;
    if (!sl_lock_on() || !hppoa_tick_count_locked(ret))
        return host;
    if (!hppoa_on_game_thread()) {
        if (off_thread++ < 5)
            fprintf(stderr, "[lock] GetTickCount from %06X off the game thread: the host's\n", ret);
        return host;
    }
    if (!based) {
        base = host - (uint32_t)sl_lock_ms();
        based = 1;
    }
    return base + (uint32_t)sl_lock_ms();
}

/* ---- the timed services' wait loops ------------------------------------------------------------------------------ */
void hppoa_dispatch(uint32_t site)
{
    static HppoaSpin spin;
    static unsigned long polls;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    hppoa_hz_sync();
    if (hppoa_spin_poll(&spin, site, s_pass)) {
        sl_lock_advance_to_tick(100, sl_lock_ticks(100) + 1);
        hppoa_hz_sync();
        if (++polls <= 5 || polls % 5000 == 0 || lock_trace())
            fprintf(stderr, "[lock] wait loop at %06X (poll %u): one 100 Hz tick (%lu so far; lock %llu ms, game %u ms)\n",
                    site, spin.n, polls, (unsigned long long)sl_lock_ms(), MEM32(CLOCK + 4));
    }
}

/* ---- step log and seed ------------------------------------------------------------------------------------------ */
static uint32_t s_ptd;              /* the game thread's CRT data block (_getptd 0x140D7F), its rand state at +0x14 */
static int s_seed_pending;
static uint32_t s_seed;

static uint32_t game_ptd(void)
{
    if (!s_ptd && hppoa_on_game_thread())
        s_ptd = hppoa_guest_call(sub_00140D7F, 0x00140D7Fu, 0, NULL, 0);
    return s_ptd;
}

static uint32_t player_object(void)
{
    uint32_t mgr = MEM32(CHAR_MANAGER), h;
    if (!mgr)
        return 0;
    h = MEM16(mgr + 0xE6);
    return h && h < 0x1000u ? MEM32(HANDLE_TABLE + 4u * h) : 0;
}

static void seed_apply(void)
{
    HppoaSeeds v;
    static uint32_t w[624];
    uint32_t ptd = game_ptd(), i;
    hppoa_seed_values(s_seed, &v);
    if (ptd)
        MEM32(ptd + 0x14) = v.crt;
    MEM32(PARK_MILLER) = v.park_miller;
    MEM32(TB_LCG) = v.tb;
    hppoa_mt_fill(v.mt_seed, w);
    for (i = 0; i < 624; i++)
        MEM32(MT_STATE + 4 * i) = w[i];
    MEM32(MT_COUNT) = 0;
    MEM32(PARTICLE_LCG) = v.particle;
    s_seed_pending = 0;
    fprintf(stderr, "[lock] chapter start: the generators seeded from %08x (CRT block %08X)\n", s_seed, ptd);
}

static void hppoa_seed(uint32_t seed)
{
    s_seed = seed;
    s_seed_pending = 1;
    if (hppoa_on_game_thread())
        seed_apply();
}

static void hppoa_step_fields(FILE *log)
{
    uint32_t ptd = game_ptd(), obj = player_object();
    fprintf(log, "c%u g%u s%u f%u fl%u tf%08x cut%08x crt%08x pm%08x tb%08x mt%u,%08x,%08x pt%08x", MEM32(CLOCK),
            MEM32(CLOCK + 4), MEM32(CLOCK + 8), MEM32(CLOCK + 0x14), MEM32(CLOCK + 0x18), MEM32(TIME_FACTOR),
            MEM32(CUTSCENE_MGR + 0x8C), ptd ? MEM32(ptd + 0x14) : 0, MEM32(PARK_MILLER), MEM32(TB_LCG),
            MEM32(MT_COUNT), MEM32(MT_CURSOR),
            hppoa_state_hash(2166136261u, (const uint32_t *)XBOX_PTR(MT_STATE), 624), MEM32(PARTICLE_LCG));
    if (obj >= 0x00010000u && obj < 0x08000000u)
        fprintf(log, " pl%08x %08x,%08x,%08x:%08x", obj, MEM32(obj + 0x4EC), MEM32(obj + 0x4F0), MEM32(obj + 0x4F4),
                hppoa_state_hash(2166136261u, (const uint32_t *)XBOX_PTR(obj), OBJ_HASH_BYTES / 4));
}

const StepLockAddrs game_steplock_addrs = {
    .qpc_tick_ret = HPPOA_QPC_TICK_RET, .qpc_start_ret = HPPOA_QPC_START_RET,
    .present_word = PRESENT_WORD,
    .locked_rate = 30, .swap_frames = 1, .pad_by_poll = 1,
    .step_fields = hppoa_step_fields, .seed = hppoa_seed,
};

void hppoa_chapter_start(void)
{
    sl_race_start();
    sl_race_load();   /* HPPOA_SEED: hppoa_seed */
}

void hppoa_tick_leave(uint32_t ret)
{
    if (ret != RET_RUNNER_TICK)
        return;
    if (s_seed_pending && hppoa_on_game_thread())
        seed_apply();
    sl_world_update(0);
    sl_race_batch(0);
    hppoa_dev_tick();
}

void hppoa_pad_state(uint32_t state)
{
    sl_pad_state(state);
}
