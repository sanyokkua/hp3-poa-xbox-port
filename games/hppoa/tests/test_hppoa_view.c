/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The wide picture's rules (hppoa_logic.h): which projection is widened, where 2D goes, and that every changed word is
 * put back. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 0.01)

static const float S169 = (16.0f / 9.0f) * 0.75f;   /* 4/3 */

static void test_wide(void)
{
    CHECK(hppoa_view_wide(4.0 / 3.0) == 1.0f);
    CHECK(hppoa_view_wide(1.0) == 1.0f);
    CHECK(hppoa_view_wide(1.34) == 1.0f);           /* 1.34: the engine's own limit for "4:3" (wv_wide) */
    CHECK(NEAR(hppoa_view_wide(16.0 / 9.0), 4.0 / 3.0));
    CHECK(NEAR(hppoa_view_wide(1.6), 1.2));
}

static void test_projection(void)
{
    /* 0x37750's perspective (row vectors: m23 1, m33 0) and its orthographic branch (m23 0, m33 1) */
    float p[16] = { 1.5f, 0, 0, 0,  0, 2.0f, 0, 0,  0, 0, 1.001f, 1.0f,  0, 0, -0.5f, 0 };
    float o[16] = { 0.01f, 0, 0, 0,  0, 0.01f, 0, 0,  0, 0, 0.001f, 0,  0, 0, 0, 1.0f };
    float id[16] = { 1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1 };
    float t[16];
    int r, c;
    for (r = 0; r < 4; r++)
        for (c = 0; c < 4; c++)
            t[c * 4 + r] = p[r * 4 + c];            /* the shader constants' copy is transposed (0x2CEB0) */
    CHECK(hppoa_view_perspective(p, 0));
    CHECK(hppoa_view_perspective(t, 1));
    CHECK(!hppoa_view_perspective(t, 0));
    CHECK(!hppoa_view_perspective(o, 0) && !hppoa_view_perspective(o, 1));
    CHECK(!hppoa_view_perspective(id, 0) && !hppoa_view_perspective(id, 1));
    p[1] = 0.1f;                                    /* a skewed one is not the camera's: left alone */
    CHECK(!hppoa_view_perspective(p, 0));
}

static void test_place(void)
{
    /* the 4:3 middle: the centre stays, the screen's edges come in by the factor */
    CHECK(NEAR(hppoa_view_mid(320.0f, S169), 320.0f));
    CHECK(NEAR(hppoa_view_mid(0.0f, S169), 80.0f));
    CHECK(NEAR(hppoa_view_mid(640.0f, S169), 560.0f));
    CHECK(hppoa_view_mid(123.0f, 1.0f) == 123.0f);
    /* a point projected by the wide camera lands where the middle rule puts the 4:3 camera's point */
    {
        float ndc = 0.6f, x43 = (ndc + 1.0f) * 320.0f, xw = (ndc / S169 + 1.0f) * 320.0f;
        CHECK(NEAR(hppoa_view_mid(x43, S169), xw));
    }
    /* full width: plain bars, fades and masks only; a picture (textured) keeps its shape */
    CHECK(hppoa_view_full_width(0.0f, 640.0f, 0));
    CHECK(hppoa_view_full_width(-4.0f, 650.0f, 0));
    CHECK(hppoa_view_full_width(640.0f, 0.0f, 0));  /* mirrored */
    CHECK(!hppoa_view_full_width(0.0f, 640.0f, 1));
    CHECK(!hppoa_view_full_width(2.0f, 640.0f, 0));
    CHECK(!hppoa_view_full_width(0.0f, 600.0f, 0));
}

