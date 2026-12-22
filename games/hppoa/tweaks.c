/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * tweaks.c -- the Tweaks rows' game side, each off by default.
 *
 * Skip Logo Movies (HPPOA_SKIP_LOGOS=1, read at start). The startup script plays the EA logo (EAC_USA) and the Warner
 * Bros. logo (wb) through Apt PlayMovie 0x1F6F0 -> the movie start 0x1AC0A0 (thiscall on the movie state 0x395054:
 * name, flag), which sets the state byte, tells the script IsMoviePlaying = "true" and creates the player
 * ([0x364120]). While the byte is set the Apt dispatcher's Movie command asks the player 0x5DE00 each pass; its
 * answer 0 ("finished") makes the dispatcher clear the byte (0x1AC100) and tell the script IsMoviePlaying = "false",
 * the same as a movie that ran to its end. For a logo the first such ask stops the player with the game's own stop
 * 0x5DC90 (the tail of the StopMovie native 0x1AC080: teardown, the player's destructor, [0x364120] cleared) and
 * answers 0, so the script goes on as after the logo. Intro and the front end's movies play as before.
 */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include "recomp_funcs.h"
#include "devtools.h"
#include "guest.h"
#include "hppoa_logic.h"
#include "tweaks.h"

#define ACTIVE_MAD_PLAYER_SLOT 0x00364120u

static int env_on(const char *name)
{
    const char *e = getenv(name);
    return e && *e == '1';
}

/* ---- Skip Logo Movies ---------------------------------------------------------------------------------------- */

static int s_logo_live;   /* a logo movie started with Skip Logo Movies on: stop it at the player's next ask */
static char s_logo_name[16];

static int skip_logos_on(void)
{
    static int on = -1;
    if (on < 0)
        on = env_on("HPPOA_SKIP_LOGOS");
    return on;
}

void hppoa_movie_started(uint32_t name_va, int started)
{
    const char *name;
    if (!skip_logos_on() || !started || name_va < 0x10000u)
        return;
    name = (const char *)XBOX_PTR(name_va);
    if (!hppoa_logo_movie(name) || !MEM32(ACTIVE_MAD_PLAYER_SLOT))
        return;
    snprintf(s_logo_name, sizeof s_logo_name, "%.15s", name);
    s_logo_live = 1;
}

int hppoa_movie_stop_logo(void)
{
    if (!s_logo_live)
        return 0;
    s_logo_live = 0;
    fprintf(stderr, "[logos] game %u ms: %s stopped (Skip Logo Movies)\n", MEM32(HPPOA_GAME_MS), s_logo_name);
    hppoa_guest_call(sub_0005DC90, 0x0005DC90u, 0, NULL, 0);   /* the player stop: no arguments */
    return 1;
}
