/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The sound guard's rule (hppoa_logic.h): what a decode step reads must lie in the console's memory. */
#include <stdio.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    /* bytes a step may read: whole blocks of 28 samples after the ones left over, at most 61 bytes each */
    CHECK(hppoa_sound_step_bytes(0x1C8, 5000, 0) == 17 * 61);
    CHECK(hppoa_sound_step_bytes(0x1C0, 5000, 0) == 16 * 61);
    CHECK(hppoa_sound_step_bytes(0x1C8, 28, 0) == 61);          /* the packet ends first */
    CHECK(hppoa_sound_step_bytes(20, 5000, 20) == 0);           /* the leftover is enough: nothing is read */
    CHECK(hppoa_sound_step_bytes(21, 5000, 20) == 61);
    CHECK(hppoa_sound_step_bytes(0x1C8, 0, 0) == 0);            /* no packet */
    CHECK(hppoa_sound_step_bytes(-1, 5000, 0) == 0);
    /* good addresses, odd ones too: blocks of 15 bytes */
    CHECK(hppoa_sound_source_ok(0x80B7D748u));
    CHECK(hppoa_sound_source_ok(0x80B7D6A1u));
    CHECK(hppoa_sound_source_ok(0x01281E8Cu));
    CHECK(hppoa_sound_source_ok(0x83FFFFF1u));                  /* the last block may end where memory ends */
    CHECK(!hppoa_sound_source_ok(0x83FFFFF2u));
    CHECK(hppoa_sound_source_ok(0x03FFFFF1u));
    CHECK(!hppoa_sound_source_ok(0x03FFFFF2u));
    /* the play test's crash, and the edges */
    CHECK(!hppoa_sound_source_ok(0xBF363185u));
    CHECK(!hppoa_sound_source_ok(0));
    CHECK(!hppoa_sound_source_ok(0x0000FFFFu));
    CHECK(!hppoa_sound_source_ok(0x04000000u));
    CHECK(!hppoa_sound_source_ok(0x7FFFFFFFu));
    CHECK(!hppoa_sound_source_ok(0x84000000u));
    if (fails)
        return 1;
    printf("hppoa sound ok\n");
    return 0;
}
