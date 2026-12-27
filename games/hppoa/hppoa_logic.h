/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hppoa_logic.h -- the game layer's pure parts (games/hppoa/tests/test_*.c): the dev tools' parsers, which movies are
 * logos, the Apt text fit, the settings overlay's pause press, the step lock's rules (clock.c). */
#ifndef HPPOA_LOGIC_H
#define HPPOA_LOGIC_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A whole decimal integer (sign allowed) from s up to `stop` (or the end): 1 when it is one. */
static inline int hppoa_int(const char *s, const char *stop, long *out)
{
    char *end;
    if (!s || s == stop || !*s)
        return 0;
    *out = strtol(s, &end, 10);
    return end != s && (stop ? end == stop : *end == 0);
}

/* HPPOA_START_CHAPTER=<chapter>[:<room>]: room -1 = no room override (the chapter's own start). */
static inline int hppoa_parse_start(const char *s, int *chapter, int *room)
{
    const char *colon;
    long c, r = -1;
    if (!s)
        return 0;
    colon = strchr(s, ':');
    if (!hppoa_int(s, colon, &c) || c < 0)
        return 0;
    if (colon && !hppoa_int(colon + 1, NULL, &r))
        return 0;
    *chapter = (int)c;
    *room = (int)r;
    return 1;
}

/* HPPOA_SETPOS=<game ms>,<x>,<y>,<z> */
static inline int hppoa_parse_setpos(const char *s, uint32_t *ms, float p[3])
{
    char *end;
    unsigned long t;
    int k;
    if (!s || !*s)
        return 0;
    t = strtoul(s, &end, 10);
    if (end == s || *end != ',')
        return 0;
    for (k = 0; k < 3; k++) {
        const char *a = end + 1;
        float v = strtof(a, &end);
        if (end == a || *end != (k < 2 ? ',' : 0))
            return 0;
        p[k] = v;
    }
    *ms = (uint32_t)t;
    return 1;
}

typedef struct { uint32_t va; uint8_t v; } HppoaPoke;

/* HPPOA_POKE8=<hex va>=<byte>[,...]; the byte decimal or 0x hex. Bad entries end the list. */
static inline int hppoa_parse_pokes(const char *s, HppoaPoke *out, int max)
{
    int n = 0;
    while (s && *s && n < max) {
        char *end;
        unsigned long va = strtoul(s, &end, 16), v;
        const char *b;
        if (end == s || *end != '=')
            break;
        b = end + 1;
        v = strtoul(b, &end, 0);
        if (end == b || v > 255 || (*end && *end != ','))
            break;
        out[n].va = (uint32_t)va;
        out[n].v = (uint8_t)v;
        n++;
        s = *end ? end + 1 : end;
    }
    return n;
}

enum { HPPOA_CALL_NAME_MAX = 63 };
typedef struct { uint32_t ms; char name[HPPOA_CALL_NAME_MAX + 1]; } HppoaCall;

