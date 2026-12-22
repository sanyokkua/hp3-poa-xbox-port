/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * devtools.c -- research switches for bring-up and proof runs. Each is off unless set; with none set every hook that
 * calls in here passes straight through (hppoa_dev_any() is 0). Times are the game clock's accumulated ms
 * ([0x38BA70], the clock 0x38BA6C's +4), which runs from boot on.
 *
 *   HPPOA_START_CHAPTER=<chapter>[:<room>]  New Game starts this chapter instead: the first chapter start 0x115390
 *                           (cdecl: chapter, room, start point, context) from Apt StartGame's normal route (return
 *                           0x21C6B) gets these arguments; room -1 (the default) keeps the chapter's own room, and
 *                           the start-point name is cleared so the chapter's own start point is used. Loading a save
 *                           (return 0x21B7E) is left alone. Once per run.
 *   HPPOA_SETPOS=<ms>,x,y,z  at that game time put the active character there: its scene node's position (the
 *                           vector 0x6AC80 returns, node +0x5C), the object's position +0x4EC and its two copies
 *                           +0xB8C and +0xE28 (x, y up, z). The object: handle word [[0x3660C8]+0xE6] through the
 *                           table 0x3BDCF0. Logged with the position read back over the next game ticks.
 *   HPPOA_POKE8=<va>=<v>,…   bytes written at the first game tick at or after HPPOA_POKE8_AT=<game ms> (default 0),
 *                           e.g. NoClip 0x36A93C, DebugMove 0x36AC30.
 *   HPPOA_CUTSCENE_LOG=1    each screen name (SetTraceControlMode 0x20220) with the mode [0x394FA4] it set, the
 *                           active cutscene [0x365EA8+0x8C] (its name at +0x24) when it changes, and the level
 *                           module index [[0x30E2B4]+0xC4] and room [+0xD0] when they change; all with game ms.
 *   HPPOA_CALL=<ms>:<name>,… at that game time run the level script's function <name> as the retail cutscene
 *                           callbacks do (0x61F10 / 0x62090): the current module (level [0x30E2B4]: table +0xA8,
 *                           0x50-byte entries, module +0x1C, index +0xC4, which must be positive) resolves the name
 *                           with 0x6A300 (thiscall: name, &handle), and the handle runs through the VM 0x1B8C70 with
 *                           0x1B88D0 (thiscall: handle, 0). Until the module is there it is tried again each tick for
 *                           10 s of game time.
 *   HPPOA_PAD_MENU=<ms>:<start|a>:<ms>,…  presses before the first level, by the game's own clock (RECOMP_PAD_SCRIPT's
 *                           times are the host's: a press falls a frame earlier or later, and with it the whole run).
 *   HPPOA_SCRIPT_NAMES=<ms>  at that game time list the current module's script functions (for HPPOA_CALL).
 */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "recomp_funcs.h"
#include "common/steplock.h"
#include "devtools.h"
#include "guest.h"
#include "hppoa_logic.h"

#define CHAR_MANAGER  0x003660C8u
#define HANDLE_TABLE  0x003BDCF0u
#define LEVEL         0x0030E2B4u
#define CUTSCENE_MGR  0x00365EA8u
#define SCREEN_MODE   0x00394FA4u
#define ZERO_VECTOR   0x003770FCu   /* 0x6AC80's answer when the object has no node */

enum { MAX_POKES = 16, MAX_CALLS = 8 };

static struct {
    int ready, any;
    int start_on, chapter, room;
    int setpos_on;
    uint32_t setpos_ms;
    float pos[3];
    int npokes;
    HppoaPoke pokes[MAX_POKES];
    uint32_t poke_ms;
    int cut_log;
    int ncalls;
    HppoaCall calls[MAX_CALLS];
    int names_on;
    uint32_t names_ms;
} D;

