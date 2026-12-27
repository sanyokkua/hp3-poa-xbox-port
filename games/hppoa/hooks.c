/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- Harry Potter and the Prisoner of Azkaban's overrides of lifted functions. engine/tools/regen.sh passes
 * this file to the lifter: a `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void
 * sub_XXXXXXXX_gen(void);` keeps the lifted body under that name so a wrapper can call it. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
#include "devtools.h"
#include "tweaks.h"
#include "pause.h"
#include "clock.h"
#include "view.h"
#include "sound_guard.h"
#include "music_gate.h"
#include "hppoa_logic.h"
#include "common/steplock.h"

/* ---- XDK library (bodies in engine/src/xdk) ----------------------------------------------------------------------
 * The title is built with XDK 5849, the version the bodies were written for. Each function below was compared
 * instruction by instruction with NFS Underground 2's and FlatOut's (5849): 0 differences, only absolute addresses
 * moved (checked 2026-12-22). So the bodies apply as they are: device pointer +0x2C / +0x30 (fence at
 * 0x26C541..0x26C54C), the D3D block's +0x1BC flip count (vblank, 0x26DFDE), the DSP scratch [[[ecx+8]+0x10]] + 0x810
 * (0x2B8B18), and the AC'97 reset's call layout (returns 0x2BE426, 0x2BE479, 0x2BE481: offsets 0x14, 0x67, 0x6F).
 * The NABM table at 0x2BF060 holds the same eight words as NFS Underground 2's. */
extern void sub_0026C540_gen(void);   /* D3D: wait for a fence (D3D_BlockOnTime, ret 8) */
extern void sub_0026DF00_gen(void);   /* D3D: vblank handler */
extern void sub_0026E470_gen(void);   /* D3D: PGRAPH software-method handler */
extern void sub_0026D29D_gen(void);   /* D3D: load the DAC palette (ret 4; SetGammaRamp 0x267230 calls it) */
extern void sub_002B8B0D_gen(void);   /* DirectSound: post a command to the DSP */

static const XdkAddrs k_xdk = {
    .d3d_device_ptr = 0x00275FE8u,
    .ac97_nabm_table = 0x002BF060u,
    .ds_lock = sub_002B6710,
    .ds_unlock = sub_002B6732,
    .ac97_rearm = sub_002BE21C,
    .ac97_reset_va = 0x002BE412u,
    .ac97_ret_lock = 0x14, .ac97_ret_rearm = 0x67, .ac97_ret_unlock = 0x6F,
};

/* The C runtime's memmove (memcpy is the same code), linked twice: both copies jump through a register jump table. */
void sub_0013E2F0(void) { xdk_memmove_cdecl(); }
void sub_0013FF20(void) { xdk_memmove_cdecl(); }
static void d3d_fence(void) { xdk_d3d_fence(&k_xdk, sub_0026C540_gen); }
void sub_0026C540(void) { hppoa_view_wait(d3d_fence); }
void sub_0026DF00(void) { xdk_d3d_vblank(sub_0026DF00_gen); }
void sub_0026E470(void) { xdk_d3d_pgraph(sub_0026E470_gen); }
void sub_0026D29D(void) { xdk_d3d_dac_palette(sub_0026D29D_gen); }
void sub_002B8B0D(void) { xdk_dsound_dsp_post(sub_002B8B0D_gen); }
void sub_002BE412(void) { xdk_ac97_reset(&k_xdk); }

/* ---- the step lock (clock.c, engine/src/common/steplock.c) ------------------------------------------------------ */

/* The game thread's entry (CreateThread from the XBE entry 0x111DB): the step lock's game thread. */
extern void sub_00011167_gen(void);
void sub_00011167(void)
{
    hppoa_game_thread_start();
    sub_00011167_gen();
}