/* HPPOA_CALL=<game ms>:<script function>[,...]; names are letters, digits and _ (bad entries are skipped). */
static inline int hppoa_parse_calls(const char *s, HppoaCall *out, int max)
{
    int n = 0;
    while (s && *s && n < max) {
        const char *next = strchr(s, ','), *colon = strchr(s, ':'), *e = next ? next : s + strlen(s), *q;
        char *end;
        unsigned long t = strtoul(s, &end, 10);
        int ok = end != s && colon && end == colon && colon < e && colon + 1 < e &&
                 e - (colon + 1) <= HPPOA_CALL_NAME_MAX;
        for (q = colon ? colon + 1 : e; ok && q < e; q++)
            ok = (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_';
        if (ok) {
            out[n].ms = (uint32_t)t;
            memcpy(out[n].name, colon + 1, (size_t)(e - (colon + 1)));
            out[n].name[e - (colon + 1)] = 0;
            n++;
        }
        s = next ? next + 1 : e;
    }
    return n;
}

/* Skip Logo Movies: the movie-start routine 0x1AC0A0 gets the Apt name before the colon. The startup script plays the
 * EA logo as EAC_<region> (EAC_USA on this disc) and the Warner Bros. logo as wb; Intro and the front end's attract,
 * FILM<language> and gallery are not logos. Case ignored. */
static inline int hppoa_logo_movie(const char *name)
{
    if (!name)
        return 0;
    if ((name[0] | 0x20) == 'w' && (name[1] | 0x20) == 'b' && !name[2])
        return 1;
    return (name[0] | 0x20) == 'e' && (name[1] | 0x20) == 'a' && (name[2] | 0x20) == 'c' && name[3] == '_';
}

/* Apt text fit. The text-field builder 0x1ADFC0 draws its output record's span from left = trunc(x0) - 4 to right =
 * trunc((x1 - x0 + 4) * scale + x0) + 16, the right edge at most 512 (0x1AE4A4..0x1AE4F8; x0, x1 the input field's
 * +0x04 / +0x0C, scale its text scale 1.0 or 0.5). The draw 0x1AD8E0 maps that span onto u = 0 .. span / texture width:
 * a texture narrower than the span repeats its left texels at the right end under WRAP (the "(" after the Options
 * "Off"). */
static inline int hppoa_text_span(float x0, float x1, float scale)
{
    int left = (int)x0 - 4, right = (int)(((double)x1 - x0 + 4.0) * scale + x0) + 16;
    if (right > 512)
        right = 512;
    return right - left;
}

/* The texture width that holds the span: the game's own when it does, else the next power of two, at most 512. */
static inline int hppoa_text_fit(float x0, float x1, float scale, int tex_w, int *span)
{
    int w = tex_w;
    *span = hppoa_text_span(x0, x1, scale);
    while (w > 0 && w < *span && w < 512)
        w *= 2;
    return w;
}

/* The settings overlay's pause: the game's own pause menu is asked for only in play: screen ig (mode [0x394FA4] 8),
 * no active cutscene ([0x365EA8+0x8C] 0) and not paused ([0x394FA0] 0). The answer is why not (0: go on). */
static inline const char *hppoa_pause_refusal(uint32_t screen, uint32_t cutscene, uint32_t paused)
{
    if (paused)
        return "the game is paused already";
    if (cutscene)
        return "a cutscene is playing";
    if (screen != 8)
        return "not in play (screen is not ig)";
    return 0;
}

/* The menu's wish for a pause: 1 = press now. A refusal keeps it, so a menu opened in a scene or a load pauses the game
 * once play goes on under it; closing the menu clears it (overlay_host_pause). */
static inline int hppoa_pause_due(int *wanted, const char *refusal)
{
    if (!*wanted || refusal)
        return 0;
    *wanted = 0;
    return 1;
}

/* The press: Start held on pad 1 until the pause byte is set, at most HPPOA_PAUSE_HOLD_MS (a scripted 200 ms Start
 * paused on the train), then released; the byte is waited for up to HPPOA_PAUSE_WAIT_MS more (PauseGame came about
 * 0.9 s after a press in the runtime checks), then the press gives up. Times are the host's ms. */
enum { HPPOA_PAUSE_HOLD_MS = 300, HPPOA_PAUSE_WAIT_MS = 3000 };
enum { HPPOA_PAUSE_IDLE, HPPOA_PAUSE_HOLD, HPPOA_PAUSE_WAIT, HPPOA_PAUSE_DONE };
typedef struct { int state, ok, gave_up; unsigned t0; } HppoaPausePress;

static inline void hppoa_pause_begin(HppoaPausePress *p, unsigned now)
{
    p->state = HPPOA_PAUSE_HOLD;
    p->ok = p->gave_up = 0;
    p->t0 = now;
}

/* The menu closed while Start is still held for it: released (a press the game has already taken cannot be called back). */
static inline int hppoa_pause_cancel(HppoaPausePress *p)
{
    if (p->state != HPPOA_PAUSE_HOLD)
        return 0;
    p->state = HPPOA_PAUSE_IDLE;
    return 1;
}

/* One pad poll: 1 = Start is down in this poll. */
static inline int hppoa_pause_step(HppoaPausePress *p, unsigned now, int paused)
{
    switch (p->state) {
    case HPPOA_PAUSE_HOLD:
    case HPPOA_PAUSE_WAIT:
        if (paused) {
            p->state = HPPOA_PAUSE_DONE;
            p->ok = 1;
            return 0;
        }
        if (p->state == HPPOA_PAUSE_HOLD) {
            if (now - p->t0 < HPPOA_PAUSE_HOLD_MS)
                return 1;
            p->state = HPPOA_PAUSE_WAIT;
        }
        if (now - p->t0 >= HPPOA_PAUSE_HOLD_MS + HPPOA_PAUSE_WAIT_MS) {
            p->state = HPPOA_PAUSE_IDLE;
            p->gave_up = 1;
        }
        return 0;
    case HPPOA_PAUSE_DONE:
        p->state = HPPOA_PAUSE_IDLE;
        return 0;
    default:
        return 0;
    }
}

/* ---- the step lock (clock.c) ------------------------------------------------------------------------------------ */

/* XAPI QueryPerformanceCounter 0x195129 (an rdtsc) has two callers in the game's frame clock wrapper 0x1A7610: its
 * first read (the base, return 0x1A7629) and every read (return 0x1A763D; the clock tick 0x1A7450, the real-ms getter
 * 0x1A7520, render stats and stopwatches all read through it). Those get the lock's counter; D3D's own reads (perf
 * paths in 0x271000) keep the host's. */
enum { HPPOA_QPC_START_RET = 0x001A7629u, HPPOA_QPC_TICK_RET = 0x001A763Du };
static inline int hppoa_qpc_locked(uint32_t ret)
{
    return ret == HPPOA_QPC_START_RET || ret == HPPOA_QPC_TICK_RET;
}

/* D3D Swap 0x26A610 (flags; 0 means 5): bits 0-1 wait and flip, bit 2 starts the next frame. The frame end 0x345B0
 * calls Swap(2) then Swap(4): one present is one Swap with flags 0 or flags & 3. */
static inline int hppoa_swap_is_frame(uint32_t flags)
{
    return flags == 0 || (flags & 3u) != 0;
}

/* GetTickCount 0x195190 (KeTickCount, ms) by return address. The Tb sound layer's deadlines and expiries run on the
 * game thread and decide which voice and cue ends when (and so the sound picks' draws): they read the lock's ms. The
 * audio worker's 10 ms pacing (0x14EA4F) and its start (0x14EE2F) and the XAPI 100 Hz timer (init 0x222CD8, its
 * callback 0x222BDC/0x222BF7, parked under the lock) keep the host's. */
static inline int hppoa_tick_count_locked(uint32_t ret)
{
    switch (ret) {
    case 0x0015B58Fu: case 0x0015BAFFu: case 0x0015E360u: case 0x00162694u: case 0x00162895u:
    case 0x00163883u: case 0x0016389Fu: case 0x00163B99u: case 0x00163EA1u: case 0x00164AE4u:
        return 1;
    default:
        return 0;
    }
}

/* The load tick rule: a tick of the game clock with no counted present since the tick before (the train load spins
 * without presenting; a loading frame ticks inside the main pass) is a frame of its own: one locked step. Without it
 * the clock's floor (33 ms) runs the game ahead of the frozen counter and the next tick's negative step reads as the
 * 100 ms cap (+33, +100 per pair of ticks). `swaps` is the count of counted presents so far. Wait-loop polls since the
 * tick before may have moved the lock already (`now_u`, lock units): when they moved it a whole frame (`frame_u`) or
 * more, that was the frame and nothing is added. hppoa_tick_done records the tick's time once its frame is added. */
typedef struct { int seen; unsigned swaps; uint64_t at_u; } HppoaTickRule;
static inline int hppoa_load_tick(HppoaTickRule *r, unsigned swaps, uint64_t now_u, uint64_t frame_u)
{
    int load = r->seen && swaps == r->swaps && now_u - r->at_u < frame_u;
    r->seen = 1;
    r->swaps = swaps;
    return load;
}

static inline void hppoa_tick_done(HppoaTickRule *r, uint64_t now_u)
{
    r->at_u = now_u;
}

/* A tick whose time has gone back (lag_ms, what the game's clock is about to add, is below 0): wait polls had moved the
 * lock past the vblank its present stands for (steplock_logic.h's floor), the present added nothing or a part, and the
 * clock's least step has run ahead meanwhile. The unsigned compare would make it one false step of 100 ms (its cap). The
 * lock goes on to the first vblank a whole frame after the tick before instead. 0: nothing to add. */
static inline uint64_t hppoa_tick_target(uint64_t before_u, uint64_t now_u, uint64_t frame_u, int32_t lag_ms)
{
    return lag_ms < 0 && now_u - before_u < frame_u ? (before_u + frame_u + 1000u) / 1001u * 1001u : 0;
}

/* A frame in lock units: the NTSC vblanks a present asks for, two as the game has it, one with the 60 fps row on. */
static inline uint64_t hppoa_frame_units(int at60)
{
    return at60 ? 1001 : 2 * 1001;
}

/* The 60 fps row: D3D's present word (a flag and the vblanks a present waits: 2) and the clock's floor (33 ms) with the
 * row on or off. Values that are neither the game's nor ours stay. The game steps by time, so each step gets half as
 * long: the walk and the scenes are not the same steps (docs/PORTING-hppoa.md). */
static inline uint32_t hppoa_fps60_present(uint32_t word, int on)
{
    return (word & 7u) == (on ? 2u : 1u) ? (word & ~7u) | (on ? 1u : 2u) : word;
}

static inline uint32_t hppoa_fps60_floor(uint32_t ms, int on)
{
    return ms == (on ? 33u : 16u) ? (on ? 16u : 33u) : ms;
}

/* A fixed step (clock +0x14, ms: the pause menu's 25, a script's slow motion 20) is per picture: with twice the pictures
 * half of it, an odd ms on every other tick, so the game's time runs as fast as at 30. 0 (real time) and more than 10000
 * (paused) are no step. */
static inline uint32_t hppoa_fps60_fixed(uint32_t ms, uint32_t tick, int on)
{
    return on && ms > 0 && ms <= 10000u ? (ms + (tick & 1u)) / 2u : ms;
}

/* The 100 Hz counters [0x3836C0] (ticks) and [0x3836C4] (the timed services' clock) under the lock: their values at
 * the take-over plus the lock's 100 Hz count since then, so they never step back. */
typedef struct { int based; uint32_t off0, off4; } HppoaHz;
static inline void hppoa_hz_values(HppoaHz *h, uint32_t cur0, uint32_t cur4, uint32_t ticks, uint32_t *v0, uint32_t *v4)
{
    if (!h->based) {
        h->off0 = cur0 - ticks;
        h->off4 = cur4 - ticks;
        h->based = 1;
    }
    *v0 = h->off0 + ticks;
    *v4 = h->off4 + ticks;
}

/* The ticks getter's answer off the game thread (the PathFinder music on the audio thread, 0x20B159): the lock's count
 * now on the game thread's offsets, not the value the game thread last wrote; `cur` until the game thread took over. */
static inline uint32_t hppoa_hz_read(const HppoaHz *h, uint32_t cur, uint32_t ticks)
{
    return h->based ? h->off0 + ticks : cur;
}

/* A wait loop on the timed services: a dispatch from the same site (0x147BC0's caller, or the caller of the
 * service+yield helper 0x1A7A70) with the same stack pointer (the same frame: a loop's poll, not the same function
 * called again from elsewhere) again with no tick and no present between. Each such poll is one 100 Hz tick of the
 * lock (the host sleeps as long), so what the loop waits for (a service due, the movie clock, a deadline) comes on the
 * console's time. A loop that polls through two sites (A,B,A,B) moves once a round: a repeat starts the next round.
 * The main frame's own dispatch is never a poll and ends any round. The archive request wait (0x14AE6F) waits for a
 * read only (no service it runs is due at an unchanged time): it never moves the lock and leaves the round as it is,
 * so how long the host's read took changes nothing. Returns 1 for a poll that advances. */
enum { HPPOA_MAIN_DISPATCH = 0x00115D3Bu, HPPOA_ARCHIVE_WAIT = 0x0014AE6Fu, HPPOA_SPIN_KEYS = 8 };
typedef struct { uint32_t site, sp; } HppoaSpinKey;
typedef struct { unsigned long pass; int n_keys; HppoaSpinKey key[HPPOA_SPIN_KEYS]; unsigned n; uint32_t site; } HppoaSpin;
static inline int hppoa_spin_poll(HppoaSpin *s, uint32_t site, uint32_t sp, unsigned long pass)
{
    int k;
    if (site == HPPOA_ARCHIVE_WAIT)
        return 0;
    if (site == HPPOA_MAIN_DISPATCH || pass != s->pass) {
        s->n_keys = 0;
        s->pass = pass;
        if (site == HPPOA_MAIN_DISPATCH)
            return 0;
    }
    for (k = 0; k < s->n_keys; k++)
        if (s->key[k].site == site && s->key[k].sp == sp)
            break;
    if (k < s->n_keys) {                     /* a repeat: one round of the loop; the next round starts here */
        s->n = site == s->site ? s->n + 1 : 2;
        s->site = site;
        s->key[0] = s->key[k];
        s->n_keys = 1;
        return 1;
    }
    if (s->n_keys == HPPOA_SPIN_KEYS) {      /* full: the oldest goes */
        for (k = 1; k < HPPOA_SPIN_KEYS; k++)
            s->key[k - 1] = s->key[k];
        s->n_keys--;
    }
    s->key[s->n_keys].site = site;
    s->key[s->n_keys].sp = sp;
    s->n_keys++;
    return 0;
}

/* Load sync: an archive worker slot (its thread started) is busy unless it is idle in its wait with an empty queue:
 * the request in hand is cleared before the worker runs the request's callback (0x14A957), so only the idle wait says
 * the whole request is done. `in_hand` is kept for the log. */
static inline int hppoa_worker_busy(uint32_t started, int idle, uint32_t queued, uint32_t in_hand)
{
    (void)in_hand;
    return started == 1 && (queued || !idle);
}

/* Load sync's gate (proof runs): a worker takes a request from its queue (and publishes one it finished: the done
 * list, the request's callback, its event) only while the game thread can see what it does at the same point in every
 * run: while it waits for the workers at a point where it holds no guest lock (`sync_all`), or while it waits in a
 * read wait that holds a lock and needs the read to go on (`wait_slot`: that slot, HPPOA_WAIT_ALL every slot, -1
 * none). Elsewhere the worker waits, and the next such point lets it go. */
enum { HPPOA_WAIT_ALL = 32 };
static inline int hppoa_gate_open(int sync_all, int wait_slot, int slot)
{
    return sync_all || wait_slot == HPPOA_WAIT_ALL || (wait_slot >= 0 && wait_slot == slot);
}

/* The Tb audio worker's rounds in a proof run (clock.c hppoa_audio_round): the rounds due are those since the
 * take-over (`base_n` done then, at lock units `base_u`) plus one per 100 Hz count of the lock since (600 units);
 * round done+1 may start once it is due and while the game thread waits at a lock-free point. */
static inline unsigned long hppoa_audio_due(unsigned long base_n, uint64_t base_u, uint64_t now_u)
{
    return base_n + (unsigned long)((now_u - base_u) / 600u);
}

static inline int hppoa_audio_go(int sync_all, unsigned long done, unsigned long due)
{
    return sync_all && done < due;
}

/* Proof mode at a chapter start: the timed services' phase. A periodic service (due within one period of now) runs at
 * the next dispatch and on its period from there, in every run alike; a delayed one (due further out, or never yet
 * run) keeps its deadline. Returns the new deadline. */
static inline uint32_t hppoa_rebase_due(uint32_t due, uint32_t period, uint32_t now)
{
    int32_t left = (int32_t)(due - now);
    return left <= (int32_t)period ? now : due;
}

/* HPPOA_SEED: every generator's state at New Game's chapter start, from one value (none is seeded from time; they only
 * drift with the draws before New Game, which a replay's menu path changes). */
typedef struct { uint32_t crt, park_miller, tb, mt_seed, particle; } HppoaSeeds;
static inline uint32_t hppoa_lcg_next(uint32_t x) { return x * 1664525u + 1013904223u; }
static inline void hppoa_seed_values(uint32_t seed, HppoaSeeds *o)
{
    uint32_t x = seed;
    o->crt = x;                                        /* CRT rand: any 32-bit state */
    x = hppoa_lcg_next(x);
    o->park_miller = (1u + x % 0x7FFFFFFEu) ^ 0x075BD924u;   /* stored XOR-masked, in [1, 2^31-2] */
    x = hppoa_lcg_next(x);
    o->tb = x;
    x = hppoa_lcg_next(x);
    o->mt_seed = x;
    x = hppoa_lcg_next(x);
    o->particle = x;
}

/* The script twister's seed 0x194760 (cdecl, seed): word 0 = seed | 1, then 623 words each the one before times
 * 0x10DCD; the count [0x30B200] = 0 (the next draw refills). */
static inline void hppoa_mt_fill(uint32_t seed, uint32_t w[624])
{
    int i;
    w[0] = seed | 1u;
    for (i = 1; i < 624; i++)
        w[i] = w[i - 1] * 0x10DCDu;
}

/* FNV-1a over 32-bit words, every one (the twister's state: any value is state) */
static inline uint32_t hppoa_words_hash(uint32_t h, const uint32_t *w, unsigned n)
{
    unsigned i, b;
    for (i = 0; i < n; i++)
        for (b = 0; b < 4; b++)
            h = (h ^ ((w[i] >> (8 * b)) & 0xFFu)) * 16777619u;
    return h;
}

/* FNV-1a over 32-bit words, skipping those that look like guest heap pointers (aligned, 0x10000-0x7FFFFFF or the
 * 0x80000000 view), which
 * follow allocations rather than state. */
static inline uint32_t hppoa_state_hash(uint32_t h, const uint32_t *w, unsigned n)
{
    unsigned i, b;
    for (i = 0; i < n; i++) {
        uint32_t v = w[i];
        if (((v >= 0x00010000u && v < 0x08000000u) || (v >= 0x80000000u && v < 0x84000000u)) && (v & 3u) == 0)
            continue;
        for (b = 0; b < 4; b++)
            h = (h ^ ((v >> (8 * b)) & 0xFFu)) * 16777619u;
    }
    return h;
}

/* ---- the wide picture (view.c) ----------------------------------------------------------------------------------- */

/* The factor the 4:3 view is widened by for a picture of this aspect; 1 at 4:3 (the engine's limit, wv_wide). */
static inline float hppoa_view_wide(double aspect) { return aspect > 1.34 ? (float)(aspect * 0.75) : 1.0f; }

/* 1 for a plain perspective projection as 0x37750 builds it (row vectors: w = z), 0 for its orthographic branch, an
 * identity or anything else. transposed: the shader constants' copy. */
static inline int hppoa_view_perspective(const float *m, int transposed)
{
    float w_z = transposed ? m[14] : m[11];
    return w_z == 1.0f && m[15] == 0.0f && m[1] == 0.0f && m[2] == 0.0f && m[3] == 0.0f && m[4] == 0.0f &&
           m[8] == 0.0f && m[12] == 0.0f;
}

/* An x of the 640 wide 2D screen in the 4:3 middle of the wide picture. */
static inline float hppoa_view_mid(float x, float wide) { return 320.0f + (x - 320.0f) / wide; }

/* 2D past the left or right edge of the 640 wide screen: on the Xbox the screen's edge hides it (the game parks widgets
 * there), in the wide picture's sides it would show. A triangle cut at both edges: its corners in out, 0 for nothing left,
 * else 3 to 5 of them (a fan). */
typedef struct { float x, y, u, v; } HppoaVert;

static inline int hppoa_view_cut(const HppoaVert *in, int n, HppoaVert *out, float edge, float side)
{
    int i, m = 0;
    for (i = 0; i < n; i++) {
        const HppoaVert *a = &in[i], *b = &in[(i + 1) % n];
        float da = (a->x - edge) * side, db = (b->x - edge) * side;   /* > 0 inside */
        if (da >= 0.0f)
            out[m++] = *a;
        if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f)) {
            float t = da / (da - db);
            out[m].x = edge;
            out[m].y = a->y + (b->y - a->y) * t;
            out[m].u = a->u + (b->u - a->u) * t;
            out[m++].v = a->v + (b->v - a->v) * t;
        }
    }
    return m;
}

