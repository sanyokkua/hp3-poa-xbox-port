/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * sound_guard.c -- a guard, not a fix. In one play test (2026-12-23) the EA-XA decoder 0x159740 (thiscall on the decoder:
 * target**, samples; ret 8) was about to read a block at an address outside the console's memory and the game crashed.
 * Who left that address there is not known. A step with such an address decodes silence of the same length instead, and
 * the log gets the voice, the packet and the memory around the decoder, to find the cause. A step with a good address is
 * not touched. HPPOA_SOUND_GUARD_TEST=<game ms> gives one step a bad address, to try the guard.
 *
 * Decoder: +4 samples decoded and not taken yet, +8 samples left in the packet, +0xA0 where the next block is read.
 * Voice (esi at the call from 0x156990): +0x30 player, +0x38 channel. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include "recomp_funcs.h"
#include "hppoa_logic.h"
#include "sound_guard.h"

#define GAME_MS     0x0038BA70u
#define PLAYERS     0x003841CCu    /* 16 pointers */
#define FROM_VOICE  0x001569DFu    /* the return address of the call in 0x156990 */

/* the report reads nothing outside the console's memory */
static int in_ram(uint32_t at, uint32_t bytes)
{
    return hppoa_sound_source_ok(at) && hppoa_sound_source_ok(at + bytes);
}

static void words(const char *what, uint32_t at, uint32_t n)
{
    if (!in_ram(at, n * 4))
        return;
    fprintf(stderr, "[sound]   %s %08X:", what, at);
    for (uint32_t i = 0; i < n; i++)
        fprintf(stderr, " %08X", MEM32(at + 4 * i));
    fputc('\n', stderr);
}

static void report(uint32_t dec, uint32_t voice)
{
    static struct { uint32_t dec, src; } had[8];
    static unsigned said;
    uint32_t src = MEM32(dec + 0xA0), i, c, p, slot, node;

    for (i = 0; i < said; i++)               /* once for a decoder and address, not for each step of the packet */
        if (had[i].dec == dec && had[i].src == src)
            return;
    if (said == 8)
        return;
    had[said].dec = dec;
    had[said++].src = src;
    fprintf(stderr, "[sound] game %u ms: decoder %08X was to read at %08X, outside memory; this packet plays as silence (guard)\n",
            MEM32(GAME_MS), dec, src);
    words("decoder", dec - 0x40, 0x3E);
    if (!voice || !in_ram(voice, 0x3C))
        return;
    words("voice", voice, 0xF);
    i = MEM32(voice + 0x30);
    c = MEM8(voice + 0x38);
    p = i < 16 ? MEM32(PLAYERS + 4 * i) : 0;
    fprintf(stderr, "[sound]   player %u channel %u\n", i, c);
    if (c >= 6 || !in_ram(p, 0x80))
        return;
    words("player", p, 0x1F);
    slot = MEM16(p + 0x28 + 2 * c);          /* the next packet: the one that plays is before it */
    slot = (slot ? slot : MEM16(p + 0x40)) - 1;
    node = p + 0x7C + 32 * slot;
    if (slot >= 256 || !in_ram(node, 32))
        return;
    words("packet", node, 8);
    if (in_ram(MEM32(node + 8) - 4, 4))
        words("chunk", MEM32(MEM32(node + 8) - 4), 12);
}

static int test_now(void)
{
    static int at = -1;
    const char *v;
    if (at < 0)
        at = (v = getenv("HPPOA_SOUND_GUARD_TEST")) ? atoi(v) : 0;
    if (at <= 0 || MEM32(GAME_MS) < (uint32_t)at)
        return 0;
    at = 0;
    return 1;
}

void hppoa_sound_decode(void (*gen)(void))
{
    uint32_t dec = ecx, ret = MEM32(esp), target = MEM32(esp + 4), want = MEM32(esp + 8), sp = esp, src, bytes;

    bytes = hppoa_sound_step_bytes((int32_t)want, (int32_t)MEM32(dec + 8), (int32_t)MEM32(dec + 4));
    if (bytes && test_now())
        MEM32(dec + 0xA0) = 0xBF363185u;
    src = MEM32(dec + 0xA0);
    if (!bytes || hppoa_sound_source_ok(src)) {
        gen();
        return;
    }
    report(dec, ret == FROM_VOICE ? esi : 0);
    bytes = (bytes / 61u * 15u + 7u) & ~3u;  /* zero bytes are blocks of silence, 15 each; on the stack, for this call only */
    esp -= bytes;
    for (uint32_t i = 0; i < bytes; i += 4)
        MEM32(esp + i) = 0;
    MEM32(dec + 0xA0) = esp;
    PUSH32(esp, want);
    PUSH32(esp, target);
    PUSH32(esp, ret);
    gen();
    MEM32(dec + 0xA0) = src;                 /* still bad: the packet's next step comes here too */
    esp = sp + 12;
}
