/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The step lock's rules (hppoa_logic.h, clock.c): which reads get the lock's time, which presents are frames, the
 * load tick rule, the 100 Hz counters, the wait-loop polls and the seed values. */
#include <stdio.h>
#include <string.h>
#include "../../../engine/src/common/steplock_logic.h"
#include "hppoa_logic.h"
#define FRAME hppoa_frame_units(0)   /* the game's own frame: two vblanks */

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

/* The game clock's tick 0x1A7450 in real-time mode: dt = ms(Q) - origin - game, floor 33, cap 100 (unsigned, so a
 * negative dt is the cap; then the origin is rebased unless game ms was 0). */
typedef struct { uint32_t game, origin; } Clock;
static uint32_t tick(Clock *c, uint32_t ms)
{
    uint32_t dt = ms - c->origin - c->game, step = dt;
    if (step < 33u)
        step = 33u;
    if (step > 100u) {
        step = 100u;
        if (c->game)
            c->origin = ms - (c->game + 100u);
    }
    c->game += step;
    return step;
}

/* lock ms after v vblanks (1001/60 ms each), rounded down as the QPC / 733,333 division does */
static uint32_t vb_ms(uint64_t v) { return (uint32_t)(v * 1001u / 60u); }

int main(void)
{
    /* QPC: the wrapper's two reads only */
    CHECK(hppoa_qpc_locked(0x001A7629u));
    CHECK(hppoa_qpc_locked(0x001A763Du));
    CHECK(!hppoa_qpc_locked(0x00271157u));   /* D3D perf path */
    CHECK(!hppoa_qpc_locked(0x001A747Cu));   /* the wrapper's own return to the tick, not a QPC return */
    CHECK(!hppoa_qpc_locked(0));

    /* Swap: Swap(2) and Swap(0) present; Swap(4) only starts the next frame */
    CHECK(hppoa_swap_is_frame(0));
    CHECK(hppoa_swap_is_frame(1));
    CHECK(hppoa_swap_is_frame(2));
    CHECK(hppoa_swap_is_frame(3));
    CHECK(hppoa_swap_is_frame(5));
    CHECK(hppoa_swap_is_frame(6));
    CHECK(!hppoa_swap_is_frame(4));
    CHECK(!hppoa_swap_is_frame(8));

    /* GetTickCount: the Tb sound sites (all ten), not the audio worker, its start or the XAPI timer */
    {
        static const uint32_t tb[] = { 0x15B58Fu, 0x15BAFFu, 0x15E360u, 0x162694u, 0x162895u, 0x163883u, 0x16389Fu,
                                       0x163B99u, 0x163EA1u, 0x164AE4u };
        static const uint32_t host[] = { 0x14EA4Fu, 0x14EE2Fu, 0x222BDCu, 0x222BF7u, 0x222CD8u, 0, 0x15B58Eu };
        unsigned k;
        for (k = 0; k < sizeof tb / sizeof tb[0]; k++)
            CHECK(hppoa_tick_count_locked(tb[k]));
        for (k = 0; k < sizeof host / sizeof host[0]; k++)
            CHECK(!hppoa_tick_count_locked(host[k]));
    }

    /* load tick rule: the first tick is no load tick; a tick after a present is none; two ticks in a row are */
    {
        HppoaTickRule r = { 0, 0, 0 };
        CHECK(!hppoa_load_tick(&r, 0, 0, FRAME));
        CHECK(hppoa_load_tick(&r, 0, 0, FRAME));
        CHECK(!hppoa_load_tick(&r, 1, 0, FRAME));
        CHECK(!hppoa_load_tick(&r, 3, 0, FRAME));
        CHECK(hppoa_load_tick(&r, 3, 0, FRAME));
        CHECK(hppoa_load_tick(&r, 3, 0, FRAME));
    }
    /* ... and it counts what wait polls added since the tick before: less than a frame still gets the frame (the lock
     * ends on the tick before + one frame either way), a frame or more already was the frame */
    {
        HppoaTickRule r = { 0, 0, 0 };
        uint64_t t = 100000;
        CHECK(!hppoa_load_tick(&r, 5, t, FRAME));
        hppoa_tick_done(&r, t);
        CHECK(hppoa_load_tick(&r, 5, t + 600, FRAME));      /* one 100 Hz poll: still a frame short */
        hppoa_tick_done(&r, t + FRAME);
        t += FRAME;
        CHECK(hppoa_load_tick(&r, 5, t + FRAME - 1, FRAME));
        hppoa_tick_done(&r, t + FRAME);
        t += FRAME;
        CHECK(!hppoa_load_tick(&r, 5, t + FRAME, FRAME));   /* the polls took the frame */
        hppoa_tick_done(&r, t + FRAME);
        t += FRAME;
        CHECK(!hppoa_load_tick(&r, 5, t + 9 * 600, FRAME));
        hppoa_tick_done(&r, t + 9 * 600);
        CHECK(!hppoa_load_tick(&r, 6, t + 9 * 600, FRAME));            /* a present between: none */
    }

    /* a present that wait polls had overtaken: the lock's time is the later of the vblanks and the polls' floor. The
     * steps after it stay a frame or two long, at both rates, and never hit the cap. */
    for (int rate = 1; rate <= 2; rate++) {
        uint64_t frame = 1001u * rate, polls;
        for (polls = 0; polls <= 12; polls++) {
            uint64_t v = 60, floor_u = 0, before, now = v * 1001, to, ahead = 0;
            uint32_t clock = 0, base = (uint32_t)(now / 60), longest = 0;
            int k;
            for (k = 0; k < (int)polls; k++)
                CHECK(sl_advance(&v, &floor_u, now = (now / 600 + 1) * 600));
            before = 0;
            for (k = 0; k < 50; k++) {              /* 0: the load's last tick, after the polls and before a present */
                uint32_t t, d;
                v += k ? rate : 0;
                now = sl_units_now(v, floor_u);
                if ((to = hppoa_tick_target(before, now, frame, (int32_t)((uint32_t)(now / 60) - base - clock))) != 0) {
                    CHECK(to % 1001 == 0 && to - before >= frame && to - before < frame + 1001);
                    CHECK(sl_advance(&v, &floor_u, to));
                    v = to / 1001 > v ? to / 1001 : v;
                    now = sl_units_now(v, floor_u);
                    CHECK(now == to);
                    ahead++;
                }
                before = now;
                t = (uint32_t)(now / 60) - base;
                d = t - clock;                      /* 0x1A7450: too short gets the least step, 100 at most */
                if (d < (rate == 2 ? 33u : 16u))
                    d = rate == 2 ? 33 : 16;
                CHECK(d <= 100 || k == 0);
                longest = k && d > longest ? d : longest;   /* the first holds the polls themselves */
                clock += d > 100 ? 100 : d;
                if (d > 100)
                    base = (uint32_t)(now / 60) - clock;
            }
            CHECK(ahead <= 1);
            CHECK(longest <= (rate == 2 ? 50u : 34u));
        }
    }

    /* the rule's effect on the clock: every tick one frame (two vblanks) later gives 33/34 ms steps, never the cap;
     * with no step on spin ticks the floor runs ahead and the cap follows (the train load jump) */
    {
        Clock c = { 0, 0 };
        uint64_t v = 2;
        int k, n33 = 0, n34 = 0, other = 0;
        uint32_t sum = 0;
        tick(&c, vb_ms(v));
        for (k = 0; k < 3000; k++) {
            uint32_t s;
            v += 2;
            s = tick(&c, vb_ms(v));
            n33 += s == 33;
            n34 += s == 34;
            other += s != 33 && s != 34;
            sum += s;
        }
        CHECK(other == 0);
        CHECK(n33 > 0 && n34 > 0);
        CHECK(sum == vb_ms(v) - vb_ms(2));   /* the game's ms are the lock's ms */
    }
    {
        Clock c = { 0, 0 };
        uint32_t s1, s2;
        tick(&c, 1000);
        tick(&c, 1033);
        s1 = tick(&c, 1033);   /* a spin tick, the counter frozen: the floor */
        s2 = tick(&c, 1033);   /* ahead of the counter: negative, the cap */
        CHECK(s1 == 33 && s2 == 100);
    }

    /* 100 Hz counters: continuous from their values at the take-over, wrapping as the game's increments do */
    {
        HppoaHz h = { 0, 0, 0 };
        uint32_t a, b;
        hppoa_hz_values(&h, 500, 700, 20, &a, &b);
        CHECK(a == 500 && b == 700);
        hppoa_hz_values(&h, 0, 0, 23, &a, &b);   /* the current words no longer matter */
        CHECK(a == 503 && b == 703);
        hppoa_hz_values(&h, 0, 0, 1023, &a, &b);
        CHECK(a == 1503 && b == 1703);
        h.based = 0;
        hppoa_hz_values(&h, 0xFFFFFFFFu, 0, 5, &a, &b);
        hppoa_hz_values(&h, 0, 0, 6, &a, &b);
        CHECK(a == 0 && b == 1);
    }

    /* wait-loop polls: the second poll of a site from the same frame in one pass advances, a new pass or another site
     * starts over, the main frame's dispatch never advances and breaks a run */
    {
        HppoaSpin s;
        memset(&s, 0, sizeof s);
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 1));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 1));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 1));
        CHECK(s.n == 3);
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 2));    /* a tick or a present between */
        CHECK(!hppoa_spin_poll(&s, 0x13A0B8u, 0xF7FD00u, 2));   /* another site */
        CHECK(!hppoa_spin_poll(&s, HPPOA_MAIN_DISPATCH, 0xF7FF00u, 2));
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 2));    /* the main dispatch ended the round */
        CHECK(hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 2));
    }
    /* a loop through two sites (A,B,A,B,...) moves once a round, not never and not twice */
    {
        HppoaSpin s;
        int k, moves = 0;
        memset(&s, 0, sizeof s);
        for (k = 0; k < 10; k++) {
            moves += hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 7);
            moves += hppoa_spin_poll(&s, 0x683E8u, 0xF7FD80u, 7);
        }
        CHECK(moves == 9);
    }
    /* straight-line calls: the same site twice from different frames (a function called from two places) is no loop;
     * different sites once each are none either */
    {
        HppoaSpin s;
        memset(&s, 0, sizeof s);
        CHECK(!hppoa_spin_poll(&s, 0x135AB6u, 0xF7FC00u, 3));
        CHECK(!hppoa_spin_poll(&s, 0x135AB6u, 0xF7FB40u, 3));
        CHECK(!hppoa_spin_poll(&s, 0x1AAAACu, 0xF7FC00u, 3));
        CHECK(!hppoa_spin_poll(&s, 0x13A0B8u, 0xF7FC00u, 3));
    }
    /* the archive request wait never moves the lock and leaves the round of the loop around it as it is */
    {
        HppoaSpin s;
        memset(&s, 0, sizeof s);
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 4));
        CHECK(!hppoa_spin_poll(&s, HPPOA_ARCHIVE_WAIT, 0xF7FA00u, 4));
        CHECK(!hppoa_spin_poll(&s, HPPOA_ARCHIVE_WAIT, 0xF7FA00u, 4));
        CHECK(!hppoa_spin_poll(&s, HPPOA_ARCHIVE_WAIT, 0xF7FA00u, 4));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 4));
        CHECK(!hppoa_spin_poll(&s, HPPOA_ARCHIVE_WAIT, 0xF7FA00u, 4));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 0xF7FE00u, 4));
    }
    /* more frames than keys: the oldest is forgotten, the newest still found */
    {
        HppoaSpin s;
        uint32_t k;
        memset(&s, 0, sizeof s);
        for (k = 0; k < HPPOA_SPIN_KEYS + 2; k++)
            CHECK(!hppoa_spin_poll(&s, 0x100000u + k, 0xF7F000u, 5));
        CHECK(hppoa_spin_poll(&s, 0x100000u + HPPOA_SPIN_KEYS + 1, 0xF7F000u, 5));
        CHECK(!hppoa_spin_poll(&s, 0x100000u, 0xF7F000u, 5));
    }

    /* load sync: a worker counts as busy unless idle in its wait with nothing queued; unstarted slots never */
    CHECK(!hppoa_worker_busy(1, 1, 0, 0));
    CHECK(hppoa_worker_busy(1, 0, 0, 0x80001000u));
    CHECK(hppoa_worker_busy(1, 1, 1, 0));
    CHECK(hppoa_worker_busy(1, 0, 0, 0));              /* the callback runs after the request is cleared */
    CHECK(!hppoa_worker_busy(0, 0, 3, 0));

    /* the load sync's gate: open while the game thread waits for every worker, or in a read wait for this slot's
     * request (or any slot's); closed otherwise */
    CHECK(hppoa_gate_open(1, -1, 3));
    CHECK(hppoa_gate_open(1, 5, 3));
    CHECK(hppoa_gate_open(0, 3, 3));
    CHECK(!hppoa_gate_open(0, 5, 3));
    CHECK(!hppoa_gate_open(0, -1, 0));
    CHECK(hppoa_gate_open(0, HPPOA_WAIT_ALL, 0));      /* a read wait that names no slot */
    CHECK(hppoa_gate_open(0, HPPOA_WAIT_ALL, 31));

    /* the ticks getter off the game thread: the lock's count on the game thread's offsets, once it took over */
    {
        HppoaHz h = { 0, 0, 0 };
        uint32_t a, b;
        CHECK(hppoa_hz_read(&h, 1234, 50) == 1234);
        hppoa_hz_values(&h, 500, 700, 20, &a, &b);
        CHECK(hppoa_hz_read(&h, 500, 20) == 500);
        CHECK(hppoa_hz_read(&h, 500, 27) == 507);   /* the game thread has not written 507 yet: no stale value */
    }

    /* the audio worker's rounds: one due per 100 Hz count of the lock since the take-over; the next one runs only
     * at a lock-free point of the game thread and only once due */
    CHECK(hppoa_audio_due(7, 1000, 1000) == 7);
    CHECK(hppoa_audio_due(7, 1000, 1599) == 7);
    CHECK(hppoa_audio_due(7, 1000, 1600) == 8);
    CHECK(hppoa_audio_due(7, 1000, 1000 + 60000) == 107);   /* a second: 100 rounds */
    CHECK(hppoa_audio_go(1, 7, 8));
    CHECK(!hppoa_audio_go(1, 8, 8));       /* not due yet: it waits for the lock */
    CHECK(!hppoa_audio_go(0, 7, 8));       /* due, but the game thread is not waiting */

    /* chapter start: periodic services run at the next dispatch, delayed ones keep their deadline */
    CHECK(hppoa_rebase_due(1002, 3, 1000) == 1000);
    CHECK(hppoa_rebase_due(1003, 3, 1000) == 1000);
    CHECK(hppoa_rebase_due(1000, 1, 1000) == 1000);
    CHECK(hppoa_rebase_due(998, 1, 1000) == 1000);      /* overdue */
    CHECK(hppoa_rebase_due(1150, 10, 1000) == 1150);    /* a delay longer than its period */
    CHECK(hppoa_rebase_due(5, 3, 0xFFFFFFFEu) == 5);   /* across the wrap: due 7 later, longer than its period */
    CHECK(hppoa_rebase_due(1, 3, 0xFFFFFFFEu) == 0xFFFFFFFEu);

    /* seeds: fixed per value, different per value, Park-Miller's stored word unmasks into [1, 2^31 - 2] */
    {
        HppoaSeeds a, b, c;
        uint32_t seeds[] = { 0, 1, 0x1234, 0x7FFFFFFEu, 0xFFFFFFFFu }, k, pm;
        hppoa_seed_values(0x1234, &a);
        hppoa_seed_values(0x1234, &b);
        hppoa_seed_values(0x1235, &c);
        CHECK(a.crt == b.crt && a.park_miller == b.park_miller && a.tb == b.tb && a.mt_seed == b.mt_seed &&
              a.particle == b.particle);
        CHECK(a.crt != c.crt && a.tb != c.tb && a.mt_seed != c.mt_seed);
        for (k = 0; k < sizeof seeds / sizeof seeds[0]; k++) {
            hppoa_seed_values(seeds[k], &a);
            pm = a.park_miller ^ 0x075BD924u;
            CHECK(pm >= 1u && pm <= 0x7FFFFFFEu);
        }
    }

    /* the twister's seed as 0x194760 writes it */
    {
        static uint32_t w[624];
        hppoa_mt_fill(0x1104, w);
        CHECK(w[0] == 0x1105u);
        CHECK(w[1] == 0x1105u * 0x10DCDu);
        CHECK(w[623] == w[622] * 0x10DCDu);
    }

    /* state hash: pointer-like words are left out, others count */
    {
        uint32_t a[3] = { 0x3F800000u, 0x00123450u, 7 }, b[3] = { 0x3F800000u, 0x00234560u, 7 },
                 c[3] = { 0x3F800001u, 0x00123450u, 7 };
        CHECK(hppoa_state_hash(2166136261u, a, 3) == hppoa_state_hash(2166136261u, b, 3));
        CHECK(hppoa_state_hash(2166136261u, a, 3) != hppoa_state_hash(2166136261u, c, 3));
        b[1] = 0x821FE220u;   /* the same pointer through the 0x80000000 view */
        CHECK(hppoa_state_hash(2166136261u, a, 3) == hppoa_state_hash(2166136261u, b, 3));
        b[1] = 0x00234560u;
        CHECK(hppoa_words_hash(2166136261u, a, 3) != hppoa_words_hash(2166136261u, b, 3));   /* every word counts */
    }

    /* 60 fps: one vblank a present instead of two, the clock's floor below it; off gives the game's own values back */
    CHECK(hppoa_fps60_present(0x80000002u, 1) == 0x80000001u && hppoa_fps60_present(0x80000001u, 1) == 0x80000001u);
    CHECK(hppoa_fps60_present(0x80000001u, 0) == 0x80000002u && hppoa_fps60_present(0x80000002u, 0) == 0x80000002u);
    CHECK(hppoa_fps60_present(0, 1) == 0 && hppoa_fps60_present(0x80000000u, 1) == 0x80000000u);   /* not the game's: left */
    CHECK(hppoa_fps60_floor(33, 1) == 16 && hppoa_fps60_floor(16, 0) == 33);
    CHECK(hppoa_fps60_fixed(25, 6, 1) + hppoa_fps60_fixed(25, 7, 1) == 25);     /* the pause menu */
    CHECK(hppoa_fps60_fixed(20, 6, 1) == 10 && hppoa_fps60_fixed(20, 7, 1) == 10);   /* slow motion */
    CHECK(hppoa_fps60_fixed(25, 7, 0) == 25 && hppoa_fps60_fixed(0, 7, 1) == 0 && hppoa_fps60_fixed(10001, 7, 1) == 10001);
    CHECK(hppoa_fps60_floor(33, 0) == 33 && hppoa_fps60_floor(16, 1) == 16 && hppoa_fps60_floor(0, 1) == 0);
    CHECK(hppoa_frame_units(0) == 2 * 1001 && hppoa_frame_units(1) == 1001);
    {   /* the load tick rule with a frame of one vblank: a wait loop that moved the lock by one was the frame */
        HppoaTickRule r = { 1, 5, 1000 };
        CHECK(!hppoa_load_tick(&r, 5, 1000 + 1001, hppoa_frame_units(1)));
        CHECK(hppoa_load_tick(&r, 5, 1000 + 1001, hppoa_frame_units(0)));
    }

    if (fails)
        return 1;
    printf("hppoa clock ok\n");
    return 0;
}