static inline int hppoa_view_clip(const HppoaVert in[3], HppoaVert out[5])
{
    HppoaVert mid[4];
    int n = hppoa_view_cut(in, 3, mid, 0.0f, 1.0f);
    n = n < 3 ? 0 : hppoa_view_cut(mid, n, out, 640.0f, -1.0f);
    return n < 3 ? 0 : n;
}

/* 1 for the picture over the whole 4:3 screen that shades the world behind the pause menu (screens 12 and, as it goes, 7). */
static inline int hppoa_view_shade(float x0, float x1, float y0, float y1, uint32_t screen)
{
    return (screen == 12 || screen == 7) && x0 <= 0.5f && x1 >= 639.5f && y0 <= 0.5f && y1 >= 479.5f;
}

/* A triangle of that picture pressed into the strip left (right = 0) or right of the 4:3 middle, all of it in the colour of
 * the picture's edge there: the shade goes on to the screen's edge and the picture itself is not stretched. */
static inline void hppoa_view_side_strip(const HppoaVert in[3], int right, float wide, HppoaVert out[3])
{
    float strip = hppoa_view_mid(0.0f, wide);
    int k, edge = 0;
    for (k = 1; k < 3; k++)
        if (right ? in[k].x > in[edge].x : in[k].x < in[edge].x)
            edge = k;
    for (k = 0; k < 3; k++) {
        out[k] = in[k];
        out[k].x = in[k].x * strip / 640.0f + (right ? 640.0f - strip : 0.0f);
        out[k].u = in[edge].u + (right ? -1.0f : 1.0f) / 256.0f;   /* inside: at the edge itself the far side mixes in */
    }
}

