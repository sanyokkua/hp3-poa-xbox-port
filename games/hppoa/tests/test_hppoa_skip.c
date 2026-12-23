/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * Skip Cutscenes (hppoa_logic.h): which press starts it, what the game sees of the press, where it ends, and which
 * presents are left out meanwhile. */
#include <stdio.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

enum { START = 0x10, BACK = 0x20, A = 0x1000 };
static const HppoaScene PLAY = {8, 0, 0, 0, 0, 1000}, CUT = {8, 0, 0x8220B2E8u, 0xAAAA, 500, 1000},
                        LATER = {8, 0, 0x8220B2E8u, 0xAAAA, 900, 1400}, BARS = {11, 0, 0, 0, 0, 1000};
#define IN_SCENE { .in_scene = 1 }   /* the scene has been on since game time 0 */

static void test_where(void)
{
    HppoaScene s = CUT;
    CHECK(hppoa_scene_skippable(&CUT));
    CHECK(hppoa_scene_skippable(&BARS));          /* a scripted scene with the bars up, no cutscene object */
    CHECK(!hppoa_scene_skippable(&PLAY));
    s.screen = 11;
    CHECK(hppoa_scene_skippable(&s));
    s.paused = 1;
    CHECK(!hppoa_scene_skippable(&s));
    s = CUT;
    s.screen = 6;                                 /* the front end */
    CHECK(!hppoa_scene_skippable(&s));
    s.screen = 10;                                /* loading */
    CHECK(!hppoa_scene_skippable(&s));
}

static void test_press(void)
{
    HppoaSkip k = IN_SCENE;
    CHECK(hppoa_skip_press(&k, 0, &CUT, START) == START && !k.on);          /* the row is off: the game gets it */
    k = (HppoaSkip)IN_SCENE;
    CHECK(hppoa_skip_press(&k, 1, &PLAY, START) == START && !k.on);         /* in play Start pauses */
    CHECK(hppoa_skip_press(&k, 1, &CUT, START) == START && !k.on);          /* still that press: a scene began under it */
    CHECK(hppoa_skip_press(&k, 1, &LATER, 0) == 0 && !k.on);
    CHECK(hppoa_skip_press(&k, 1, &LATER, A) == A && !k.on);                  /* any other button is the game's */
    CHECK(hppoa_skip_press(&k, 1, &LATER, A | BACK) == A && k.on);            /* a new press: hidden, the rest stays */
    CHECK(hppoa_skip_press(&k, 1, &LATER, BACK) == 0 && k.on);                /* hidden while held */
    k.on = 0;                                                               /* the scene ended under the held button */
    CHECK(hppoa_skip_press(&k, 1, &PLAY, BACK) == 0 && !k.on);              /* the inventory does not open */
    CHECK(hppoa_skip_press(&k, 1, &LATER, BACK) == 0 && !k.on);               /* and the next scene is not skipped by it */
    CHECK(hppoa_skip_press(&k, 1, &PLAY, 0) == 0);
    CHECK(hppoa_skip_press(&k, 1, &PLAY, BACK) == BACK);                    /* released once: the game's again */
}

/* The settings menu's chord guard (xbox_pad.h) gives the game Start or Back up to 120 ms late: a press made in play, just
 * before a scene, first shows inside it and must not skip it. */
static void test_late_press(void)
{
    HppoaSkip k = {0};
    HppoaScene s = CUT;
    unsigned t;
    CHECK(hppoa_skip_press(&k, 1, &PLAY, 0) == 0);
    for (t = 0; t < 120; t += 33) {
        s.game_ms = 1033 + t;
        CHECK(hppoa_skip_press(&k, 1, &s, 0) == 0);
    }
    s.game_ms = 1033 + 120;
    CHECK(hppoa_skip_press(&k, 1, &s, START) == START && !k.on);
    s.game_ms = 1033 + 900;
    CHECK(hppoa_skip_press(&k, 1, &s, START) == START && !k.on);            /* still that press */
    CHECK(hppoa_skip_press(&k, 1, &s, 0) == 0);
    CHECK(hppoa_skip_press(&k, 1, &s, START) == 0 && k.on);                 /* a press of its own */
}

