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
 *
 * Skip Cutscenes (HPPOA_SKIP_CUTSCENES, live; rules in hppoa_logic.h). The game's own skip (0x61520) ends almost no
 * scene, and forcing it (0x62170) drops the timeline's events still to come and runs the scene's "skip" script: 0.1.x
 * found the dementor scene looping after it. So the scene is not cut short: a press of Start or Back lets the game run its own
 * steps with no wait for the display (clock.c hppoa_fast), one frame in eight shown and the sound off, until the scene's
 * own end. No step is added or made longer. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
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
    if (!skip_logos_on() || !started)
        return;
    s_logo_live = 0;   /* the movie before is over, stopped by the game or not */
    if (name_va < 0x10000u)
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

/* ---- Skip Cutscenes ------------------------------------------------------------------------------------------- */

#define SCREEN_MODE 0x00394FA4u
#define PAUSED      0x00394FA0u
#define CUTSCENE    0x00365F34u   /* the cutscene manager 0x365EA8's active cutscene (+0x8C) */
#define D3D_DEVICE  0x00275FE8u

void xa2_set_mute(int on);   /* apu_xaudio2.h */
void xa2_pause(int on);      /* 0: the output runs, with its queue emptied */

/* hppoa_skip_cutscenes: defined with the row (options.cpp), -1 until read */
static HppoaSkip s_skip;
static int s_fast;           /* the host's side is on (from the tick after the press) */

static int skip_row_on(void)
{
    if (hppoa_skip_cutscenes < 0)
        hppoa_skip_cutscenes = env_on("HPPOA_SKIP_CUTSCENES");
    return hppoa_skip_cutscenes && sl_lock_on();   /* without the step lock the steps would follow the host's time */
}

static HppoaScene scene_now(void)
{
    HppoaScene s = { MEM32(SCREEN_MODE), MEM8(PAUSED), MEM32(CUTSCENE), 0, 0, MEM32(HPPOA_GAME_MS) };
    if (s.cut) {
        s.name = hppoa_scene_name(s.cut);
        s.cut_ms = MEM32(s.cut + 4);   /* the scene's own time (0x62100) */
    }
    return s;
}

void hppoa_skip_pad(uint32_t state)
{
    HppoaScene now = scene_now();   /* with the row off too: a button held since then is no press when it goes on */
    MEM16(state + 4) = (uint16_t)hppoa_skip_press(&s_skip, skip_row_on(), &now, MEM16(state + 4));
}

void hppoa_skip_tick(void)
{
    static uint32_t from;
    HppoaScene now;
    int r;
    if (!hppoa_on_game_thread() || (!s_skip.on && !s_fast))
        return;
    now = scene_now();
    hppoa_skip_ended(&s_skip, &now);
    if (!skip_row_on())
        s_skip.on = 0;                 /* the row was turned off meanwhile */
    if (s_skip.on == s_fast)
        return;
    r = hppoa_fast(s_skip.on);
    if (r < 0)
        s_skip.on = 0;                 /* not possible: the scene plays */
    if (r <= 0)
        return;
    s_fast = s_skip.on;
    if (!s_fast)
        xa2_pause(0);   /* the skip filled the queue with silence faster than it plays: kept, all later sound is ~0.1 s late */
    xa2_set_mute(s_fast);
    if (s_fast) {
        from = now.game_ms;
        fprintf(stderr, "[cutscene] game %u ms: skipping (Skip Cutscenes; screen %u, cutscene %08X)\n", now.game_ms,
                now.screen, now.cut);
    } else
        fprintf(stderr, "[cutscene] game %u ms: the scene is over after %u ms of game time (screen %u, cutscene %08X)\n",
                now.game_ms, now.game_ms - from, now.screen, now.cut);
}

int hppoa_skip_swap(uint32_t flags)
{
    if (!hppoa_on_game_thread() || (!s_fast && !s_skip.left_out) ||
        !hppoa_skip_present(&s_skip, flags, clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000))
        return 0;
    eax = MEM32(MEM32(D3D_DEVICE) + 0x2478u);   /* Swap's answer: the device's swap count */
    return 1;
}