/* The cut for a rectangle (x, width, u at both sides); 0 when nothing is left. */
static inline int hppoa_view_clip_rect(float *x, float *w, float *u0, float *u1)
{
    float a = *x < 0.0f ? 0.0f : *x, b = *x + *w > 640.0f ? 640.0f : *x + *w, du = *u1 - *u0, x0 = *x, w0 = *w;
    if (!(b > a))
        return 0;
    if (a != x0)
        *u0 += du * (a - x0) / w0;
    if (b != x0 + w0)
        *u1 -= du * (x0 + w0 - b) / w0;
    *x = a;
    *w = b - a;
    return 1;
}

/* 1 when the draw step may repeat the 4:3 view's test of a whole object with the wide one: the object is outside the 4:3
 * view (bit 0x200000 of its flags clear) and has a box to test. posed = 1 takes one with a pose too (doors, chests,
 * characters): it needs a new pose for the picture (hppoa_bones_copy). */
static inline int hppoa_view_retest(uint32_t flags, uint32_t node, uint32_t pose, int posed)
{
    return !(flags & 0x200000u) && node && (!pose || posed);
}

/* What a new pose and a draw change in a bone: its matrix at +0x10 and the draw walk's words behind it, up to +0x60.
 * Copies that part of n bones to keep, or back from it (back = 1); at() gives a guest address's host pointer. 0 and
 * nothing copied when there are more bones than keep holds. */