static void dev_init(void)
{
    const char *e;
    if (D.ready)
        return;
    D.ready = 1;
    if ((e = getenv("HPPOA_START_CHAPTER")) && *e) {
        D.start_on = hppoa_parse_start(e, &D.chapter, &D.room);
        fprintf(stderr, "[dev] HPPOA_START_CHAPTER=%s %s\n", e, D.start_on ? "" : "not understood (<chapter>[:<room>])");
    }
    if ((e = getenv("HPPOA_SETPOS")) && *e) {
        D.setpos_on = hppoa_parse_setpos(e, &D.setpos_ms, D.pos);
        fprintf(stderr, "[dev] HPPOA_SETPOS=%s %s\n", e, D.setpos_on ? "" : "not understood (<ms>,x,y,z)");
    }
    if ((e = getenv("HPPOA_POKE8")) && *e) {
        const char *at = getenv("HPPOA_POKE8_AT");
        D.npokes = hppoa_parse_pokes(e, D.pokes, MAX_POKES);
        D.poke_ms = at ? (uint32_t)strtoul(at, NULL, 10) : 0;
        fprintf(stderr, "[dev] HPPOA_POKE8: %d byte(s) at game ms %u\n", D.npokes, D.poke_ms);
    }
    if ((e = getenv("HPPOA_CUTSCENE_LOG")) && *e == '1')
        D.cut_log = 1;
    if ((e = getenv("HPPOA_CALL")) && *e) {
        D.ncalls = hppoa_parse_calls(e, D.calls, MAX_CALLS);
        fprintf(stderr, "[dev] HPPOA_CALL: %d call(s)\n", D.ncalls);
    }
    if ((e = getenv("HPPOA_SCRIPT_NAMES")) && *e) {
        D.names_on = 1;
        D.names_ms = (uint32_t)strtoul(e, NULL, 10);
    }
    D.any = D.start_on || D.setpos_on || D.npokes || D.cut_log || D.ncalls || D.names_on;
}

int hppoa_dev_any(void)
{
    dev_init();
    return D.any;
}

static uint32_t game_ms(void) { return MEM32(HPPOA_GAME_MS); }

/* Guest bytes below the current stack (free while this code runs; callees push below them). */
static uint32_t stack_scratch(uint32_t bytes)
{
    return (esp - 0x400u - bytes) & ~15u;
}

/* ---- HPPOA_START_CHAPTER ---------------------------------------------------------------------------------------- */

void hppoa_dev_chapter_start(void)
{
    static int done;
    uint32_t ret = MEM32(esp);
    dev_init();
    if (!D.start_on || done || ret != 0x00021C6Bu)
        return;
    done = 1;
    fprintf(stderr, "[dev] game %u ms: New Game's chapter start (chapter %d, room %d, start point %08X) -> chapter %d, "
            "room %d (HPPOA_START_CHAPTER)\n", game_ms(), (int)MEM32(esp + 4), (int)MEM32(esp + 8), MEM32(esp + 12),
            D.chapter, D.room);
    MEM32(esp + 4) = (uint32_t)D.chapter;
    MEM32(esp + 8) = (uint32_t)D.room;
    MEM32(esp + 12) = 0;
}

/* ---- the active character (HPPOA_SETPOS) ------------------------------------------------------------------------ */

static uint32_t player_object(void)
{
    uint32_t mgr = MEM32(CHAR_MANAGER), h;
    if (!mgr)
        return 0;
    h = MEM16(mgr + 0xE6);
    if (!h || h >= 0x1000u)
        return 0;
    return MEM32(HANDLE_TABLE + 4u * h);
}

static uint32_t player_node_pos(uint32_t obj)
{
    uint32_t p = hppoa_guest_call(sub_0006AC80, 0x0006AC80u, obj, NULL, 0);
    return p == ZERO_VECTOR ? 0 : p;
}

static void put_xyz(uint32_t a, const float p[3])
{
    MEMF(a) = p[0];
    MEMF(a + 4) = p[1];
    MEMF(a + 8) = p[2];
}

static void setpos_tick(uint32_t now)
{
    static int state, after;   /* 0 waiting, 1 placed: read back for a few ticks, 2 done */
    uint32_t obj, node;
    if (!D.setpos_on || state == 2 || now < D.setpos_ms)
        return;
    obj = player_object();
    if (!obj)
        return;   /* no character yet: try again next tick */
    node = player_node_pos(obj);
    if (state == 0) {
        fprintf(stderr, "[dev] game %u ms: character %08X at %.1f %.1f %.1f -> %.1f %.1f %.1f (HPPOA_SETPOS)\n", now,
                obj, (double)MEMF(obj + 0x4EC), (double)MEMF(obj + 0x4F0), (double)MEMF(obj + 0x4F4),
                (double)D.pos[0], (double)D.pos[1], (double)D.pos[2]);
        if (node)
            put_xyz(node, D.pos);
        put_xyz(obj + 0x4EC, D.pos);
        put_xyz(obj + 0xB8C, D.pos);
        put_xyz(obj + 0xE28, D.pos);
        state = 1;
        return;
    }
    fprintf(stderr, "[dev] game %u ms: character at %.1f %.1f %.1f (node %.1f %.1f %.1f)\n", now,
            (double)MEMF(obj + 0x4EC), (double)MEMF(obj + 0x4F0), (double)MEMF(obj + 0x4F4),
            node ? (double)MEMF(node) : 0.0, node ? (double)MEMF(node + 4) : 0.0, node ? (double)MEMF(node + 8) : 0.0);
    if (++after >= 5)
        state = 2;
}

