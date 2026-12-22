/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * guest.h -- calling a lifted guest function from the game layer (include after recomp_funcs.h with
 * RECOMP_GENERATED_CODE). */
#ifndef HPPOA_GUEST_H
#define HPPOA_GUEST_H
#include <stdint.h>

/* Runs the guest function fn (at va) as a call from here: ecx = this, args pushed right to left, a return address for
 * the callee to pop, and every register put back afterwards (any calling convention). The answer is eax. */
static inline uint32_t hppoa_guest_call(void (*fn)(void), uint32_t va, uint32_t this_, const uint32_t *args, int nargs)
{
    RecompCpu saved = g_recomp_cpu;
    uint32_t r;
    int k;
    ecx = this_;
    for (k = nargs - 1; k >= 0; k--)
        PUSH32(esp, args[k]);
    PUSH32(esp, va);
    fn();
    r = eax;
    g_recomp_cpu = saved;
    return r;
}
/* a guest object of n bytes at va inside the title's memory, either view (the step log reads nothing outside it) */
static inline int guest_obj(uint32_t va, uint32_t n)
{
    return (va >= 0x00010000u && va < 0x08000000u - n) || (va >= 0x80000000u && va < 0x84000000u - n);
}

#endif