/* XAPI QueryPerformanceCounter (stdcall: one LARGE_INTEGER*, returns TRUE; an rdtsc): the game clock wrapper's two
 * calls (returns 0x1A7629, 0x1A763D) read the lock's counter; every other caller the host's. */
extern void sub_00195129_gen(void);
void sub_00195129(void)
{
    uint64_t v;
    if (hppoa_qpc(MEM32(esp), &v)) {
        uint32_t p = MEM32(esp + 4);
        MEM32(p) = (uint32_t)v;
        MEM32(p + 4) = (uint32_t)(v >> 32);
        eax = 1;
        esp += 8;
        return;
    }
    sub_00195129_gen();
}

/* GetTickCount (no arguments; KeTickCount's ms): by return address (clock.c). */
void sub_00195190(void)
{
    uint32_t ret = MEM32(esp);
    eax = hppoa_tick_count(ret, MEM32(MEM32(0x002C7940u)));
    esp += 4;
}

/* D3D Swap (stdcall: flags; ret 4): a present (flags 0 or & 3) is the lock's frame. */
extern void sub_0026A610_gen(void);
void sub_0026A610(void)
{
    hppoa_view_motion(MEM32(esp + 4));
    hppoa_swap(MEM32(esp + 4));
    hppoa_view_frame();
    if (hppoa_skip_swap(MEM32(esp + 4))) {   /* Skip Cutscenes: this frame is not shown */
        esp += 8;
        return;
    }
    sub_0026A610_gen();
}

/* The game clock's tick (thiscall, the clock 0x38BA6C): the load tick rule before it; the task runner's call (return
 * 0x115CF9, once a loop pass on the game thread) writes the step log and runs the timed tools after it. */
extern void sub_001A7450_gen(void);
void sub_001A7450(void)
{
    uint32_t ret = MEM32(esp);
    uint32_t clock = ecx, fixed;
    hppoa_tick_enter(ret);
    fixed = MEM32(clock + 0x14);
    MEM32(clock + 0x14) = hppoa_fps60_fixed(fixed, MEM32(clock), sl_fps60 == 1);
    ecx = clock;
    sub_001A7450_gen();
    MEM32(clock + 0x14) = fixed;      /* the game reads it back (PauseGame keeps it for the way out) */
    hppoa_tick_leave(ret);
    hppoa_view_tick(ret);
}

/* The XAPI timer's callback (stdcall, timeSetEvent's 5 arguments; ret 20): it wakes the 100 Hz thread and re-arms
 * itself. Parked under the lock (the counters follow the lock instead). */
extern void sub_00222B90_gen(void);
void sub_00222B90(void)
{
    if (hppoa_park_timer()) {
        esp += 24;
        return;
    }
    sub_00222B90_gen();
}

/* The timed services' dispatch (cdecl: arg; [0x3836C4] is now). From the service+yield helper 0x1A7A70 (its return
 * 0x1A7A77) the site is that helper's caller, 8 bytes up. In the archive request wait (return 0x14AE6F) ebx holds the
 * request's handle. */
extern void sub_00147BC0_gen(void);
void sub_00147BC0(void)
{
    uint32_t ret = MEM32(esp);
    hppoa_dispatch(ret == 0x001A7A77u ? MEM32(esp + 8) : ret, esp, ebx);
    sub_00147BC0_gen();
}

/* The 100 Hz tick getters: GetTicks [0x3836C0] (off the game thread: the lock's count, memory untouched) and its delta
 * since the last call. */
extern void sub_00147910_gen(void);
void sub_00147910(void)
{
    uint32_t v;
    if (hppoa_hz_offthread(&v)) {
        eax = v;
        esp += 4;
        return;
    }
    hppoa_hz_sync();
    sub_00147910_gen();
}

/* A timed service's registration (cdecl: callback, period, delay): its deadline is now [0x3836C4] + delay, so the
 * counters are brought to the lock's time first. */
extern void sub_00147A60_gen(void);
void sub_00147A60(void)
{
    hppoa_hz_sync();
    sub_00147A60_gen();
}

