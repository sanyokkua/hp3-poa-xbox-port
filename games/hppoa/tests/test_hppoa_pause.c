/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The settings overlay's pause (hppoa_logic.h): when Start may be pressed for the game, and the press's steps. */
#include <stdio.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    HppoaPausePress p = {0};
    int k, pressed;

    /* only in play: screen ig (8), no cutscene, not paused */
    CHECK(hppoa_pause_refusal(8, 0, 0) == 0);
    CHECK(hppoa_pause_refusal(6, 0, 0) != 0);         /* the front end */
    CHECK(hppoa_pause_refusal(11, 0, 0) != 0);        /* widescreen (a cutscene's letterbox) */
    CHECK(hppoa_pause_refusal(8, 0x8220B2E8u, 0) != 0);   /* a cutscene is active */
    CHECK(hppoa_pause_refusal(8, 0, 1) != 0);         /* already paused */
    CHECK(hppoa_pause_refusal(12, 0, 0) != 0);        /* options */

    /* the press: Start held until the pause byte is set (at most HPPOA_PAUSE_HOLD_MS), then released for good */
    hppoa_pause_begin(&p, 1000);
    CHECK(hppoa_pause_step(&p, 1000, 0) == 1);
    CHECK(hppoa_pause_step(&p, 1150, 0) == 1);
    CHECK(hppoa_pause_step(&p, 1200, 1) == 0 && p.state == HPPOA_PAUSE_DONE && p.ok);   /* paused: released */
    CHECK(hppoa_pause_step(&p, 1250, 1) == 0 && p.state == HPPOA_PAUSE_IDLE);           /* idle again */

    /* the game does not pause: Start goes after the hold, then the wait gives up */
    hppoa_pause_begin(&p, 0);
    for (k = 0, pressed = 0; k < 400; k++)
        pressed += hppoa_pause_step(&p, (unsigned)k * 10u, 0);
    CHECK(pressed == HPPOA_PAUSE_HOLD_MS / 10);
    CHECK(p.state == HPPOA_PAUSE_IDLE && !p.ok && p.gave_up);

    /* pausing during the wait after the release still counts */
    hppoa_pause_begin(&p, 0);
    CHECK(hppoa_pause_step(&p, 0, 0) == 1);
    CHECK(hppoa_pause_step(&p, HPPOA_PAUSE_HOLD_MS, 0) == 0 && p.state == HPPOA_PAUSE_WAIT);
    CHECK(hppoa_pause_step(&p, HPPOA_PAUSE_HOLD_MS + 500, 1) == 0 && p.ok);

    /* the menu's wish: made when it opens, gone when it closes or once the press began; a refusal keeps it */
    {
        int wanted = 1;
        CHECK(!hppoa_pause_due(&wanted, "a cutscene is on") && wanted);    /* opened in a scene or a load */
        CHECK(hppoa_pause_due(&wanted, 0) && !wanted);                     /* play goes on under the open menu: pause */
        CHECK(!hppoa_pause_due(&wanted, 0));                               /* once */
        wanted = 0;                                                        /* closed before the game asked for the pad */
        CHECK(!hppoa_pause_due(&wanted, 0));
    }

    /* the menu closed while Start is held: released at once; later it changes nothing */
    hppoa_pause_begin(&p, 0);
    CHECK(hppoa_pause_step(&p, 0, 0) == 1);
    CHECK(hppoa_pause_cancel(&p) && hppoa_pause_step(&p, 50, 0) == 0 && !p.gave_up);
    hppoa_pause_begin(&p, 0);
    CHECK(hppoa_pause_step(&p, HPPOA_PAUSE_HOLD_MS, 0) == 0);
    CHECK(!hppoa_pause_cancel(&p) && p.state == HPPOA_PAUSE_WAIT);

    /* idle: nothing pressed */
    p.state = HPPOA_PAUSE_IDLE;
    CHECK(hppoa_pause_step(&p, 5, 0) == 0);
    if (fails)
        return 1;
    printf("hppoa pause ok\n");
    return 0;
}