static void test_bars(void)
{
    /* the cutscenes' black bars: Apt draws them with a texture, full width, 0..58 and 371.5..481.5 */
    CHECK(hppoa_view_bar(0.0f, 640.0f, 0.0f, 58.0f, 11));
    CHECK(hppoa_view_bar(0.0f, 640.0f, 371.5f, 481.5f, 11));
    CHECK(hppoa_view_bar(-0.31f, 640.31f, 0.7f, 58.7f, 8));     /* sliding in */
    CHECK(hppoa_view_bar(0.0f, 640.0f, 0.0f, 58.0f, 7));
    CHECK(!hppoa_view_bar(0.0f, 640.0f, 0.0f, 73.0f, 6));       /* the menus' parchment: hppoa_view_parchment */
    CHECK(hppoa_view_parchment(0.0f, 640.0f, 0.0f, 73.0f));
    CHECK(hppoa_view_parchment(0.0f, 640.0f, -30.0f, 43.0f));               /* sliding in */
    CHECK(hppoa_view_parchment(0.0f, 640.0f, -1.0f, 80.0f) && hppoa_view_parchment(0.0f, 640.0f, 451.3f, 526.2f));   /* the inventory's */
    CHECK(!hppoa_view_parchment(20.0f, 620.0f, 0.0f, 73.0f) && !hppoa_view_parchment(0.0f, 640.0f, 0.0f, 480.0f));
    CHECK(hppoa_view_parchment(0.0f, 640.0f, 407.0f, 480.0f) && !hppoa_view_parchment(0.0f, 640.0f, 0.0f, 58.0f));
    CHECK(hppoa_view_clear_colour(0xFF2A303Eu, 10, 999) == 0xFF000000u);
    CHECK(hppoa_view_clear_colour(0xFF2A303Eu, 11, 1) == 0xFF000000u);
    CHECK(hppoa_view_clear_colour(0xFF2A303Eu, 11, 3) == 0xFF2A303Eu);      /* play */
    CHECK(!hppoa_view_bar(0.0f, 640.0f, 0.0f, 480.0f, 11));     /* a whole picture */
    CHECK(!hppoa_view_bar(0.0f, 640.0f, 200.0f, 260.0f, 8));    /* a band across the middle */
    CHECK(!hppoa_view_bar(20.0f, 620.0f, 0.0f, 58.0f, 11));
}

static void test_side_strip(void)
{
    const HppoaVert in[3] = { { 0, 480, 0, 1 }, { 0, 0, 0, 0 }, { 640, 0, 1, 0 } };
    HppoaVert out[3];
    float strip = hppoa_view_mid(0.0f, 1.25f);   /* 64 */

    CHECK(hppoa_view_shade(0.0f, 640.0f, 0.0f, 480.0f, 12) && hppoa_view_shade(0.0f, 640.0f, 0.0f, 480.0f, 7));
    CHECK(!hppoa_view_shade(0.0f, 640.0f, 0.0f, 480.0f, 6));      /* the main menu: black beside it */
    CHECK(!hppoa_view_shade(0.0f, 640.0f, 0.0f, 73.0f, 12) && !hppoa_view_shade(98.0f, 640.0f, 0.0f, 480.0f, 12));
    hppoa_view_side_strip(in, 0, 1.25f, out);
    CHECK(out[0].x == 0.0f && out[2].x == strip && out[2].y == 0.0f && out[0].y == 480.0f);
    CHECK(out[0].u == 1.0f / 256 && out[2].u == 1.0f / 256 && out[0].v == 1.0f);
    hppoa_view_side_strip(in, 1, 1.25f, out);
    CHECK(out[0].x == 640.0f - strip && out[2].x == 640.0f && out[0].u == 255.0f / 256 && out[2].u == 255.0f / 256);
}

static void test_viewport(void)
{
    int x = 160, w = 320;
    CHECK(!hppoa_view_inset(0, 640, 640) && !hppoa_view_inset(0, 0x7FFFFFFF, 640));
    CHECK(hppoa_view_inset(160, 320, 640) && hppoa_view_inset(0, 639, 640) && hppoa_view_inset(1, 640, 640));
    hppoa_view_squeeze(&x, &w, 640, S169);
    CHECK(x == 200 && w == 240);                    /* 160..480 -> 200..440 */
    x = 0; w = 101;
    hppoa_view_squeeze(&x, &w, 640, S169);
    CHECK(x == 80 && x + w == 156);                 /* both edges rounded, so neighbours meet */
}

static void test_restore(void)
{
    uint32_t m[4] = { 0x3FC00000u, 2, 3, 0xDEADBEEFu }, was[4];
    HppoaPatches p = { 0 };
    int i;
    memcpy(was, m, sizeof m);
    CHECK(hppoa_patch(&p, &m[0], 7));
    CHECK(hppoa_patch(&p, &m[3], 8));
    CHECK(hppoa_patch(&p, &m[0], 9));               /* twice the same word: the first value comes back */
    CHECK(m[0] == 9 && m[3] == 8 && m[1] == 2);
    hppoa_unpatch(&p);
    CHECK(memcmp(was, m, sizeof m) == 0 && p.n == 0);
    hppoa_unpatch(&p);                              /* nothing left: nothing written */
    CHECK(memcmp(was, m, sizeof m) == 0);
    for (i = 0; i < HPPOA_PATCH_MAX; i++)
        CHECK(hppoa_patch(&p, &m[1], (uint32_t)i));
    CHECK(!hppoa_patch(&p, &m[2], 99) && m[2] == 3);   /* full: a word that could not be put back is not changed */
    hppoa_unpatch(&p);
    CHECK(memcmp(was, m, sizeof m) == 0);
}