#define HPPOA_BONES 256
#define HPPOA_BONE_FROM 0x10u
#define HPPOA_BONE_BYTES 0x50u
static inline int hppoa_bones_copy(uint8_t (*keep)[HPPOA_BONE_BYTES], const uint32_t *bone, uint32_t n, int back,
                                   void *(*at)(uint32_t))
{
    if (!n || n > HPPOA_BONES)
        return 0;
    for (uint32_t i = 0; i < n; i++) {
        void *p = at(bone[i] + HPPOA_BONE_FROM);
        memcpy(back ? p : (void *)keep[i], back ? (void *)keep[i] : p, HPPOA_BONE_BYTES);
    }
    return 1;
}

/* 1 while every one of the n bones is still this object's: a bone holds its object at +0x64 and its place in the table in
 * the high half of +0x54. Memory that was freed and is something else's now fails, and is neither read past that nor written. */
static inline int hppoa_bones_own(uint32_t obj, const uint32_t *bone, uint32_t n, void *(*at)(uint32_t))
{
    if (!n || n > HPPOA_BONES)
        return 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t place, owner;
        if (bone[i] < 0x80000000u || bone[i] > 0x84000000u - 0x68u || (bone[i] & 3u))
            return 0;
        memcpy(&place, at(bone[i] + 0x54u), 4);
        memcpy(&owner, at(bone[i] + 0x64u), 4);
        if (owner != obj || place >> 16 != i)
            return 0;
    }
    return 1;
}

