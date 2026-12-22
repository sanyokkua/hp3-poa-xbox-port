/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hppoa_logic.h -- the game layer's pure parts (games/hppoa/tests/test_*.c): the dev tools' parsers, which movies are
 * logos, the Apt text fit, the settings overlay's pause press. */
#ifndef HPPOA_LOGIC_H
#define HPPOA_LOGIC_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A whole decimal integer (sign allowed) from s up to `stop` (or the end): 1 when it is one. */
static inline int hppoa_int(const char *s, const char *stop, long *out)
{
    char *end;
    if (!s || s == stop || !*s)
        return 0;
    *out = strtol(s, &end, 10);
    return end != s && (stop ? end == stop : *end == 0);
}

/* HPPOA_START_CHAPTER=<chapter>[:<room>]: room -1 = no room override (the chapter's own start). */
static inline int hppoa_parse_start(const char *s, int *chapter, int *room)
{
    const char *colon;
    long c, r = -1;
    if (!s)
        return 0;
    colon = strchr(s, ':');
    if (!hppoa_int(s, colon, &c) || c < 0)
        return 0;
    if (colon && !hppoa_int(colon + 1, NULL, &r))
        return 0;
    *chapter = (int)c;
    *room = (int)r;
    return 1;
}

/* HPPOA_SETPOS=<game ms>,<x>,<y>,<z> */
static inline int hppoa_parse_setpos(const char *s, uint32_t *ms, float p[3])
{
    char *end;
    unsigned long t;
    int k;
    if (!s || !*s)
        return 0;
    t = strtoul(s, &end, 10);
    if (end == s || *end != ',')
        return 0;
    for (k = 0; k < 3; k++) {
        const char *a = end + 1;
        float v = strtof(a, &end);
        if (end == a || *end != (k < 2 ? ',' : 0))
            return 0;
        p[k] = v;
    }
    *ms = (uint32_t)t;
    return 1;
}

typedef struct { uint32_t va; uint8_t v; } HppoaPoke;

/* HPPOA_POKE8=<hex va>=<byte>[,...]; the byte decimal or 0x hex. Bad entries end the list. */
static inline int hppoa_parse_pokes(const char *s, HppoaPoke *out, int max)
{
    int n = 0;
    while (s && *s && n < max) {
        char *end;
        unsigned long va = strtoul(s, &end, 16), v;
        const char *b;
        if (end == s || *end != '=')
            break;
        b = end + 1;
        v = strtoul(b, &end, 0);
        if (end == b || v > 255 || (*end && *end != ','))
            break;
        out[n].va = (uint32_t)va;
        out[n].v = (uint8_t)v;
        n++;
        s = *end ? end + 1 : end;
    }
    return n;
}

enum { HPPOA_CALL_NAME_MAX = 63 };
typedef struct { uint32_t ms; char name[HPPOA_CALL_NAME_MAX + 1]; } HppoaCall;

