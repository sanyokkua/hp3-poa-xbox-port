/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * apt_text.c -- Apt text fit: a text field's texture is made at least as wide as the span it is drawn over.
 *
 * The builder 0x1ADFC0 (input field in esi, output record in ebx, its frame in ebp) sizes a field's texture as
 * 2 << trunc(log2(W + 7)) from the sizing width W (stored as a float at output +0x1C, 0x1AE32B) and later draws it
 * over left .. right (hppoa_text_span). For a mode-3 field (the Options "Off": W 115, a 128 px texture, a 139 px span)
 * the texture is narrower than the span and WRAP repeats its first texels at the right end: a stray "(". The width is
 * first read at 0x1AE3C9 (the buffer size, then the glyph render 0x1B08C0, the draw's u and the texture), right after
 * the _ftol of the height (return 0x1AE3C9); by then the input field's right edge is final (modes 0-2 set it again at
 * 0x1AE3A8). There the width is raised to the next power of two that holds the span, only when it is narrower; every
 * other field and every other _ftol call keep their values. HPPOA_APT_TEXT_FIT=0: retail sizing (A/B).
 * HPPOA_APT_TEXT_LOG=1: one line per field built (text, mode, span, texture width before and after).
 */
#define RECOMP_GENERATED_CODE 1
#include <stdio.h>
#include <stdlib.h>
#include "recomp_funcs.h"
#include "hppoa_logic.h"
#include "tweaks.h"

void hppoa_apt_text_fit(void)
{
    static int on = -1, log_on, logged;
    uint32_t in = esi, out = ebx;
    float scale = MEMF(g_ebp - 0x14);   /* the builder's text scale (0x1AE17B / 0x1AE18A) */
    int tex = (int)MEMF(out + 0x1C), span, fit;
    char text[40];
    uint32_t t;
    int k;
    if (on < 0) {
        const char *e = getenv("HPPOA_APT_TEXT_FIT"), *l = getenv("HPPOA_APT_TEXT_LOG");
        on = !(e && *e == '0');
        log_on = l && *l == '1';
    }
    if (scale != 1.0f && scale != 0.5f)
        return;   /* not the frame this was written for: leave it */
    fit = hppoa_text_fit(MEMF(in + 4), MEMF(in + 0xC), scale, tex, &span);
    if (on && fit != tex)
        MEMF(out + 0x1C) = (float)fit;
    if (!log_on && !(on && fit != tex))
        return;
    if (logged++ > 2000)
        return;
    t = MEM32(in + 0x54);
    for (k = 0; k < (int)sizeof text - 1 && t >= 0x10000u && MEM8(t + k); k++)
        text[k] = (MEM8(t + k) >= 32 && MEM8(t + k) < 127) ? (char)MEM8(t + k) : '?';
    text[k] = 0;
    fprintf(stderr, "[apt-text] \"%s\" mode %u span %d texture %d -> %d%s\n", text, MEM32(in + 0x18), span, tex,
            on ? fit : tex, fit != tex ? (on ? " (fit)" : " (narrower, retail sizing)") : "");
}