/* ---- HPPOA_POKE8 ---------------------------------------------------------------------------------------------- */

static void poke_tick(uint32_t now)
{
    static int done;
    int k;
    if (!D.npokes || done || now < D.poke_ms)
        return;
    done = 1;
    for (k = 0; k < D.npokes; k++) {
        fprintf(stderr, "[dev] game %u ms: byte %06X %u -> %u (HPPOA_POKE8)\n", now, D.pokes[k].va,
                MEM8(D.pokes[k].va), D.pokes[k].v);
        MEM8(D.pokes[k].va) = D.pokes[k].v;
    }
}

/* ---- HPPOA_CUTSCENE_LOG --------------------------------------------------------------------------------------- */

static void cstr(char *out, size_t n, uint32_t va)
{
    size_t k;
    for (k = 0; k + 1 < n; k++) {
        char c = va >= 0x10000u ? (char)MEM8(va + k) : 0;
        if (!c)
            break;
        out[k] = (c >= 32 && c < 127) ? c : '?';
    }
    out[k] = 0;
}

void hppoa_dev_screen(uint32_t name_va)
{
    char name[40];
    dev_init();
    if (!D.cut_log)
        return;
    cstr(name, sizeof name, name_va);
    fprintf(stderr, "[screen] game %u ms: %s (mode %u)\n", game_ms(), name, MEM32(SCREEN_MODE));
}

static void cut_log_tick(uint32_t now)
{
    static uint32_t last_cut = 0xFFFFFFFFu, last_idx = 0xFFFFFFFFu, last_room = 0xFFFFFFFFu, beat;
    uint32_t cut, level, obj;
    if (!D.cut_log)
        return;
    if (now - beat >= 5000u) {   /* a heartbeat: game time against the host's, and where the character is */
        struct timespec t;
        beat = now;
        clock_gettime(CLOCK_MONOTONIC, &t);
        obj = player_object();
        fprintf(stderr, "[clock] game %u ms, host %.1f s, screen %u, paused %u", now, t.tv_sec + t.tv_nsec / 1e9,
                MEM32(SCREEN_MODE), MEM8(0x00394FA0u));
        if (obj)
            fprintf(stderr, ", character %.1f %.1f %.1f", (double)MEMF(obj + 0x4EC), (double)MEMF(obj + 0x4F0),
                    (double)MEMF(obj + 0x4F4));
        fputc('\n', stderr);
    }
    cut = MEM32(CUTSCENE_MGR + 0x8C);
    if (cut != last_cut) {
        char name[96] = "";
        const char *base;
        if (cut)
            cstr(name, sizeof name, cut + 0x24);   /* the scene's package path */
        base = strrchr(name, '/');
        fprintf(stderr, "[cutscene] game %u ms: active %08X %s\n", now, cut, cut ? (base ? base + 1 : name) : "(none)");
        last_cut = cut;
    }
    level = MEM32(LEVEL);
    if (level && (MEM32(level + 0xC4) != last_idx || MEM32(level + 0xD0) != last_room)) {
        last_idx = MEM32(level + 0xC4);
        last_room = MEM32(level + 0xD0);
        fprintf(stderr, "[level] game %u ms: module index %d, room %d\n", now, (int)last_idx, (int)last_room);
    }
}

/* ---- HPPOA_CALL ----------------------------------------------------------------------------------------------- */

static uint32_t current_module(void)
{
    uint32_t level = MEM32(LEVEL), base;
    int32_t idx;
    if (!level)
        return 0;
    idx = (int32_t)MEM32(level + 0xC4);
    base = MEM32(level + 0xA8);
    if (idx <= 0 || !base)
        return 0;
    return MEM32(base + (uint32_t)idx * 0x50u + 0x1Cu);
}

