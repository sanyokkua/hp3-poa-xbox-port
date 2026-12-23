/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * pause.c -- the settings menu pauses the game with the game's own pause menu.
 *
 * The overlay (its own thread) only records the request (overlay_host_pause(1) on open, 0 on close). The pad poll 0x229F90 calls
 * XInputGetState 0x2C0BA6 once per connected port (the only call, return 0x22A029, the state on its stack); for port
 * 0 (handle [0x3C5C48]) the state it got is changed afterwards: Start (digital word +4, 0x0010) is down until
 * PauseGame 0x21C90 has set the pause byte [0x394FA0], at most 300 ms, then up; the byte is waited for 3 s more
 * (hppoa_logic.h). Start in play reaches PauseGame through the game's own UI script, the route a player's press takes.
 * Only in play: screen ig ([0x394FA4] 8), no active cutscene ([0x365EA8+0x8C] 0), not paused; elsewhere (front end,
 * loading, cutscenes, the game's own menus) nothing is pressed, the log says why, and the pause comes when play goes on
 * under the open menu. A menu closed before the press began asks for nothing. Closing it later leaves the game's pause
 * menu up: the player resumes from it.
 */
#define RECOMP_GENERATED_CODE 1
#include <stdatomic.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include "recomp_funcs.h"
#include "devtools.h"
#include "hppoa_logic.h"
#include "pause.h"

#define SCREEN_MODE  0x00394FA4u
#define PAUSED       0x00394FA0u
#define CUTSCENE     0x00365F34u   /* the cutscene manager 0x365EA8's active cutscene (+0x8C) */

static _Atomic int s_wanted;   /* the settings menu is open and no pause was asked for yet */
static _Atomic int s_open;     /* the settings menu is open */

void overlay_host_pause(int paused)
{
    atomic_store(&s_open, paused != 0);
    atomic_store(&s_wanted, paused != 0);
}

static unsigned now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned)(t.tv_sec * 1000u + t.tv_nsec / 1000000);
}

void hppoa_pause_pad(uint32_t state)
{
    static const char *told;
    static HppoaPausePress press;
    int wanted = atomic_load(&s_wanted), was;

    if (!wanted)
        told = NULL;
    if (press.state == HPPOA_PAUSE_IDLE && wanted) {
        const char *why = hppoa_pause_refusal(MEM32(SCREEN_MODE), MEM32(CUTSCENE), MEM8(PAUSED));
        int due = hppoa_pause_due(&wanted, why), open = 1;
        if (why && why != told)
            fprintf(stderr, "[pause] game %u ms: menu opened, the game goes on: %s (screen %u, cutscene %08X, paused "
                    "%u)\n", MEM32(HPPOA_GAME_MS), why, MEM32(SCREEN_MODE), MEM32(CUTSCENE), MEM8(PAUSED));
        told = why;
        if (due && atomic_compare_exchange_strong(&s_wanted, &open, 0)) {   /* not closed meanwhile */
            fprintf(stderr, "[pause] game %u ms: menu open in play: pressing the game's pause (Start)\n",
                    MEM32(HPPOA_GAME_MS));
            hppoa_pause_begin(&press, now_ms());
        }
    }
    if (!atomic_load(&s_open) && hppoa_pause_cancel(&press))
        fprintf(stderr, "[pause] game %u ms: the menu closed again: Start released\n", MEM32(HPPOA_GAME_MS));
    if (press.state == HPPOA_PAUSE_IDLE)
        return;
    was = press.state;
    if (hppoa_pause_step(&press, now_ms(), MEM8(PAUSED)))
        MEM16(state + 4) = (uint16_t)(MEM16(state + 4) | 0x0010u);
    if (was != HPPOA_PAUSE_DONE && press.state == HPPOA_PAUSE_DONE)
        fprintf(stderr, "[pause] game %u ms: the game's pause is up (screen %u) after %u ms\n", MEM32(HPPOA_GAME_MS),
                MEM32(SCREEN_MODE), now_ms() - press.t0);
    if (press.gave_up) {
        press.gave_up = 0;
        fprintf(stderr, "[pause] game %u ms: no pause after %d ms: given up (screen %u)\n", MEM32(HPPOA_GAME_MS),
                HPPOA_PAUSE_HOLD_MS + HPPOA_PAUSE_WAIT_MS, MEM32(SCREEN_MODE));
    }
}