extern void sub_00147920_gen(void);
void sub_00147920(void)
{
    hppoa_hz_sync();
    sub_00147920_gen();
}

/* An archive / stream worker thread (its slot as the argument): the load sync counts it. */
extern void sub_0014A650_gen(void);
void sub_0014A650(void)
{
    hppoa_worker_started(MEM32(esp + 4));
    sub_0014A650_gen();
}

/* An archive / stream worker's wait for work (0x222580: the object's wait, cdecl), from the worker loop 0x14A650
 * (return 0x14A6FB): idle while in it, for the load sync. */
extern void sub_00222580_gen(void);
void sub_00222580(void)
{
    uint32_t ret = MEM32(esp), obj = MEM32(esp + 4);
    if (ret != 0x0014A6FBu) {
        sub_00222580_gen();
        return;
    }
    hppoa_worker_idle(obj, 1);
    sub_00222580_gen();
    hppoa_worker_idle(obj, 0);
}

/* The archive queue's lock (0x222A40: enter the slot's critical section, cdecl: queue). From the worker before it takes
 * a request (return 0x14A69E) or publishes one it finished (return 0x14A836): the load sync's gate (clock.c). */
extern void sub_00222A40_gen(void);
void sub_00222A40(void)
{
    if (MEM32(esp) == 0x0014A69Eu || MEM32(esp) == 0x0014A836u)
        hppoa_worker_gate(MEM32(esp + 4));
    sub_00222A40_gen();
}

/* The archive request poll (cdecl: handle; 0 pending, else its status): the load sync's point before it (clock.c). */
extern void sub_0014AA70_gen(void);
void sub_0014AA70(void)
{
    hppoa_request_poll(MEM32(esp));
    sub_0014AA70_gen();
}

/* The game's Sleep (cdecl: ms): from the memory card worker's round (return 0x223BA0) the round is counted. */
extern void sub_00147D80_gen(void);
void sub_00147D80(void)
{
    uint32_t ret = MEM32(esp);
    sub_00147D80_gen();
    if (ret == 0x00223BA0u)
        hppoa_card_round();
}

/* The memory card's mailbox poll (cdecl, one argument): the load sync waits for a request's answer first (clock.c). */
extern void sub_002247C0_gen(void);
void sub_002247C0(void)
{
    hppoa_card_poll();
    sub_002247C0_gen();
}

/* ---- research switches (devtools.c; each off unless its HPPOA_* variable is set) ---------------------------------- */

/* The chapter start (cdecl: chapter, room, start point, context): HPPOA_START_CHAPTER rewrites New Game's arguments. */
extern void sub_00115390_gen(void);
void sub_00115390(void)
{
    hppoa_dev_chapter_start();
    hppoa_chapter_start();   /* the step lock's proof tools: a level start (clock.c) */
    sub_00115390_gen();
}

/* Apt native SetTraceControlMode (cdecl: the screen's name): HPPOA_CUTSCENE_LOG logs each screen. */
extern void sub_00020220_gen(void);
void sub_00020220(void)
{
    uint32_t name = MEM32(esp + 4);
    sub_00020220_gen();
    hppoa_dev_screen(name);
}

/* ---- tweaks (tweaks.c) ------------------------------------------------------------------------------------------ */

/* The movie start (thiscall on the movie state: name, flag; ret 8): a logo with Skip Logo Movies is marked. */
extern void sub_001AC0A0_gen(void);
void sub_001AC0A0(void)
{
    uint32_t state = ecx, name = MEM32(esp + 4);
    int was = MEM8(state);
    sub_001AC0A0_gen();
    hppoa_movie_started(name, !was && MEM8(state));
}

