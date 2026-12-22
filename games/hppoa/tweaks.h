/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * tweaks.h -- the Tweaks rows' game side (tweaks.c), called from hooks.c. Each switch is off by default. */
#ifndef HPPOA_TWEAKS_H
#define HPPOA_TWEAKS_H
#include <stdint.h>

void hppoa_movie_started(uint32_t name_va, int started);   /* after the movie start 0x1AC0A0 (HPPOA_SKIP_LOGOS) */
int hppoa_movie_stop_logo(void);   /* at the player's ask 0x5DE00: 1 = a logo was stopped, answer "finished" */
void hppoa_apt_text_fit(void);   /* at the builder's _ftol returning to 0x1AE3C9 (apt_text.c) */
#endif
