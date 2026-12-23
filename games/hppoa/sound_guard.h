/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * sound_guard.h -- a guard in front of the music and speech decoder. gen is the lifted function the hook replaces. */
#ifndef HPPOA_SOUND_GUARD_H
#define HPPOA_SOUND_GUARD_H
void hppoa_sound_decode(void (*gen)(void));   /* 0x159740 */
#endif