/* HPPOA_CALL=<game ms>:<script function>[,...]; names are letters, digits and _ (bad entries are skipped). */
static inline int hppoa_parse_calls(const char *s, HppoaCall *out, int max)
{
    int n = 0;
    while (s && *s && n < max) {
        const char *next = strchr(s, ','), *colon = strchr(s, ':'), *e = next ? next : s + strlen(s), *q;
        char *end;
        unsigned long t = strtoul(s, &end, 10);
        int ok = end != s && colon && end == colon && colon < e && colon + 1 < e &&
                 e - (colon + 1) <= HPPOA_CALL_NAME_MAX;
        for (q = colon ? colon + 1 : e; ok && q < e; q++)
            ok = (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_';
        if (ok) {
            out[n].ms = (uint32_t)t;
            memcpy(out[n].name, colon + 1, (size_t)(e - (colon + 1)));
            out[n].name[e - (colon + 1)] = 0;
            n++;
        }
        s = next ? next + 1 : e;
    }
    return n;
}

/* Skip Logo Movies: the movie-start routine 0x1AC0A0 gets the Apt name before the colon. The startup script plays the
 * EA logo as EAC_<region> (EAC_USA on this disc) and the Warner Bros. logo as wb; Intro and the front end's attract,
 * FILM<language> and gallery are not logos. Case ignored. */
static inline int hppoa_logo_movie(const char *name)
{
    if (!name)
        return 0;
    if ((name[0] | 0x20) == 'w' && (name[1] | 0x20) == 'b' && !name[2])
        return 1;
    return (name[0] | 0x20) == 'e' && (name[1] | 0x20) == 'a' && (name[2] | 0x20) == 'c' && name[3] == '_';
}

/* Apt text fit. The text-field builder 0x1ADFC0 draws its output record's span from left = trunc(x0) - 4 to right =
 * trunc((x1 - x0 + 4) * scale + x0) + 16, the right edge at most 512 (0x1AE4A4..0x1AE4F8; x0, x1 the input field's
 * +0x04 / +0x0C, scale its text scale 1.0 or 0.5). The draw 0x1AD8E0 maps that span onto u = 0 .. span / texture width:
 * a texture narrower than the span repeats its left texels at the right end under WRAP (the "(" after the Options
 * "Off"). */
static inline int hppoa_text_span(float x0, float x1, float scale)
{
    int left = (int)x0 - 4, right = (int)(((double)x1 - x0 + 4.0) * scale + x0) + 16;
    if (right > 512)
        right = 512;
    return right - left;
}

/* The texture width that holds the span: the game's own when it does, else the next power of two, at most 512. */
static inline int hppoa_text_fit(float x0, float x1, float scale, int tex_w, int *span)
{
    int w = tex_w;
    *span = hppoa_text_span(x0, x1, scale);
    while (w > 0 && w < *span && w < 512)
        w *= 2;
    return w;
}

/* The settings overlay's pause: the game's own pause menu is asked for only in play: screen ig (mode [0x394FA4] 8),
 * no active cutscene ([0x365EA8+0x8C] 0) and not paused ([0x394FA0] 0). The answer is why not (0: go on). */
static inline const char *hppoa_pause_refusal(uint32_t screen, uint32_t cutscene, uint32_t paused)
{
    if (paused)
        return "the game is paused already";
    if (cutscene)
        return "a cutscene is playing";
    if (screen != 8)
        return "not in play (screen is not ig)";
    return 0;
}

/* The press: Start held on pad 1 until the pause byte is set, at most HPPOA_PAUSE_HOLD_MS (a scripted 200 ms Start
 * paused on the train), then released; the byte is waited for up to HPPOA_PAUSE_WAIT_MS more (PauseGame came about
 * 0.9 s after a press in the runtime checks), then the press gives up. Times are the host's ms. */
enum { HPPOA_PAUSE_HOLD_MS = 300, HPPOA_PAUSE_WAIT_MS = 3000 };
enum { HPPOA_PAUSE_IDLE, HPPOA_PAUSE_HOLD, HPPOA_PAUSE_WAIT, HPPOA_PAUSE_DONE };
typedef struct { int state, ok, gave_up; unsigned t0; } HppoaPausePress;

static inline void hppoa_pause_begin(HppoaPausePress *p, unsigned now)
{
    p->state = HPPOA_PAUSE_HOLD;
    p->ok = p->gave_up = 0;
    p->t0 = now;
}

/* One pad poll: 1 = Start is down in this poll. */
static inline int hppoa_pause_step(HppoaPausePress *p, unsigned now, int paused)
{
    switch (p->state) {
    case HPPOA_PAUSE_HOLD:
    case HPPOA_PAUSE_WAIT:
        if (paused) {
            p->state = HPPOA_PAUSE_DONE;
            p->ok = 1;
            return 0;
        }
        if (p->state == HPPOA_PAUSE_HOLD) {
            if (now - p->t0 < HPPOA_PAUSE_HOLD_MS)
                return 1;
            p->state = HPPOA_PAUSE_WAIT;
        }
        if (now - p->t0 >= HPPOA_PAUSE_HOLD_MS + HPPOA_PAUSE_WAIT_MS) {
            p->state = HPPOA_PAUSE_IDLE;
            p->gave_up = 1;
        }
        return 0;
    case HPPOA_PAUSE_DONE:
        p->state = HPPOA_PAUSE_IDLE;
        return 0;
    default:
        return 0;
    }
}

#endif