static void test_clip(void)
{
    HppoaVert in[3] = { { 600, 0, 0, 0 }, { 680, 0, 1, 0 }, { 600, 80, 0, 1 } }, out[5];
    float x = 600, w = 80, u0 = 0, u1 = 1;
    int i, n = hppoa_view_clip(in, out);
    CHECK(n == 4);                                  /* a corner cut off by the right edge */
    for (i = 0; i < n; i++)
        CHECK(out[i].x <= 640.0f && NEAR(out[i].u, (out[i].x - 600) / 80) && NEAR(out[i].v, out[i].y / 80));
    for (i = 0; i < 3; i++)
        in[i].x += 67;                              /* a parked health ring: nothing left */
    CHECK(hppoa_view_clip(in, out) == 0);
    in[0].x = -10; in[1].x = 650; in[2].x = -10;
    CHECK(hppoa_view_clip(in, out) == 4);
    in[0].x = 0; in[1].x = 640; in[2].x = 0;
    CHECK(hppoa_view_clip(in, out) == 3 && memcmp(in, out, sizeof in) == 0);   /* inside: untouched */
    CHECK(hppoa_view_clip_rect(&x, &w, &u0, &u1) && x == 600 && w == 40 && u0 == 0 && NEAR(u1, 0.5f));
    x = -20; w = 40; u0 = 0; u1 = 1;
    CHECK(hppoa_view_clip_rect(&x, &w, &u0, &u1) && x == 0 && w == 20 && NEAR(u0, 0.5f) && u1 == 1);
    x = 640; w = 60;
    CHECK(!hppoa_view_clip_rect(&x, &w, &u0, &u1));
}

static void test_sides(void)
{
    CHECK(hppoa_view_retest(0x80u, 0x80001000u, 0, 0));
    CHECK(!hppoa_view_retest(0x200080u, 0x80001000u, 0, 0));   /* the 4:3 view sees it: drawn as it is */
    CHECK(!hppoa_view_retest(0x80u, 0, 0, 0));
    CHECK(!hppoa_view_retest(0x80u, 0x80001000u, 0x80002000u, 0));   /* a character */
    CHECK(hppoa_view_retest(0x80u, 0x80001000u, 0x80002000u, 1));
    CHECK(!hppoa_view_retest(0x200080u, 0x80001000u, 0x80002000u, 1));
    CHECK(!hppoa_view_retest(0x80u, 0, 0x80002000u, 1));
}

static uint8_t s_ram[0x1000];
static void *ram_at(uint32_t a) { return s_ram + a; }

/* the bones come back byte for byte after a new pose and a draw; the words outside the kept part are nobody's here */
static void test_bones(void)
{
    static uint8_t keep[HPPOA_BONES][HPPOA_BONE_BYTES], before[sizeof s_ram];
    uint32_t bone[3] = { 0x100, 0x1C0, 0x400 }, many[HPPOA_BONES + 1] = { 0 };

    for (unsigned i = 0; i < sizeof s_ram; i++)
        s_ram[i] = (uint8_t)(i * 7 + 3);
    memcpy(before, s_ram, sizeof before);
    CHECK(hppoa_bones_copy(keep, bone, 3, 0, ram_at));
    for (unsigned i = 0; i < 3; i++)
        memset(s_ram + bone[i] + 0x10, 0xEE, 0x50);
    CHECK(hppoa_bones_copy(keep, bone, 3, 1, ram_at));
    CHECK(!memcmp(before, s_ram, sizeof before));
    CHECK(!hppoa_bones_copy(keep, many, 0, 0, ram_at));
    CHECK(!hppoa_bones_copy(keep, many, HPPOA_BONES + 1, 0, ram_at));
    CHECK(!memcmp(before, s_ram, sizeof before));
}

static unsigned s_reads;
static void *counted_at(uint32_t a) { s_reads++; return s_ram + (a - 0x80000000u); }
static void set32(uint32_t a, uint32_t v) { memcpy(s_ram + (a - 0x80000000u), &v, 4); }

/* a bone table is used only while every bone in it still names this object and its own place in the table: memory that
 * was freed and taken by something else is neither posed nor put back */