static void test_end(void)
{
    HppoaSkip k = IN_SCENE;
    HppoaScene s = CUT;
    hppoa_skip_press(&k, 1, &CUT, START);
    s.cut_ms = 533;
    CHECK(!hppoa_skip_ended(&k, &s) && k.on);
    s.screen = 11;                                /* the bars come up inside the cutscene: the same one */
    CHECK(!hppoa_skip_ended(&k, &s) && k.on);
    s.cut = 0;                                    /* its end, the bars still up */
    CHECK(hppoa_skip_ended(&k, &s) && !k.on);
    CHECK(!hppoa_skip_ended(&k, &s));             /* told once */

    k = (HppoaSkip)IN_SCENE;                    /* a queued cutscene in another object */
    hppoa_skip_press(&k, 1, &CUT, START);
    s = CUT;
    s.cut = 0x8220C000u;
    CHECK(hppoa_skip_ended(&k, &s));

    k = (HppoaSkip)IN_SCENE;                    /* the pool gave the next one the same object: another package */
    hppoa_skip_press(&k, 1, &CUT, START);
    s = CUT;
    s.name = 0xBBBB;
    CHECK(hppoa_skip_ended(&k, &s));

    k = (HppoaSkip)IN_SCENE;                    /* the same package again: its time went back */
    hppoa_skip_press(&k, 1, &CUT, START);
    s = CUT;
    s.cut_ms = 9000;
    CHECK(!hppoa_skip_ended(&k, &s));
    s.cut_ms = 0;
    CHECK(hppoa_skip_ended(&k, &s));

    k = (HppoaSkip)IN_SCENE;                    /* a scripted scene: ends with the bars, or where a cutscene starts */
    hppoa_skip_press(&k, 1, &BARS, START);
    CHECK(!hppoa_skip_ended(&k, &BARS));
    s = BARS;
    s.cut = CUT.cut;
    CHECK(hppoa_skip_ended(&k, &s));
    k = (HppoaSkip)IN_SCENE;
    hppoa_skip_press(&k, 1, &BARS, START);
    CHECK(hppoa_skip_ended(&k, &PLAY));

    k = (HppoaSkip)IN_SCENE;                    /* a loading screen, a pause */
    hppoa_skip_press(&k, 1, &CUT, START);
    s = CUT;
    s.screen = 10;
    CHECK(hppoa_skip_ended(&k, &s));

    k = (HppoaSkip)IN_SCENE;                    /* a scene that never ends does not keep the player */
    hppoa_skip_press(&k, 1, &CUT, START);
    s = CUT;
    s.game_ms = CUT.game_ms + HPPOA_SKIP_MAX_MS - 1;
    CHECK(!hppoa_skip_ended(&k, &s));
    s.game_ms++;
    CHECK(hppoa_skip_ended(&k, &s));
}

/* Four host seconds of steps of step_us, a shown picture waiting for its display slot 33.3 ms after the one before.
 * Pictures and steps a second. (The game's waits come a step later and add up: this model does not show that.) */
static int shown_a_second(uint64_t step_us, int *steps)
{
    HppoaSkip k = { .on = 1 };
    uint64_t t = 5000000, slot = 0;
    int shown = 0, n;
    for (n = 0; t < 9000000; n++) {
        int out;
        t += step_us;
        out = hppoa_skip_present(&k, 2, t);
        CHECK(hppoa_skip_present(&k, 4, t) == out);                        /* the frame's second Swap goes with it */
        if (!out) {
            slot = slot + 33333 > t ? slot + 33333 : t;
            t = slot;
            shown++;
        }
    }
    *steps = n / 4;
    return shown / 4;
}

static void test_presents(void)
{
    HppoaSkip k = IN_SCENE;
    int n, steps;
    CHECK(!hppoa_skip_present(&k, 2, 1) && !hppoa_skip_present(&k, 4, 2));  /* not skipping: every present */
    CHECK(HPPOA_SKIP_SHOW_US > 33334);                                      /* a measured 30000 ended the fast run */
    n = shown_a_second(4000, &steps);                                       /* light steps: a steady picture, */
    CHECK(n >= 25 && n <= 30 && steps >= 230);                              /* and the scene still runs fast */
    n = shown_a_second(10000, &steps);                                      /* heavy ones too, not one step in eight */
    CHECK(n >= 24 && n <= 30 && steps >= 90);
    n = shown_a_second(50000, &steps);                                      /* slower than that: every step */
    CHECK(n == 20);
    k.on = 1;
    CHECK(!hppoa_skip_present(&k, 2, 1000000));
    CHECK(hppoa_skip_present(&k, 2, 1001000));
    k.on = 0;                                                               /* the end between the two Swaps of a frame */
    CHECK(hppoa_skip_present(&k, 4, 1001100) == 1);
    CHECK(!hppoa_skip_present(&k, 2, 1002000) && !hppoa_skip_present(&k, 4, 1002100));
}

int main(void)
{
    test_where();
    test_press();
    test_late_press();
    test_end();
    test_presents();
    if (fails)
        return 1;
    printf("hppoa skip ok\n");
    return 0;
}
