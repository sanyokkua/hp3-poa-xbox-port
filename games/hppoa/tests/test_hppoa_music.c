/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * test_hppoa_music.c -- who waits at the music library's gate (music_gate.c). */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "hppoa_logic.h"

int main(void)
{
    assert(!hppoa_music_call_waits(0, 0));       /* nobody inside: the call goes */
    assert(hppoa_music_call_waits(1, 0));        /* the timer function on another thread: wait */
    assert(!hppoa_music_call_waits(1, 1));       /* a call from inside the timer function must not wait for itself */
    assert(hppoa_music_service_may_run(0));
    assert(!hppoa_music_service_may_run(1));     /* a call runs: the timer function skips its turn */
    puts("test_hppoa_music: OK");
    return 0;
}
