/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * clock.h -- the step lock's hooks for this game (clock.c lists what each does); hooks.c calls them. */
#ifndef HPPOA_CLOCK_H
#define HPPOA_CLOCK_H
#include <stdint.h>

void hppoa_game_thread_start(void);          /* the game thread's entry 0x11167 */
int hppoa_on_game_thread(void);
int hppoa_qpc(uint32_t ret, uint64_t *out);  /* QueryPerformanceCounter: 1 and the lock's counter for the wrapper */
void hppoa_swap(uint32_t flags);             /* D3D Swap's entry */
void hppoa_tick_enter(uint32_t ret);         /* the game clock's tick 0x1A7450: before it (the load tick rule) */
void hppoa_tick_leave(uint32_t ret);         /* after it: the step log on the task runner's tick */
uint32_t hppoa_tick_count(uint32_t ret, uint32_t host);   /* GetTickCount for a call returning to ret */
int hppoa_park_timer(void);                  /* the XAPI 100 Hz timer's callback: 1 = parked (do not run it) */
void hppoa_dispatch(uint32_t site, uint32_t sp, uint32_t handle); /* the timed services' dispatch 0x147BC0, from site;
                                              * sp its stack pointer, handle the request wait's ebx */
int hppoa_hz_offthread(uint32_t *out);       /* the ticks getter off the game thread: 1 and the lock's count */
void hppoa_worker_gate(uint32_t queue);      /* an archive worker is about to take or publish a request */
void hppoa_request_poll(uint32_t ret);       /* the archive request poll 0x14AA70, returning to ret */
void hppoa_card_round(void);                 /* the memory card worker went round once */
void hppoa_card_poll(void);                  /* the game thread takes the memory card's answer (0x2247C0) */
void hppoa_hz_sync(void);                    /* the 100 Hz counters from the lock (game thread) */
void hppoa_chapter_start(void);              /* the chapter start 0x115390: a level start for the proof tools */
void hppoa_pad_state(uint32_t state);        /* pad 1's state after the game's own read: record / replay */
int hppoa_fast(int on);                      /* Skip Cutscenes: the host stops waiting / waits again; 0 = not now, ask at
                                              * the next tick; -1 = not possible */
uint32_t hppoa_scene_name(uint32_t cut);     /* a cutscene's package name as a hash */
/* load sync (proof runs and Skip Cutscenes, clock.c) */
int hppoa_sync_loads_on(void);
void hppoa_worker_started(uint32_t slot);         /* an archive worker thread 0x14A650(slot) starts */
void hppoa_worker_idle(uint32_t obj, int idle);   /* an archive worker's idle wait on obj (its slot +0x84) */
void hppoa_pad_seen(uint32_t *buttons, uint32_t *stick);   /* what the last pad read gave: digital buttons, left stick y:x */
uint32_t hppoa_player(void);   /* the player character object, 0 without one */
#endif
