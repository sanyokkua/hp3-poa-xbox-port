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
 *   vblanks, the host sleeping as long, unless wait-loop polls since that tick moved the lock a frame already. Without
 *   it the floor runs the game ahead of the frozen counter and the next tick reads the 100 ms cap: the train load's
 *   80-150 s clock jump.
 * - The 100 Hz counters follow the lock: their take-over values plus the lock's 100 Hz count, written on the game
 *   thread at every dispatch, both getters (0x147910, 0x147920), a service's registration (0x147A60) and after each
 *   lock step; the ticks getter off the game thread (the audio worker's PathFinder music, 0x20B159) answers the lock's
 *   count without writing. The XAPI timer's callback is parked (it neither signals the thread nor re-arms; its 8
 *   callback slots are never written, so nothing else runs there).
 * - A wait loop on the services (the same dispatch site from the same frame again with no tick or present between:
 *   the cutscene wait 0x611F0, the movie frame fetch, ...; hppoa_logic.h hppoa_spin_poll) moves the lock one 100 Hz
 *   tick a round after its first (the host sleeps as long), so what it waits for comes on the console's time and not
 *   after 2 s of real time. The archive request wait (0x14AE6F) never moves it: it waits for a read only.
 * - GetTickCount answers the lock's ms (from the host's value at the first such read) for the Tb sound sites on the
 *   game thread (hppoa_tick_count_locked); the audio worker and the XAPI timer keep the host's.
 *
 * Proof tools (steplock.c's, prefix HPPOA_): HPPOA_STEP_LOG=<file>: one line per task-runner tick from each chapter
 * start (0x115390: New Game, a loaded save, a chapter change): the clock (+0 count, +4 game ms, +8 step, +0x14 fixed
 * step, +0x18 floor), TimeFactor [0x3676D8], the active cutscene [0x365EA8+0x8C], every generator (CRT rand of the game
 * thread [ptd+0x14], Park-Miller [0x300E88], Tb's LCG [0x385D74], the twister's count [0x30B200] and a hash of its 624
 * words, the particle LCG [0x300E38]), and the active character ([[0x3660C8]+0xE6] through
 * 0x3BDCF0) once placed: its position +0x4EC/+0x4F0/+0x4F4 as hex and a hash of +0x4C0..+0x5C0 (pointers left
 * out; the whole object holds tables that follow the heap); counts and pointers relative to the chapter start or as hashes (a replay's menus shape the heap
 * differently). HPPOA_PAD_RECORD / HPPOA_PAD_REPLAY: pad 1 by its reads since the chapter start's first tick. HPPOA_SEED=<hex>
 * at the chapter start: every generator set from it (hppoa_logic.h hppoa_seed_values); none is seeded from time, so
 * this only removes the draws the menus made before. With the seed the load sync is on (HPPOA_SYNC_LOADS, below):
 * what other threads do that the game thread sees (the archive workers' reads and callbacks, the memory card's
 * answers, the Tb audio worker's rounds, the APU) happens at the same point of the game thread in every run. */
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
#include "tweaks.h"

#define CLOCK         0x0038BA6Cu
#define TICKS100      0x003836C0u
#define SVC_CLOCK     0x003836C4u
#define SVC_TABLE     0x003836D8u   /* the timed services: 16 x { callback, period, due, busy } */
#define PRESENT_WORD  0x00275F4Cu
#define TIME_FACTOR   0x003676D8u
#define CUTSCENE_MGR  0x00365EA8u
#define CHAR_MANAGER  0x003660C8u
#define HANDLE_TABLE  0x003BDCF0u
#define PARK_MILLER   0x00300E88u
#define TB_LCG        0x00385D74u
#define MT_STATE      0x0038ABB0u
#define MT_COUNT      0x0030B200u
#define PARTICLE_LCG  0x00300E38u

#define RET_RUNNER_TICK 0x00115CF9u   /* 0x1A7450 from the task runner */
#define OBJ_HASH_FROM   0x4C0u     /* the character's state hashed in the step log: the words around its position */
#define OBJ_HASH_END    0x5C0u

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

/* The lock's time in its units (1/60000 s) since the last proof-mode chapter start (0 until then): the 100 Hz counters
 * and the locked GetTickCount count from there, so their phase against the frames is the same in every replay. */
static uint64_t s_u_origin;
static uint64_t lock_units(void)
{
    return sl_lock_ticks(60000) - s_u_origin;
}

/* ---- the 100 Hz counters ---------------------------------------------------------------------------------------- */
static HppoaHz s_hz;

void hppoa_hz_sync(void)
{
    uint32_t v0, v4;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    hppoa_hz_values(&s_hz, MEM32(TICKS100), MEM32(SVC_CLOCK), (uint32_t)(lock_units() / 600u), &v0, &v4);
    MEM32(TICKS100) = v0;
    MEM32(SVC_CLOCK) = v4;
}

/* The ticks getter 0x147910 off the game thread (the PathFinder music's 0x20B159 on the audio thread): the lock's count
 * now, not the last value the game thread wrote (memory is left to the game thread). 1 and *out with the lock on. */
int hppoa_hz_offthread(uint32_t *out)
{
    if (!sl_lock_on() || hppoa_on_game_thread() || !atomic_load(&s_game_set))
        return 0;
    *out = hppoa_hz_read(&s_hz, MEM32(TICKS100), (uint32_t)(lock_units() / 600u));
    return 1;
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

/* ---- load sync (proof runs) --------------------------------------------------------------------------------------
 * The archive and stream workers (thread 0x14A650(i), up to 32 slots of 0xB8 bytes at [0x383938]: +0 started, +0x10
 * the request in hand, +0x14 the queue with its count at +0, +0x4C the done list, +0x84 the object it waits on when
 * idle, at 0x14A6F6) run reads on host time, and the game thread would see them done at whichever poll comes first
 * (the chapter start's load took 16 archive-wait polls in one run and 24 in the next). With HPPOA_SYNC_LOADS (on by
 * default only with HPPOA_SEED):
 * - a worker takes a request and publishes one it finished (done list, callback, event) only while the game thread
 *   lets it (hppoa_worker_gate): while it waits for the workers at a point where it holds no guest lock, or while it
 *   sits in a read wait that holds one (the archive request wait 0x14ADA0 for that slot; the stream close and archive
 *   waits 0x149770 / 0x149F20 for every slot), which needs the read to go on;
 * - those points are every clock tick, every dispatch (the main frame's and each wait poll) and every archive request
 *   poll (0x14AA70: the bank loader 0x22EDA0 and the streams) where no guest critical section is held: the game thread
 *   waits there (the guest lock released, 1 ms steps, 1.5 s at most) until every worker is idle with an empty queue.
 *   Where a guest lock is held it never waits (one a worker needs would never be let go: HP1's lesson); what finished
 *   meanwhile waits for the next such point. Tried 2026-12-22: waiting for every worker at the archive request wait
 *   (0x14AE6F, one lock held) left a queued request unserved for the full 1.5 s.
 * The memory card's answers, the Tb audio worker's rounds and the APU get the same treatment below. */
long xbox_cs_held(void);

/* HPPOA_SEED set to a value: proof mode (steplock.c reseeds only then) */
static int seed_set(void)
{
    const char *e = getenv("HPPOA_SEED");
    return e && *e;
}
static _Atomic int s_idle[32], s_started[32];   /* by slot: in the idle wait; its thread started (0x14A650) */
static _Atomic int s_sync_all;                  /* the game thread waits for every worker (no guest lock held) */
static _Atomic int s_wait_slot = -1;            /* the game thread is in the archive request wait for this slot */

void hppoa_worker_started(uint32_t slot)
{
    if (slot < 32)
        atomic_store(&s_started[slot], 1);
}

static _Atomic int s_fast;                      /* Skip Cutscenes is running the game ahead of the host's time */

/* The waits below look again after this long; while skipping, sooner: they run at every step. */
static void nap(void)
{
    struct timespec d = { 0, atomic_load(&s_fast) ? 100000L : 1000000L };
    nanosleep(&d, NULL);
}

static int naps(int ms)
{
    return atomic_load(&s_fast) ? ms * 10 : ms;
}

static int hppoa_proof_sync(void)   /* the load sync of a proof run, for the whole run */
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("HPPOA_SYNC_LOADS");
        on = e && *e ? *e != '0' : seed_set();
        if (on)
            fprintf(stderr, "[sync] the game thread waits for the archive workers at each tick and wait poll\n");
    }
    return on;
}

int hppoa_sync_loads_on(void)
{
    return hppoa_proof_sync() || atomic_load(&s_fast);
}

static int worker_slot(uint32_t obj)
{
    uint32_t pool = MEM32(0x00383938u);
    if (!pool || obj < pool + 0x84u || (obj - pool - 0x84u) % 0xB8u)
        return -1;
    obj = (obj - pool - 0x84u) / 0xB8u;
    return obj < 32 ? (int)obj : -1;
}

void hppoa_worker_idle(uint32_t obj, int idle)
{
    int k = worker_slot(obj);
    if (k >= 0)
        atomic_store(&s_idle[k], idle);
}

/* The Tb audio worker 0x14E9C0 runs a round (its voices, streams and sound clock [0x307F00]) every 10 ms of host time,
 * paced by GetTickCount at 0x14EA4F; the game thread sees what a round did (a voice done, a bank ready) at whichever
 * point it looks. In a proof run its rounds follow the lock: round n+1 runs only once the lock's 100 Hz count since
 * the take-over reached it, and only while the game thread waits at a point with no guest lock held (as the archive
 * workers), which in turn waits until every round due has run. hppoa_audio_round answers that GetTickCount. */
static _Atomic unsigned long s_au_rounds, s_au_base_n;
static _Atomic uint64_t s_au_base_u;
static _Atomic int s_au_based;

static unsigned long audio_due(void)
{
    return hppoa_audio_due(atomic_load(&s_au_base_n), atomic_load(&s_au_base_u), sl_lock_ticks(60000));
}

static int audio_behind(void)
{
    return atomic_load(&s_au_based) && atomic_load(&s_au_rounds) < audio_due();
}

/* The worker's deadline [0x383E30] moves 10 ms a round; it sleeps until it. After a skip the deadline is ahead of the
 * host by all the time skipped (it would sleep that long, the sound standing still): the worker's own thread, just
 * before it reads the deadline, sets it to now. */
static _Atomic int s_au_ahead, s_au_running;
static uint32_t audio_host_paced(uint32_t host)
{
    atomic_store(&s_au_running, 1);
    if (atomic_exchange(&s_au_ahead, 0))
        MEM32(0x00383E30u) = host = MEM32(MEM32(0x002C7940u));   /* KeTickCount now: the round may have waited */
    return host;
}

uint32_t hppoa_audio_round(uint32_t host)
{
    static _Atomic int said, late;
    unsigned long n;
    int t, depth;
    if (hppoa_on_game_thread())
        return host;
    if (!sl_lock_on() || !hppoa_sync_loads_on())
        return audio_host_paced(host);
    if (xbox_cs_held() > 0) {
        if (atomic_fetch_add(&said, 1) < 5)
            fprintf(stderr, "[sync] the audio worker's round ends with %ld guest lock(s) held: host paced\n", xbox_cs_held());
        return host;
    }
    n = atomic_fetch_add(&s_au_rounds, 1) + 1;
    if (!atomic_load(&s_au_based)) {
        atomic_store(&s_au_base_u, sl_lock_ticks(60000));
        atomic_store(&s_au_base_n, n);
        atomic_store(&s_au_based, 1);
        fprintf(stderr, "[sync] the audio worker's rounds follow the lock's 100 Hz count\n");
    }
    for (t = 0; t < naps(250) && hppoa_sync_loads_on(); t++) {
        /* the lock's time is read only while the game thread waits here: elsewhere (a long read) a read of it could
         * start the 2 s rule (steplock.c) */
        if (atomic_load(&s_sync_all) && hppoa_audio_go(1, n, audio_due()))
            break;
        depth = xbox_gil_suspend();
        nap();
        xbox_gil_resume(depth);
    }
    if (!hppoa_sync_loads_on())
        return audio_host_paced(host);   /* the skip ended meanwhile */
    if (t >= naps(250) && atomic_fetch_add(&late, 1) < 10)
        fprintf(stderr, "[sync] audio round %lu waited 250 ms for a lock-free point: runs on the host's time\n", n);
    return MEM32(0x00383E30u);   /* its own deadline: no sleep before the next round */
}

/* Proof mode at a chapter start: the rounds go on from here in the lock's phase (the game thread waited for the due
 * ones just before). */
static void audio_align_now(void)
{
    atomic_store(&s_au_base_u, sl_lock_ticks(60000));
    atomic_store(&s_au_base_n, atomic_load(&s_au_rounds));
}

static void audio_align(void)
{
    if (atomic_load(&s_au_based))
        audio_align_now();
}

/* The APU (the DirectSound voices' end, their play positions) on the lock (proof runs, from the first chapter start):
 * its clock is the lock's time, given to it at each point where the game thread waits for the workers, which waits
 * until the APU has produced it (1 s at most): a sound lasts as long in every run, whatever the host's audio did
 * (the engine's mcpx_apu_ff_*, as Chamber of Secrets' proof-run APU lock). */
void mcpx_apu_ff_start(void);
void mcpx_apu_ff_advance(int64_t us);
int64_t mcpx_apu_ff_behind_us(void);
int mcpx_apu_ff_ready(void);
void mcpx_apu_ff_stop(void);
static int s_apu_on;
static uint64_t s_apu_us;     /* the lock's us given to the APU so far */

static void apu_wait(const char *what)
{
    static int late;
    struct timespec d = { 0, 50000L };
    int n, depth = xbox_gil_suspend();
    for (n = 0; n < 20000 && mcpx_apu_ff_behind_us() >= 0; n++)   /* 1 s at most */
        nanosleep(&d, NULL);
    xbox_gil_resume(depth);
    if (n >= 20000 && late++ < 10)
        fprintf(stderr, "[sync] %s: the APU still %lld us behind after 1 s\n", what, (long long)mcpx_apu_ff_behind_us());
}

static void apu_start(void)
{
    struct timespec d = { 0, 50000L };
    int n, depth;
    if (s_apu_on)
        return;
    mcpx_apu_ff_start();
    depth = xbox_gil_suspend();
    for (n = 0; n < 2000 && !mcpx_apu_ff_ready(); n++)
        nanosleep(&d, NULL);
    xbox_gil_resume(depth);
    if (!mcpx_apu_ff_ready()) {   /* its thread did not take it up: the APU stays on the wall clock (logged) */
        mcpx_apu_ff_stop();
        fprintf(stderr, "[sync] the APU did not follow the lock within 0.1 s: it stays on the wall clock\n");
        return;
    }
    s_apu_us = sl_lock_ticks(1000000);
    s_apu_on = 1;
    fprintf(stderr, "[sync] the APU follows the lock from here\n");
}

static void apu_sync(void)
{
    uint64_t now;
    if (!s_apu_on)
        return;
    now = sl_lock_ticks(1000000);
    if (now > s_apu_us) {
        mcpx_apu_ff_advance((int64_t)(now - s_apu_us));
        s_apu_us = now;
    }
    apu_wait("sync");
}

static int io_busy(void)
{
    uint32_t pool = MEM32(0x00383938u), k, w;
    if (audio_behind())
        return 1;
    if (!pool)
        return 0;
    for (k = 0; k < 32; k++) {
        w = pool + k * 0xB8u;
        if (atomic_load(&s_started[k]) && hppoa_worker_busy(MEM32(w), atomic_load(&s_idle[k]), MEM32(w + 0x14), MEM32(w + 0x10)))
            return 1;
    }
    return 0;
}

/* A worker about to take a request from its queue (0x222A40 from 0x14A699) or to publish one it finished (from
 * 0x14A831: the queue's lock before the done list, the callback and the event) waits here until the game thread can
 * see what it does at the same point in every run (hppoa_logic.h hppoa_gate_open): the read runs and its completion is
 * handed over at the next point where the game thread holds no guest lock, or in a read wait for this slot. 5 s at
 * most (logged), so nothing hangs. */
void hppoa_worker_gate(uint32_t queue)
{
    static _Atomic int said_cs, said_late;
    int k = worker_slot(queue - 0x14u + 0x84u), n, depth;
    if (k < 0 || !sl_lock_on() || !hppoa_sync_loads_on())
        return;
    if (xbox_cs_held() > 0) {
        if (atomic_fetch_add(&said_cs, 1) < 5)
            fprintf(stderr, "[sync] worker %d with %ld guest lock(s) held: not held back\n", k, xbox_cs_held());
        return;
    }
    for (n = 0; n < naps(5000) && hppoa_sync_loads_on() &&
                !hppoa_gate_open(atomic_load(&s_sync_all), atomic_load(&s_wait_slot), k); n++) {
        depth = xbox_gil_suspend();
        nap();
        xbox_gil_resume(depth);
    }
    if (n >= naps(5000) && hppoa_sync_loads_on() && atomic_fetch_add(&said_late, 1) < 10)
        fprintf(stderr, "[sync] worker %d held 5 s: let go (no lock-free point came)\n", k);
}

static void sync_io(const char *where)
{
    static int said_cs, said_late;
    int n, depth, quiet = 0;
    if (!hppoa_sync_loads_on() || !hppoa_on_game_thread())
        return;
    if (xbox_cs_held() > 0) {
        if (io_busy() && said_cs++ < 10)
            fprintf(stderr, "[sync] %s with %ld guest lock(s) held: held completions wait for the next point\n",
                    where, xbox_cs_held());
        return;
    }
    atomic_store(&s_wait_slot, -1);
    apu_sync();
    for (n = 0; n < naps(1500) && quiet < 2; n++) {
        quiet = io_busy() ? 0 : quiet + 1;   /* idle twice in a row: a read just asked for has woken its worker */
        if (quiet == 2)
            break;
        if (quiet == 1 && n == 0)
            return;                          /* nothing was running: no wait */
        atomic_store(&s_sync_all, 1);        /* held completions go now, while the game thread waits */
        depth = xbox_gil_suspend();
        nap();
        xbox_gil_resume(depth);
    }
    atomic_store(&s_sync_all, 0);
    if (n >= naps(1500) && said_late++ < 10) {
        uint32_t pool = MEM32(0x00383938u), k, w;
        fprintf(stderr, "[sync] %s: the archive workers still busy after 1.5 s: the game polls them;", where);
        for (k = 0; k < 32; k++) {
            w = pool + k * 0xB8u;
            if (atomic_load(&s_started[k]) && hppoa_worker_busy(MEM32(w), atomic_load(&s_idle[k]), MEM32(w + 0x14), MEM32(w + 0x10)))
                fprintf(stderr, " slot %u (idle %d, queued %u, request %08X)", k, atomic_load(&s_idle[k]),
                        MEM32(w + 0x14), MEM32(w + 0x10));
        }
        fputc('\n', stderr);
    }
}

/* Skip Cutscenes (tweaks.c). Under the step lock a present moves the game's time by its two vblanks whatever the host
 * does, so the game runs the same steps when the presents do not wait for the display. What other threads do has to keep
 * up with that time instead of the host's, as in a proof run: the archive workers' reads, the audio worker's rounds and
 * the APU (a line of speech started in the scene ends at its own time, and none is left over after it). At a tick, on
 * the game thread. On needs no guest lock held (0: not now) and the APU to follow (-1: it did not, nothing changed);
 * off always works. Proof runs have all of it on already. */
int hppoa_fast(int on)
{
    static int apu_ours;
    if (on) {
        if (!sl_lock_on() || xbox_cs_held() > 0)
            return 0;
        apu_ours = !s_apu_on;
        apu_start();
        if (!s_apu_on)
            return -1;
        if (!hppoa_sync_loads_on() && atomic_load(&s_au_running)) {   /* the worker's rounds are due from here */
            audio_align_now();
            atomic_store(&s_au_based, 1);
        }
        atomic_store(&s_fast, 1);
        return 1;
    }
    atomic_store(&s_au_ahead, !hppoa_proof_sync());   /* before the worker can see the end */
    atomic_store(&s_fast, 0);
    if (apu_ours && s_apu_on) {
        mcpx_apu_ff_stop();
        s_apu_on = 0;
    }
    apu_ours = 0;
    if (!hppoa_sync_loads_on()) {
        atomic_store(&s_au_based, 0);
        atomic_store(&s_wait_slot, -1);
    }
    return 1;
}

/* The archive request poll 0x14AA70 (handle) on the game thread: from the request wait's end (0x14AEAD) the wait is
 * over; anywhere else, held completions are handed over first when no guest lock is held, so a poll answers what
 * every read asked for before it did (the first poll of a read is never early or late by the host's disk). */
void hppoa_request_poll(uint32_t ret)
{
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    if (ret == 0x0014AEADu) {
        atomic_store(&s_wait_slot, -1);
        return;
    }
    sync_io("request poll");
}

/* The memory card worker 0x223A60 runs the request at [0x30D72C] once a round (Sleep(5) between, return 0x223BA0) and
 * posts its answer in the mailbox [0x3C2DE8]; the game thread takes it in 0x2247C0. In a proof run that poll, with no
 * guest lock held and a request waiting with no answer yet, waits until the worker has gone round twice (the request
 * was run whole) or answered, 200 ms at most: the answer is seen at the first poll after the request in every run. */
static _Atomic unsigned long s_card_rounds;

void hppoa_card_round(void)
{
    atomic_fetch_add(&s_card_rounds, 1);
}

void hppoa_card_poll(void)
{
    static unsigned long waits;
    struct timespec d = { 0, 1000000L };
    unsigned long r0 = atomic_load(&s_card_rounds);
    int n, depth;
    if (!sl_lock_on() || !hppoa_sync_loads_on() || !hppoa_on_game_thread() || xbox_cs_held() > 0 ||
        !MEM32(0x0030D72Cu) || MEM32(0x003C2DE8u))
        return;
    for (n = 0; n < 200 && atomic_load(&s_card_rounds) < r0 + 2 && !MEM32(0x003C2DE8u); n++) {
        depth = xbox_gil_suspend();
        nanosleep(&d, NULL);
        xbox_gil_resume(depth);
    }
    if (++waits <= 5 || waits % 1000 == 0 || lock_trace())
        fprintf(stderr, "[sync] card poll: waited %d ms for the worker (%s; %lu so far)\n", n,
                MEM32(0x003C2DE8u) ? "answered" : "no answer", waits);
}

/* Proof mode: the chapter's load runs from the chapter start to its first world tick (the task runner's, step 0),
 * and how much lock time it takes still follows the host (its reads, the wait loops' polls between them). That step is
 * the 100 ms cap in every run, but the lock's phase there (against the vblanks and the ms) would set the later 33/34
 * steps. So at that tick, after its load tick rule, the clocks are aligned again as at the chapter start, the game's
 * tick origin kept. */
static int s_realign;
static void align_lock(void);
static void align_clocks(int first_tick);
static void audio_align(void);

/* The 60 fps row (HPPOA_FPS60), taken over at a tick of the game clock. steplock.c's own switch sits in its game loop's
 * clock read, which this game (frames by presents) does not use. Off leaves the game's own values. */
static void fps60_tick(void)
{
    uint32_t word, floor_ms;
    if (sl_fps60_want < 0) {
        const char *e = getenv("HPPOA_FPS60");
        sl_fps60_want = e && *e == '1';
    }
    if (sl_fps60 != sl_fps60_want) {
        if (sl_fps60 == 1 || sl_fps60_want)
            fprintf(stderr, "[lock] 60 fps %s at game %u ms\n", sl_fps60_want ? "on" : "off", MEM32(CLOCK + 4));
        sl_fps60 = sl_fps60_want;
    }
    word = hppoa_fps60_present(MEM32(PRESENT_WORD), sl_fps60);
    floor_ms = hppoa_fps60_floor(MEM32(CLOCK + 0x18), sl_fps60);
    if (word != MEM32(PRESENT_WORD))
        MEM32(PRESENT_WORD) = word;
    if (floor_ms != MEM32(CLOCK + 0x18))
        MEM32(CLOCK + 0x18) = floor_ms;
}

/* What the game's clock adds at a tick now, ms (0x1A7450: the counter since its base, less its origin and its game time),
 * before the least step and the cap; 0 with a fixed step (the counter is not asked) or before the clock runs. */
static int32_t clock_lag(void)
{
    uint64_t v, base = (uint64_t)MEM32(0x0038BA94u) << 32 | MEM32(0x0038BA90u);
    uint32_t tpm = MEM32(CLOCK + 0xC);
    if (MEM32(CLOCK + 0x14) || !tpm || !base || !hppoa_qpc(HPPOA_QPC_TICK_RET, &v) || v <= base)
        return 0;
    return (int32_t)((uint32_t)((v - base) / tpm) - MEM32(CLOCK + 0x10) - MEM32(CLOCK + 4));
}

void hppoa_tick_enter(uint32_t ret)
{
    static unsigned long load_ticks, short_ticks;
    uint64_t to, now, before = s_rule.at_u;
    int seen = s_rule.seen;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    fps60_tick();
    hppoa_skip_tick();
    sync_io("clock tick");
    s_pass++;
    if (lock_trace() && sl_race_steps() >= 0 && sl_race_steps() < 12)
        fprintf(stderr, "[lock] tick %06X at step %ld: lock units %llu since the origin, vblanks %llu, swaps %u\n", ret,
                sl_race_steps(), (unsigned long long)lock_units(), (unsigned long long)sl_lock_vblanks(), s_swaps);
    if (hppoa_load_tick(&s_rule, s_swaps, sl_lock_ticks(60000), hppoa_frame_units(sl_fps60 == 1))) {
        /* a frame with no present: the present word's interval (two vblanks); sl_lock_wait_read sleeps the host as
         * long */
        sl_lock_wait_read();
        hppoa_hz_sync();
        if (++load_ticks <= 3 || load_ticks % 1000 == 0 || lock_trace())
            fprintf(stderr, "[lock] load tick %lu (no present since the last tick, game %u ms): one frame\n",
                    load_ticks, MEM32(CLOCK + 4));
    }
    now = sl_lock_ticks(60000);
    if (seen && now - before < hppoa_frame_units(sl_fps60 == 1) &&
        (to = hppoa_tick_target(before, now, hppoa_frame_units(sl_fps60 == 1), clock_lag())) != 0) {
        sl_lock_advance_to_tick(60000, to);
        if (to / 1001u > sl_lock_vblanks())   /* the jump leaves the count one short: the next present would add nothing */
            sl_lock_add_vblanks(to / 1001u - sl_lock_vblanks());
        hppoa_hz_sync();
        if (++short_ticks <= 3 || short_ticks % 1000 == 0 || lock_trace())
            fprintf(stderr, "[lock] tick at game %u ms: wait polls had used up its present, on to the next vblank (%lu)\n",
                    MEM32(CLOCK + 4), short_ticks);
    }
    if (s_realign && ret == RET_RUNNER_TICK) {
        s_realign = 0;
        align_lock();
        align_clocks(1);
        audio_align();
    }
    hppoa_tick_done(&s_rule, sl_lock_ticks(60000));
    atomic_store(&s_wait_slot, -1);   /* a read wait never spans a tick */
}

/* ---- GetTickCount ----------------------------------------------------------------------------------------------- */
static int s_tc_based;
static uint32_t s_tc_base;        /* the locked GetTickCount: s_tc_base + lock ms since the origin */

uint32_t hppoa_tick_count(uint32_t ret, uint32_t host)
{
    static int off_thread;
    if (ret == 0x0014EA4Fu)
        return hppoa_audio_round(host);
    if (!sl_lock_on() || !hppoa_tick_count_locked(ret))
        return host;
    if (!hppoa_on_game_thread()) {
        if (off_thread++ < 5)
            fprintf(stderr, "[lock] GetTickCount from %06X off the game thread: the host's\n", ret);
        return host;
    }
    if (!s_tc_based) {
        s_tc_base = host - (uint32_t)(lock_units() / 60u);
        s_tc_based = 1;
    }
    return s_tc_base + (uint32_t)(lock_units() / 60u);
}

/* ---- the timed services' wait loops ------------------------------------------------------------------------------ */
void hppoa_dispatch(uint32_t site, uint32_t sp, uint32_t handle)
{
    static HppoaSpin spin;
    static unsigned long polls;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    if (site == HPPOA_ARCHIVE_WAIT) {
        /* the archive request wait (0x14ADA0, a guest lock held): its slot's worker may hand its completions over
         * while the game thread waits here; the lock does not move (hppoa_spin_poll) and no counter is read (a slow
         * read must not let the 100 Hz count follow the host's clock here) */
        atomic_store(&s_wait_slot, (int)(handle & 0x1Fu));
        if (lock_trace()) {
            static unsigned long n;
            if (++n <= 20 || n % 1000 == 0)
                fprintf(stderr, "[sync] archive request wait for %08X (slot %u, %ld guest lock(s)), %lu so far\n", handle,
                        handle & 0x1Fu, xbox_cs_held(), n);
        }
        return;
    }
    hppoa_hz_sync();
    if ((site == 0x001497A9u || site == 0x00149F99u) && xbox_cs_held() > 0)
        atomic_store(&s_wait_slot, HPPOA_WAIT_ALL);   /* the stream close and archive waits: every slot may go on */
    else
        atomic_store(&s_wait_slot, -1);               /* any other dispatch: such a wait is over */
    sync_io(site == HPPOA_MAIN_DISPATCH ? "main dispatch" : "dispatch");
    if (lock_trace() && site == 0x0013A0B8u) {
        static int said;
        uint32_t o = MEM32(0x003832D4u);
        if (guest_obj(o, 4) && guest_obj(MEM32(o), 0x20) && !said++)
            fprintf(stderr, "[lock] package wait: object %08X, its +0x10 %08X, +0x1C %08X\n", o,
                    MEM32(MEM32(o) + 0x10), MEM32(MEM32(o) + 0x1C));
    }
    if (hppoa_spin_poll(&spin, site, sp, s_pass)) {
        sl_lock_advance_to_tick(60000, s_u_origin + (lock_units() / 600u + 1u) * 600u);   /* the next count */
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

uint32_t hppoa_player(void)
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

/* The cutscene's package name (+0x24) as a hash: its address follows the heap, which the menus before the chapter
 * start shape differently in a replay. */
static uint32_t name_hash(uint32_t va)
{
    uint32_t h = 2166136261u, k;
    for (k = 0; va && k < 96 && MEM8(va + k); k++)
        h = (h ^ MEM8(va + k)) * 16777619u;
    return h;
}

uint32_t hppoa_scene_name(uint32_t cut)
{
    return guest_obj(cut, 0x24 + 96) ? name_hash(cut + 0x24) : 0;
}

/* The clock's count and ms count from the chapter start (the menus before it take as long as the host's presses). */
static void hppoa_step_fields(FILE *log)
{
    static uint32_t c0, g0;
    uint32_t ptd = game_ptd(), obj = hppoa_player(), cut = MEM32(CUTSCENE_MGR + 0x8C);
    if (sl_race_steps() == 0) {
        c0 = MEM32(CLOCK);
        g0 = MEM32(CLOCK + 4);
    }
    fprintf(log, "c%u g%u s%u f%u fl%u tf%08x cut%08x crt%08x pm%08x tb%08x mt%u,%08x pt%08x", MEM32(CLOCK) - c0,
            MEM32(CLOCK + 4) - g0, MEM32(CLOCK + 8), MEM32(CLOCK + 0x14), MEM32(CLOCK + 0x18), MEM32(TIME_FACTOR),
            hppoa_scene_name(cut), ptd ? MEM32(ptd + 0x14) : 0, MEM32(PARK_MILLER), MEM32(TB_LCG),
            MEM32(MT_COUNT), hppoa_words_hash(2166136261u, (const uint32_t *)XBOX_PTR(MT_STATE), 624),
            MEM32(PARTICLE_LCG));
    /* once the character is placed (before it, the handle names a front-end object whose words follow the menus) */
    if (guest_obj(obj, OBJ_HASH_END) && (MEM32(obj + 0x4EC) | MEM32(obj + 0x4F0) | MEM32(obj + 0x4F4)))
        fprintf(log, " pl %08x,%08x,%08x:%08x", MEM32(obj + 0x4EC), MEM32(obj + 0x4F0), MEM32(obj + 0x4F4),
                hppoa_state_hash(2166136261u, (const uint32_t *)XBOX_PTR(obj + OBJ_HASH_FROM),
                                 (OBJ_HASH_END - OBJ_HASH_FROM) / 4));
}

const StepLockAddrs game_steplock_addrs = {
    .qpc_tick_ret = HPPOA_QPC_TICK_RET, .qpc_start_ret = HPPOA_QPC_START_RET,
    .present_word = PRESENT_WORD,
    .locked_rate = 0 /* 30, or 60 with the row on */, .swap_frames = 1, .pad_by_poll = 1,
    .step_fields = hppoa_step_fields, .seed = hppoa_seed,
};

/* Proof mode (HPPOA_SEED) at a chapter start: the clocks' phase against the frames is fixed, as the generators are, so
 * a replay whose menus took another number of frames starts the chapter in the same state. The game's ms stays (only
 * its sub-ms part: the wrapper's base [0x38BA90] moves so the counter is on a whole ms); the 100 Hz counters and the
 * locked GetTickCount go on from their values with a new origin (at most one count late once). */
static void align_clocks(int first_tick)
{
    uint64_t v, base = (uint64_t)MEM32(0x0038BA94u) << 32 | MEM32(0x0038BA90u), u;
    uint32_t tpm = MEM32(CLOCK + 0xC), was0 = MEM32(TICKS100), was4 = MEM32(SVC_CLOCK), now, k, lag = 0;
    int moved = 0;
    if (!sl_lock_on() || !hppoa_on_game_thread())
        return;
    u = sl_lock_ticks(60000);
    if (s_tc_based)
        s_tc_base += (uint32_t)((u - s_u_origin) / 60u);
    s_u_origin = u;
    s_hz.based = 0;
    hppoa_hz_sync();
    if (tpm && base && hppoa_qpc(HPPOA_QPC_TICK_RET, &v) && v > base) {
        uint64_t b = v - (v - base) / tpm * tpm;
        MEM32(0x0038BA90u) = (uint32_t)b;
        MEM32(0x0038BA94u) = (uint32_t)(b >> 32);
        /* the tick's origin (+0x10): the next step is the time from here, not what the menus left behind (at the
         * first world tick it stays: the load before it gives that step its 100 ms cap in every run) */
        lag = (uint32_t)((v - b) / tpm) - MEM32(CLOCK + 0x10) - MEM32(CLOCK + 4);
        if (!first_tick)
            MEM32(CLOCK + 0x10) = (uint32_t)((v - b) / tpm) - MEM32(CLOCK + 4);
    }
    /* the timed services' phase against the 100 Hz clock (hppoa_logic.h hppoa_rebase_due) */
    for (k = 0, now = MEM32(SVC_CLOCK); k < 16; k++) {
        uint32_t e = SVC_TABLE + 16u * k, due = MEM32(e + 8);
        if (MEM32(e) && hppoa_rebase_due(due, MEM32(e + 4), now) != due) {
            MEM32(e + 8) = now;
            moved++;
        }
    }
    fprintf(stderr, "[lock] %s: clocks aligned (lock units %llu, vblanks %llu; 100 Hz %u/%u; tick lag %d ms; "
            "%d services rephased)\n", first_tick ? "first world tick" : "chapter start", (unsigned long long)u,
            (unsigned long long)sl_lock_vblanks(), was0, was4, (int)lag, moved);
}

/* Proof mode: the lock's own state is made the same first. A wait loop's advance may have left its time between two
 * vblanks; the next present then ends on the grid, so the time to it would follow what came before. An advance to the
 * vblank after the next whole one leaves the counter one vblank short of the time in every case (steplock_logic.h
 * sl_advance): the next present is one vblank later in every run (the host waits at most two vblanks). */
static void align_lock(void)
{
    uint64_t u = sl_lock_ticks(60000), t = (u / 1001u + (u % 1001u != 0) + 1u) * 1001u;
    sl_lock_advance_to_tick(60000, t);
}

void hppoa_chapter_start(void)
{
    int proof = seed_set() && sl_lock_on() && hppoa_on_game_thread();
    if (proof)
        align_lock();
    sl_race_start();
    sl_race_load();   /* HPPOA_SEED: hppoa_seed, then the clocks' phase */
    if (proof && !s_seed_pending) {
        sync_io("chapter start");
        align_clocks(0);
        audio_align();
        s_realign = 1;
        if (hppoa_sync_loads_on() && xbox_cs_held() == 0)
            apu_start();
    }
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

static uint32_t s_pad[4];   /* XINPUT_STATE: digital buttons, left stick, analog buttons */

void hppoa_pad_state(uint32_t state)
{
    hppoa_dev_menu_pad(state);
    sl_pad_state(state);
    s_pad[0] = MEM16(state + 4);
    s_pad[1] = MEM32(state + 14);
    s_pad[2] = MEM32(state + 6);
    s_pad[3] = MEM32(state + 10);
}

void hppoa_pad_seen(uint32_t pad[4])
{
    memcpy(pad, s_pad, sizeof s_pad);
}