/* Around a wait in which other guest threads run: out keeps the picture's values in ours and puts the game's back; in takes
 * the game's values anew and puts the picture's there again. in = 0 and nothing written: the bones are not obj's any more. */
static inline void hppoa_bones_out(uint8_t (*ours)[HPPOA_BONE_BYTES], uint8_t (*keep)[HPPOA_BONE_BYTES], const uint32_t *bone,
                                   uint32_t n, void *(*at)(uint32_t))
{
    hppoa_bones_copy(ours, bone, n, 0, at);
    hppoa_bones_copy(keep, bone, n, 1, at);
}

static inline int hppoa_bones_in(uint8_t (*ours)[HPPOA_BONE_BYTES], uint8_t (*keep)[HPPOA_BONE_BYTES], uint32_t obj,
                                 const uint32_t *bone, uint32_t n, void *(*at)(uint32_t))
{
    if (!hppoa_bones_own(obj, bone, n, at))
        return 0;
    hppoa_bones_copy(keep, bone, n, 0, at);
    return hppoa_bones_copy(ours, bone, n, 1, at);
}

/* 1 while obj still has the same table (list -> table -> bones): after a wait its old bones can look like its own although
 * another table took their place. list is read only when the object still names it. */
static inline int hppoa_bones_same_table(uint32_t obj, uint32_t list, uint32_t table, const uint32_t *bone, uint32_t n,
                                         void *(*at)(uint32_t))
{
    uint32_t now;
    uint16_t count;

    memcpy(&now, at(obj + 0xC0u), 4);
    if (now != list)
        return 0;
    memcpy(&now, at(list), 4);
    memcpy(&count, at(list + 4u), 2);
    return now == table && count == n && !memcmp(at(table), bone, n * 4);
}