/* The Apt Movie command's ask of the player (no arguments; al 0 = finished): a marked logo is stopped and finished. */
extern void sub_0005DE00_gen(void);
void sub_0005DE00(void)
{
    if (hppoa_movie_stop_logo()) {
        eax &= ~0xFFu;
        esp += 4;
        return;
    }
    sub_0005DE00_gen();
}

/* ---- Apt text fit (apt_text.c) --------------------------------------------------------------------------------- */

/* The CRT's _ftol (x87 st0 -> eax, truncated; 737 direct callers): only the text-field builder's height conversion
 * (return 0x1AE3C9), the last call before the builder reads its texture width, changes anything. */
extern void sub_0013E9F8_gen(void);
void sub_0013E9F8(void)
{
    if (MEM32(esp) == 0x001AE3C9u)
        hppoa_apt_text_fit();
    sub_0013E9F8_gen();
}

/* ---- the wide picture (view.c): each a pure pass-through at 4:3 --------------------------------------------------- */

/* D3D SetTransform (stdcall: state, matrix*; ret 8) and SetVertexShaderConstant (fastcall: first register, data; the
 * count on the stack; ret 4): the two ways a projection reaches the GPU. */
extern void sub_002672C0_gen(void);
void sub_002672C0(void) { hppoa_view_transform(sub_002672C0_gen); }
extern void sub_00266BD0_gen(void);
void sub_00266BD0(void) { hppoa_view_constant(sub_00266BD0_gen); }

/* The renderer's projection setter (thiscall: matrix*, flag; ret 8). */
extern void sub_0002F520_gen(void);
void sub_0002F520(void)
{
    hppoa_view_projection(MEM32(esp));
    sub_0002F520_gen();
}

/* D3D SetViewport (stdcall: viewport*; ret 4). */
extern void sub_00267DB0_gen(void);
void sub_00267DB0(void) { hppoa_view_viewport(sub_00267DB0_gen); }

/* An object drawn into a texture with a camera of its own: begin (thiscall: clear flag; ret 4) and end. */
extern void sub_00052FA0_gen(void);
void sub_00052FA0(void)
{
    int target = MEM32(MEM32(ecx + 4)) != 0;   /* without one it leaves the screen bound */
    sub_00052FA0_gen();
    if (target)
        hppoa_view_texture(1);
}
extern void sub_00052FE0_gen(void);
void sub_00052FE0(void)
{
    sub_00052FE0_gen();
    hppoa_view_texture(0);
}

/* The 2D rectangle (thiscall: x, y, w, h, colour, texture, u0, v0, u1, v1) and triangle (x0, y0, x1, y1, x2, y2, colour,
 * texture, ...). */
extern void sub_00032010_gen(void);
void sub_00032010(void) { hppoa_view_rect(sub_00032010_gen); }
extern void sub_00032270_gen(void);
void sub_00032270(void) { hppoa_view_triangle(sub_00032270_gen); }

/* D3D Clear (stdcall, 6 arguments; ret 24). */
extern void sub_00269050_gen(void);
void sub_00269050(void) { hppoa_view_clear(sub_00269050_gen); }

/* What is drawn at the sides: an object's pieces (thiscall: world matrix*, the parent's result; ret 8), an object
 * (thiscall: draw flags; ret 4) and the matrix of the walk through the doors (cdecl, no arguments). */
extern void sub_00041FD0_gen(void);
void sub_00041FD0(void) { hppoa_view_nodes(sub_00041FD0_gen); }
extern void sub_0002C950_gen(void);
void sub_0002C950(void) { hppoa_view_object(sub_0002C950_gen); }
extern void sub_000518D0_gen(void);
void sub_000518D0(void) { hppoa_view_portals(sub_000518D0_gen); }

/* D3D's kick of the pushbuffer (thiscall on the device, no arguments); its wait for a fence is with the XDK's hooks above. */
extern void sub_0026C360_gen(void);
void sub_0026C360(void) { hppoa_view_wait(sub_0026C360_gen); }
/* D3D's allocate and free (stdcall, ret 8): the kernel gives the guest lock away */
extern void sub_00011030_gen(void);
void sub_00011030(void) { hppoa_view_wait(sub_00011030_gen); }
extern void sub_00011050_gen(void);
void sub_00011050(void) { hppoa_view_wait(sub_00011050_gen); }

