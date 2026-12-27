/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * music_gate.c -- the interactive music library's own guard, made to work here. The library counts who is inside it
 * (0x3C82BC); a call that finds somebody inside returns and has done nothing. On the console that cannot happen to the
 * game: the timer function 0x22C5E0 runs on the sound thread, above the game's threads, and is through before they go on.
 * Here the guest lock goes from thread to thread in turn, also in the middle of that function. Then the release of the
 * menu's music (0x22AA40) did nothing, the game freed the music's memory, and the sound stream in it went on playing
 * what was written there next. So: a call waits until the timer function is through, and the timer function skips its
 * turn while a call runs, as the original does.
 *
 * All state is written under the guest lock only. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <time.h>
#include "recomp_funcs.h"
#include "hppoa_logic.h"
#include "music_gate.h"

extern void recomp_spin_yield(void);   /* gives the guest lock away once */

static volatile int s_service, s_calls;
static _Thread_local int t_service;

void hppoa_music_service(void (*gen)(void))
{
    if (!hppoa_music_service_may_run(s_calls)) {
        esp += 4;                      /* cdecl: the original's own way out, nothing done */
        return;
    }
    s_service++;
    t_service++;
    gen();
    t_service--;
    s_service--;
}

void hppoa_music_call(void (*gen)(void))
{
    if (hppoa_music_call_waits(s_service, t_service)) {
        uint64_t end = clock_gettime_nsec_np(CLOCK_UPTIME_RAW) + 1000000000ull;
        do
            recomp_spin_yield();
        while (hppoa_music_call_waits(s_service, t_service) && clock_gettime_nsec_np(CLOCK_UPTIME_RAW) < end);
        if (hppoa_music_call_waits(s_service, t_service))
            fprintf(stderr, "[music] the timer function was not through after 1 s; the call goes on\n");
    }
    s_calls++;
    gen();
    s_calls--;
}