/* 1 when done (run or given up). */
static int script_call(const HppoaCall *c, uint32_t now)
{
    uint32_t module = current_module(), s, args[2], found, handle, vm;
    if (!module) {
        if (now < c->ms + 10000u)
            return 0;
        fprintf(stderr, "[dev] game %u ms: %s not called: no level module (HPPOA_CALL)\n", now, c->name);
        return 1;
    }
    s = stack_scratch(0x60);
    memcpy((void *)XBOX_PTR(s), c->name, strlen(c->name) + 1);
    MEM32(s + 0x40) = 0;
    args[0] = s;
    args[1] = s + 0x40;
    found = hppoa_guest_call(sub_0006A300, 0x0006A300u, module, args, 2) & 0xFFu;
    handle = MEM32(s + 0x40);
    if (!found || !handle) {
        uint32_t inner = MEM32(module + 8);
        fprintf(stderr, "[dev] game %u ms: %s not found in module %08X (index %d, lookup %08X) (HPPOA_CALL)\n", now,
                c->name, module, (int)MEM32(MEM32(LEVEL) + 0xC4), inner ? MEM32(MEM32(inner) + 8) : 0);
        return 1;
    }
    vm = hppoa_guest_call(sub_001B8C70, 0x001B8C70u, 0, NULL, 0);
    fprintf(stderr, "[dev] game %u ms: calling %s (module %08X, handle %08X, VM %08X) (HPPOA_CALL)\n", now, c->name,
            module, handle, vm);
    args[0] = handle;
    args[1] = 0;
    hppoa_guest_call(sub_001B88D0, 0x001B88D0u, vm, args, 2);
    fprintf(stderr, "[dev] game %u ms: %s returned; active cutscene %08X\n", game_ms(), c->name,
            MEM32(CUTSCENE_MGR + 0x8C));
    return 1;
}

/* HPPOA_SCRIPT_NAMES: the current module's functions (the lookup 0x18190 on module +8: count +8, objects at [+4],
 * each object's name from its virtual +0x20). */
static void names_tick(uint32_t now)
{
    static int done;
    uint32_t module, inner, n, k;
    if (!D.names_on || done || now < D.names_ms || !(module = current_module()))
        return;
    done = 1;
    inner = MEM32(module + 8);
    n = inner ? MEM32(inner + 8) : 0;
    fprintf(stderr, "[dev] game %u ms: module %08X (index %d) has %u script functions (HPPOA_SCRIPT_NAMES)\n", now,
            module, (int)MEM32(MEM32(LEVEL) + 0xC4), n);
    for (k = 0; k < n && k < 4096; k++) {
        uint32_t obj = MEM32(MEM32(inner + 4) + 4 * k), get = MEM32(MEM32(obj) + 0x20);
        recomp_func_t fn = recomp_lookup(get);
        char name[80];
        if (!fn)
            continue;
        cstr(name, sizeof name, hppoa_guest_call(fn, get, obj, NULL, 0));
        fprintf(stderr, "[dev]   %s\n", name);
    }
}

static void call_tick(uint32_t now)
{
    static int done[MAX_CALLS];
    int k;
    for (k = 0; k < D.ncalls; k++)
        if (!done[k] && now >= D.calls[k].ms)
            done[k] = script_call(&D.calls[k], now);
}

void hppoa_dev_tick(void)
{
    uint32_t now;
    if (!hppoa_dev_any())
        return;
    now = game_ms();
    poke_tick(now);
    cut_log_tick(now);
    setpos_tick(now);
    names_tick(now);
    call_tick(now);
}

/* ---- HPPOA_PAD_MENU ------------------------------------------------------------------------------------------- */

void hppoa_dev_menu_pad(uint32_t state)
{
    static const char *list;
    int button;

    if (!list && !(list = getenv("HPPOA_PAD_MENU")))
        list = "";
    if (!*list || sl_race_steps() >= 0)
        return;
    button = hppoa_menu_press(list, MEM32(HPPOA_GAME_MS));
    memset((void *)XBOX_PTR(state + 4), 0, 18);
    if (button == 's')
        MEM16(state + 4) = 0x10;
    else if (button == 'a')
        MEM8(state + 6) = 255;
}