/* 1 for 2D that covers the whole width and has no texture (bars, fades, dimmers, the stage's masks): it stays full. */
static inline int hppoa_view_full_width(float x0, float x1, int textured)
{
    float lo = x0 < x1 ? x0 : x1, hi = x0 < x1 ? x1 : x0;
    return !textured && lo <= 0.5f && hi >= 639.5f;
}

/* 1 for one of the parchment bars of the menus and the loading screen (0..73 and 407..480): they go the full width on
 * every screen, the picture between them stays in the middle. The inventory's grow to 81 while they slide in. */
static inline int hppoa_view_parchment(float x0, float x1, float y0, float y1)
{
    return x0 <= 0.5f && x1 >= 639.5f && y1 - y0 > 72.5f && y1 - y0 < 81.5f && (y0 <= 0.5f || y1 >= 479.5f);
}

/* The colour the title clears the picture to, at a wide shape: black under a loading screen, whose sides would show the
 * level's own (the title's screen covers it). since: frames since a parchment bar was drawn over a level's screen. */
static inline uint32_t hppoa_view_clear_colour(uint32_t colour, uint32_t screen, unsigned since)
{
    return screen == 10 || since <= 2 ? 0xFF000000u : colour;
}

/* 1 for one of the black bars above and below a cutscene, which Apt draws with a texture: full width, short, at the top
 * or bottom edge, on a screen that shows the world ([0x394FA4]: 7 pre_ig, 8 ig, 11 widescreen; not the menus'). */
static inline int hppoa_view_bar(float x0, float x1, float y0, float y1, uint32_t screen)
{
    return (screen == 7 || screen == 8 || screen == 11) && x0 <= 0.5f && x1 >= 639.5f && y1 - y0 <= 128.0f &&
           (y0 <= 2.0f || y1 >= 478.0f);
}

/* 1 for a viewport that is not the target's whole width (the map's window). */
static inline int hppoa_view_inset(int x, int w, int target_w) { return x > 0 || w < target_w; }

/* Such a viewport in the 4:3 middle (pixels). */
static inline void hppoa_view_squeeze(int *x, int *w, int target_w, float wide)
{
    float mid = (float)target_w * 0.5f;
    int left = (int)(mid + ((float)*x - mid) / wide + 0.5f);
    int right = (int)(mid + ((float)(*x + *w) - mid) / wide + 0.5f);
    *x = left;
    *w = right - left;
}

/* Words changed for one call and put back after it, last first. */
enum { HPPOA_PATCH_MAX = 16 };
typedef struct { volatile uint32_t *at[HPPOA_PATCH_MAX]; uint32_t was[HPPOA_PATCH_MAX]; int n; } HppoaPatches;

static inline int hppoa_patch(HppoaPatches *p, volatile uint32_t *at, uint32_t value)
{
    if (p->n >= HPPOA_PATCH_MAX)
        return 0;   /* no room to remember it: not changed */
    p->at[p->n] = at;
    p->was[p->n++] = *at;
    *at = value;
    return 1;
}

static inline void hppoa_unpatch(HppoaPatches *p)
{
    while (p->n > 0) {
        p->n--;
        *p->at[p->n] = p->was[p->n];
    }
}

/* Skip Cutscenes (tweaks.c). A press of Start or Back in a story scene makes the host stop waiting for the display: the
 * game runs its own steps, the same ones, as fast as the host can. The scene ends where it would have ended, after the
 * same steps, so nothing after it differs from a scene that was watched.
 * A scene is a cutscene (the manager 0x365EA8's active object, +0x8C) or a level script with the bars up (screen
 * widescreen, 11, no cutscene object); only on the play screens (ig 8, widescreen 11) and not paused. */
enum { HPPOA_SCREEN_IG = 8, HPPOA_SCREEN_BARS = 11, HPPOA_SKIP_BUTTONS = 0x0030 /* Start, Back */,
       HPPOA_SKIP_SHOW_US = 36000, HPPOA_SKIP_MAX_MS = 600000,
       HPPOA_SKIP_LATE_MS = 200 };