static void test_stale_bones(void)
{
    const uint32_t obj = 0x80000F00u, other = 0x80000E00u;
    uint32_t bone[3] = { 0x80000100u, 0x800001C0u, 0x80000400u };
    unsigned i;

    memset(s_ram, 0, sizeof s_ram);
    for (i = 0; i < 3; i++) {
        set32(bone[i] + 0x54, i << 16 | 4u);
        set32(bone[i] + 0x64, obj);
    }
    CHECK(hppoa_bones_own(obj, bone, 3, counted_at));
    set32(bone[1] + 0x64, other);                   /* another object's bone now */
    CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    set32(bone[1] + 0x64, obj);
    set32(bone[1] + 0x54, 2u << 16);                /* this object's, but another place */
    CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    set32(bone[1] + 0x54, 1u << 16);
    CHECK(hppoa_bones_own(obj, bone, 3, counted_at));
    s_reads = 0;                                    /* no address outside the heap's memory is even read */
    bone[0] = 0xBF363184u; CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    bone[0] = 0;           CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    bone[0] = 0x83FFFFA0u; CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    bone[0] = 0x80000101u; CHECK(!hppoa_bones_own(obj, bone, 3, counted_at));
    CHECK(s_reads == 0);
    CHECK(!hppoa_bones_own(obj, bone, 0, counted_at));
    CHECK(!hppoa_bones_own(obj, bone, HPPOA_BONES + 1, counted_at));
}

/* D3D waits in the middle of a draw and other guest threads run: they find the game's own values, what they write stays,
 * and the pose comes back only into bones that are still the object's */
static void test_bones_wait(void)
{
    static uint8_t keep[HPPOA_BONES][HPPOA_BONE_BYTES], ours[HPPOA_BONES][HPPOA_BONE_BYTES], game[sizeof s_ram], posed[sizeof s_ram];
    const uint32_t obj = 0x80000F00u, bone[2] = { 0x80000100u, 0x800001C0u };
    unsigned i;

    for (i = 0; i < sizeof s_ram; i++)
        s_ram[i] = (uint8_t)(i * 5 + 1);
    for (i = 0; i < 2; i++) {
        set32(bone[i] + 0x54, i << 16);
        set32(bone[i] + 0x64, obj);
    }
    memcpy(game, s_ram, sizeof game);
    CHECK(hppoa_bones_copy(keep, bone, 2, 0, counted_at));
    for (i = 0; i < 2; i++)
        memset(s_ram + (bone[i] & 0xFFFu) + 0x10, 0xEE, 0x40);
    memcpy(posed, s_ram, sizeof posed);

    hppoa_bones_out(ours, keep, bone, 2, counted_at);
    CHECK(!memcmp(game, s_ram, sizeof game));
    s_ram[0x118] ^= 0xFF;                           /* another thread writes a bone during the wait */
    game[0x118] ^= 0xFF;
    CHECK(hppoa_bones_in(ours, keep, obj, bone, 2, counted_at));
    CHECK(!memcmp(posed, s_ram, sizeof posed));
    CHECK(hppoa_bones_copy(keep, bone, 2, 1, counted_at));
    CHECK(!memcmp(game, s_ram, sizeof game));

    hppoa_bones_out(ours, keep, bone, 2, counted_at);
    set32(bone[1] + 0x64, 0x12345678u);             /* freed and reused during the wait: nothing is written */
    memcpy(game, s_ram, sizeof game);
    CHECK(!hppoa_bones_in(ours, keep, obj, bone, 2, counted_at));
    CHECK(!memcmp(game, s_ram, sizeof game));
}

/* An object that got a new table during the wait: its old bones can still look like its own, so the table is compared too. */
static void test_new_table(void)
{
    const uint32_t obj = 0x80000F00u, list = 0x80000400u, table = 0x80000410u, bone[2] = { 0x80000100u, 0x800001C0u };

    memset(s_ram, 0, sizeof s_ram);
    set32(obj + 0xC0, list);
    set32(list, table);
    set32(list + 4, 2);
    set32(table, bone[0]);
    set32(table + 4, bone[1]);
    CHECK(hppoa_bones_same_table(obj, list, table, bone, 2, counted_at));
    set32(table + 4, 0x80000280u);                  /* another bone in the table */
    CHECK(!hppoa_bones_same_table(obj, list, table, bone, 2, counted_at));
    set32(table + 4, bone[1]);
    set32(list + 4, 3);                             /* another number of bones */
    CHECK(!hppoa_bones_same_table(obj, list, table, bone, 2, counted_at));
    set32(list + 4, 2);
    set32(list, 0x80000500u);                       /* the table moved */
    CHECK(!hppoa_bones_same_table(obj, list, table, bone, 2, counted_at));
    set32(list, table);
    set32(obj + 0xC0, 0);                           /* the object gave it up */
    CHECK(!hppoa_bones_same_table(obj, list, table, bone, 2, counted_at));
}

int main(void)
{
    test_new_table();
    test_bones_wait();
    test_stale_bones();
    test_wide();
    test_projection();
    test_place();
    test_bars();
    test_side_strip();
    test_viewport();
    test_restore();
    test_clip();
    test_sides();
    test_bones();
    if (fails)
        return 1;
    printf("hppoa view ok\n");
    return 0;
}
