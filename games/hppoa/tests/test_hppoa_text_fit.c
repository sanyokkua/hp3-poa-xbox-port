/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * Apt text fit (hppoa_logic.h): the builder 0x1ADFC0's drawn span against its texture width. */
#include <stdio.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    int span = 0;
    /* the span as the builder computes it (0x1AE4A4..0x1AE4F8): left = trunc(x0) - 4,
     * right = trunc((x1 - x0 + 4) * scale + x0) + 16, at most 512 */
    CHECK(hppoa_text_span(-2.0f, 113.0f, 1.0f) == 139);     /* the Options "Off" field: -6 .. 133 */
    CHECK(hppoa_text_span(10.0f, 600.0f, 1.0f) == 506);     /* right edge clamped at 512 */
    CHECK(hppoa_text_span(0.0f, 100.0f, 0.5f) == 72);       /* half-size text: (104 * 0.5) + 16 + 4 */
    CHECK(hppoa_text_span(-2.7f, 113.0f, 1.0f) == 139);     /* truncation toward zero, as _ftol */

    /* the fit: the narrowest power of two that holds the span, never narrower than the game's, at most 512 */
    CHECK(hppoa_text_fit(-2.0f, 113.0f, 1.0f, 128, &span) == 256 && span == 139);   /* the stray "(" */
    CHECK(hppoa_text_fit(0.0f, 268.0f, 1.0f, 512, &span) == 512);                  /* 292 px on 512: unchanged */
    CHECK(hppoa_text_fit(0.0f, 151.0f, 1.0f, 256, &span) == 256 && span == 175);   /* 175 on 256: unchanged */
    CHECK(hppoa_text_fit(0.0f, 79.0f, 1.0f, 128, &span) == 128 && span == 103);    /* 103 on 128: unchanged */
    CHECK(hppoa_text_fit(0.0f, 104.0f, 1.0f, 128, &span) == 128 && span == 128);   /* exactly fits */
    CHECK(hppoa_text_fit(0.0f, 105.0f, 1.0f, 128, &span) == 256 && span == 129);
    CHECK(hppoa_text_fit(-6.0f, 700.0f, 1.0f, 256, &span) == 512);                 /* capped at 512 */
    CHECK(hppoa_text_fit(0.0f, 0.0f, 1.0f, 64, &span) == 64);
    if (fails)
        return 1;
    printf("hppoa text fit ok\n");
    return 0;
}