/* The refracting particles (thiscall on the renderer) and D3D DrawVerticesUP (stdcall: type, count, vertices, stride). */
extern void sub_00030B40_gen(void);
void sub_00030B40(void) { hppoa_view_refraction(sub_00030B40_gen); }
extern void sub_002694D0_gen(void);
void sub_002694D0(void) { hppoa_view_vertices(sub_002694D0_gen); }

/* The decoder of music and speech (thiscall: target**, samples; ret 8): a guard against an address outside memory. */
extern void sub_00159740_gen(void);
void sub_00159740(void) { hppoa_sound_decode(sub_00159740_gen); }

/* The interactive music library: its timer function (cdecl, one argument; the sound thread) and the calls of the game
 * that begin with the library's "somebody is inside" counter. */
extern void sub_0022C5E0_gen(void);
void sub_0022C5E0(void) { hppoa_music_service(sub_0022C5E0_gen); }
extern void sub_0022A4B0_gen(void);
void sub_0022A4B0(void) { hppoa_music_call(sub_0022A4B0_gen); }
extern void sub_0022A740_gen(void);
void sub_0022A740(void) { hppoa_music_call(sub_0022A740_gen); }
extern void sub_0022AA40_gen(void);
void sub_0022AA40(void) { hppoa_music_call(sub_0022AA40_gen); }
extern void sub_0022ABF0_gen(void);
void sub_0022ABF0(void) { hppoa_music_call(sub_0022ABF0_gen); }
extern void sub_0022AE60_gen(void);
void sub_0022AE60(void) { hppoa_music_call(sub_0022AE60_gen); }
extern void sub_0022AF70_gen(void);
void sub_0022AF70(void) { hppoa_music_call(sub_0022AF70_gen); }
extern void sub_0022B070_gen(void);
void sub_0022B070(void) { hppoa_music_call(sub_0022B070_gen); }
extern void sub_0022B290_gen(void);
void sub_0022B290(void) { hppoa_music_call(sub_0022B290_gen); }
extern void sub_0022B9A0_gen(void);
void sub_0022B9A0(void) { hppoa_music_call(sub_0022B9A0_gen); }
extern void sub_0022BF40_gen(void);
void sub_0022BF40(void) { hppoa_music_call(sub_0022BF40_gen); }

/* ---- the settings menu's pause (pause.c) ----------------------------------------------------------------------- */

/* XInputGetState (stdcall: handle, XINPUT_STATE*; ret 8). The pad poll's call (return 0x22A029) for the first
 * connected port that succeeded: the settings menu's Start press goes into the state the game reads next. The pad
 * records are 0x90 bytes from 0x3C5BC0, the handle at +0x88; the host's pad 1 lands in record 2 here (handle at
 * 0x3C5D68), not port 0, so the first record with a handle is taken. */
extern void sub_002C0BA6_gen(void);
void sub_002C0BA6(void)
{
    uint32_t ret = MEM32(esp), handle = MEM32(esp + 4), state = MEM32(esp + 8), first = 0, k;
    sub_002C0BA6_gen();
    if (ret != 0x0022A029u || eax != 0 || !handle)
        return;
    for (k = 0; k < 4 && !first; k++)
        first = MEM32(0x003C5C48u + 0x90u * k);
    if (handle == first) {
        hppoa_pause_pad(state);   /* first: the settings menu's pause press is recorded and replayed with the pad */
        hppoa_pad_state(state);
        hppoa_skip_pad(state);    /* last: the record keeps the press that the game does not see */
    }
}

/* Guest addresses the game's own C code answers for indirect calls (none). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}