typedef struct { uint32_t screen, paused, cut, name /* a hash of its package name */, cut_ms, game_ms; } HppoaScene;
typedef struct { int on, left_out, in_scene; uint32_t since_ms /* game time a scene was first seen */, held, hidden; uint64_t shown_us; HppoaScene at; } HppoaSkip;

static inline int hppoa_scene_skippable(const HppoaScene *s)
{
    if (s->paused)
        return 0;
    return s->screen == HPPOA_SCREEN_BARS || (s->screen == HPPOA_SCREEN_IG && s->cut != 0);
}

/* One pad poll: the buttons the game gets. A press that starts the skip is hidden from the game until it is let go
 * (Start would pause, Back would open the inventory once the scene is over). The settings menu's chord guard
 * (xbox_pad.h) hands Start and Back on up to 120 ms late: one that first shows in a scene's first HPPOA_SKIP_LATE_MS was
 * pressed in play and skips nothing. */
static inline uint32_t hppoa_skip_press(HppoaSkip *k, int enabled, const HppoaScene *now, uint32_t buttons)
{
    uint32_t down = buttons & HPPOA_SKIP_BUTTONS, fresh = down & ~k->held;
    k->held = down;
    k->hidden &= down;
    if (hppoa_scene_skippable(now) && !k->in_scene)
        k->since_ms = now->game_ms;
    k->in_scene = hppoa_scene_skippable(now);
    if (enabled && fresh && (k->on || (k->in_scene && now->game_ms - k->since_ms >= HPPOA_SKIP_LATE_MS))) {
        if (!k->on) {
            k->on = 1;
            k->at = *now;
        }
        k->hidden |= fresh;
    }
    return buttons & ~k->hidden;
}

/* Once a game tick: 1 = the scene the press was for is over (told once). The next scene needs a press of its own. The
 * pool may give the next cutscene the same object, so the package name and the cutscene's own time count too. */
static inline int hppoa_skip_ended(HppoaSkip *k, const HppoaScene *now)
{
    if (!k->on)
        return 0;
    if (hppoa_scene_skippable(now) && now->cut == k->at.cut && now->name == k->at.name &&
        now->cut_ms >= k->at.cut_ms && now->game_ms - k->at.game_ms < HPPOA_SKIP_MAX_MS) {
        k->at.cut_ms = now->cut_ms;
        return 0;
    }
    k->on = 0;
    return 1;
}

/* D3D Swap (flags) at the host's time now_us while skipping: 1 = leave it out. A picture is shown once SHOW_US have
 * passed, however long a step takes; the frame's second Swap (4) goes with its first. SHOW_US is more than the 33.3 ms
 * a picture takes on the display: with less, each one waits for the one before, the waits add up until every step is
 * due, and the scene runs at its normal speed. */
static inline int hppoa_skip_present(HppoaSkip *k, uint32_t flags, uint64_t now_us)
{
    if (hppoa_swap_is_frame(flags)) {
        k->left_out = k->on && now_us - k->shown_us < HPPOA_SKIP_SHOW_US;
        if (!k->left_out)
            k->shown_us = now_us;
    }
    return k->left_out;
}

/* The first letter of the button a list "ms:button:hold,…" holds down at this time, 0 for none. */
static inline int hppoa_menu_press(const char *p, uint32_t now)
{
    while (*p) {
        char *end;
        unsigned long at = strtoul(p, &end, 10), hold;
        int button;
        if (*end != ':')
            return 0;
        button = end[1];
        if (!(p = strchr(end + 1, ':')))
            return 0;
        hold = strtoul(p + 1, &end, 10);
        if (now >= at && now - at < hold)
            return button;
        p = *end == ',' ? end + 1 : "";
    }
    return 0;
}

/* ---- the sound guard (sound_guard.c) ------------------------------------------------------------------------- */

/* The most bytes one decode step reads: want samples, packet left in the packet, over of them decoded already. A block is
 * 28 samples in 15 bytes, or 61 when it is stored raw. */
static inline uint32_t hppoa_sound_step_bytes(int32_t want, int32_t packet, int32_t over)
{
    int32_t n = (want < packet ? want : packet) - over;
    return n > 0 ? ((uint32_t)n + 27u) / 28u * 61u : 0;
}

/* 1 when a block of 15 bytes at this address is in the console's 64 MB, in either view. The step's end is not tested, so no
 * sound that plays today is judged by a length that is an upper bound. */
static inline int hppoa_sound_source_ok(uint32_t at)
{
    return (at >= 0x00010000u && at <= 0x04000000u - 15u) || (at >= 0x80000000u && at <= 0x84000000u - 15u);
}

/* The music library's gate (music_gate.c). service: timer functions that run now, on any thread; own: on this thread;
 * calls: calls of the game that run now. */
static inline int hppoa_music_call_waits(int service, int own) { return service > 0 && own == 0; }
static inline int hppoa_music_service_may_run(int calls) { return calls == 0; }

#endif
