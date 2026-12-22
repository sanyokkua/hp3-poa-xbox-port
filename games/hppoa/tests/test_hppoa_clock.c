/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The step lock's rules (hppoa_logic.h, clock.c): which reads get the lock's time, which presents are frames, the
 * load tick rule, the 100 Hz counters, the wait-loop polls and the seed values. */
#include <stdio.h>
#include "hppoa_logic.h"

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
        HppoaTickRule r = { 0, 0 };
        CHECK(!hppoa_load_tick(&r, 0));
        CHECK(hppoa_load_tick(&r, 0));
        CHECK(!hppoa_load_tick(&r, 1));
        CHECK(!hppoa_load_tick(&r, 3));
        CHECK(hppoa_load_tick(&r, 3));
        CHECK(hppoa_load_tick(&r, 3));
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

    /* wait-loop polls: the second poll of a site in one pass advances, a new pass or another site starts over, the
     * main frame's dispatch never advances and breaks a run */
    {
        HppoaSpin s = { 0, 0, 0 };
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 1));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 1));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 1));
        CHECK(s.n == 3);
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 2));    /* a tick or a present between */
        CHECK(!hppoa_spin_poll(&s, 0x13A0B8u, 2));   /* another site */
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 2));
        CHECK(!hppoa_spin_poll(&s, HPPOA_MAIN_DISPATCH, 2));
        CHECK(!hppoa_spin_poll(&s, HPPOA_MAIN_DISPATCH, 2));
        CHECK(!hppoa_spin_poll(&s, 0x61215u, 2));
        CHECK(hppoa_spin_poll(&s, 0x61215u, 2));
    }

    /* load sync: a worker counts as busy unless idle in its wait with nothing queued; unstarted slots never */
    CHECK(!hppoa_worker_busy(1, 1, 0, 0));
    CHECK(hppoa_worker_busy(1, 0, 0, 0x80001000u));
    CHECK(hppoa_worker_busy(1, 1, 1, 0));
    CHECK(hppoa_worker_busy(1, 0, 0, 0));              /* the callback runs after the request is cleared */
    CHECK(!hppoa_worker_busy(0, 0, 3, 0));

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

    if (fails)
        return 1;
    printf("hppoa clock ok\n");
    return 0;
}
