/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef HPPOA_MUSIC_GATE_H
#define HPPOA_MUSIC_GATE_H
void hppoa_music_service(void (*gen)(void));   /* 0x22C5E0, on the sound thread */
void hppoa_music_call(void (*gen)(void));      /* the calls that the game makes */
#endif
