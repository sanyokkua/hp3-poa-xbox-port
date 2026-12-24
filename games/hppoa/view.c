/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * view.c -- the wide picture (Picture 16:9 / Screen): Hor+, only in what the GPU gets.
 *
 * The game knows 4:3 only, and its logic reads its own camera matrices: 0x2A5C0 saves view, projection and their
 * product to 0x2FA610 / 0x2FA650 / 0x2FA7C8, from which culls write object fields that gate timed steps. So no matrix
 * the game keeps is widened. Each hook changes a few words of guest memory for the length of one lifted call and puts
 * them back (HppoaPatches); at 4:3 it only calls the lifted function.
 *
 *   projection  the only two ways to the GPU: SetTransform(1) from 0x2F520 and from the state restore 0x33E80, and
 *               shader constants 0x94..0x97 from 0x2F520 (transposed). A perspective's m00 is divided by the factor.
 *   viewport    one narrower than the screen is the map's (0x23D30): squeezed into the 4:3 middle, its projection as is.
 *   texture     0x52FA0..0x52FE0 draws an object into a texture with the projection in force: the game's own is sent
 *               again for it, and the wide one after it.
 *   2D          0x32010 / 0x32270 in 640x480: into the 4:3 middle; plain full-width shapes, the cutscenes' bars and
 *               the parchment bars of the menus and the loading screen stay full, with a black clear beside the picture.
 *   refraction  0x30B40 finds its place in the frame's copy with renderer +0x210 (view x projection): x column.
 *   glow        0x24A9C0 projects by itself: its vertices, and where it samples the frame, move to the middle rule's
 *               place, which is where the wide projection puts the same point.
 *
 *   sides       the game's culls test against the 4:3 view x projection. Widened for drawing only: the test of an object's
 *               pieces inside the draw walk 0x41FD0; the test of a whole object, repeated by its draw step 0x2C950 with
 *               its two result words put back; the walk through the doors 0x52020, whose matrix 0x2FAA78 is its own.
 *               HPPOA_VIEW_SIDES=<sum of 1 pieces, 2 objects, 4 doors> takes them one by one, for tests;
 *               8: objects with a pose too (default: all). The game gives an object a new pose (0x125A00) only when the
 *               4:3 view sees it, and the bones are game state: side_pose() does it for the picture and puts them back.
 *   parked 2D   what lies beside the title's 640 wide screen is cut off there, as the Xbox's screen edge does.
 */
#define RECOMP_GENERATED_CODE 1
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "recomp_funcs.h"
#include "common/steplock.h"
#include "guest.h"
#include "hppoa_logic.h"
#include "view.h"
#include "clock.h"

extern double xbox_video_frame_aspect(void);
extern void sub_002672C0_gen(void);
extern void sub_00266BD0_gen(void);

#define SCREEN_MODE 0x00394FA4u
#define VIEW_PROJ 0x002FA7C8u     /* the saved view x projection the culls test against */
#define DOOR_VIEW_PROJ 0x002FAA78u /* the same for the walk through the doors, built at its start */
#define RENDERER 0x0030F948u   /* the renderer; +8 the screen's width in pixels */

static int s_log = -1;         /* HPPOA_VIEW_LOG: 1 counts, 2 also each shape that is nearly as wide as the screen */
static unsigned s_frames, s_parchment = 0u - 100u;   /* presents; the one a parchment bar was last drawn in */
static int s_inset;            /* the viewport is the map's */
static int s_texture;          /* an object is drawn into a texture */
static int s_wide_sent;        /* the GPU's projection is a widened one */
static int s_have;             /* bit 0: s_proj, bit 1: s_const hold the game's last ones */
static uint32_t s_proj[16], s_const[16];
static struct { unsigned proj, kept, constant, viewport, middle, full, refraction, glow, parked, objects; } s_n;

/* The factor, taken once a frame (hppoa_view_frame): the settings menu changes the shape from another thread, and one
 * camera's two uploads must agree. */
static float s_wide;
static float wide(void)
{
    if (s_wide == 0.0f)
        s_wide = hppoa_view_wide(xbox_video_frame_aspect());
    return s_wide;
}

static void put(HppoaPatches *p, uint32_t va, float v)
{
    uint32_t bits;
    memcpy(&bits, &v, 4);
    hppoa_patch(p, &MEM32(va), bits);
}

/* The matrix (as given to the GPU) belongs to the camera of the whole screen. */
static int widen(const uint32_t *words, int transposed)
{
    float m[16];
    memcpy(m, words, sizeof m);
    return !s_inset && !s_texture && hppoa_view_perspective(m, transposed);
}

static void read_words(uint32_t *to, uint32_t va)
{
    int k;
    for (k = 0; k < 16; k++)
        to[k] = MEM32(va + 4u * k);
}

/* ---- projection ------------------------------------------------------------------------------------------------- */

void hppoa_view_transform(void (*gen)(void))
{
    uint32_t ret = MEM32(esp), m = MEM32(esp + 8);
    HppoaPatches p = { 0 };
    float s;

    if (MEM32(esp + 4) != 1 || (ret != 0x0002F556u && ret != 0x00033EF5u)) {
        gen();
        return;
    }
    if ((s = wide()) == 1.0f) {
        s_have = s_wide_sent = 0;
        gen();
        return;
    }
    read_words(s_proj, m);
    s_have |= 1;
    s_wide_sent = widen(s_proj, 0);
    if (s_wide_sent)
        put(&p, m, MEMF(m) / s);
    s_n.proj += s_wide_sent;
    s_n.kept += !s_wide_sent;
    gen();
    hppoa_unpatch(&p);
}

void hppoa_view_constant(void (*gen)(void))
{
    uint32_t data = edx;
    HppoaPatches p = { 0 };
    float s;

    if (MEM32(esp) != 0x0002F5ECu || (s = wide()) == 1.0f) {
        gen();
        return;
    }
    read_words(s_const, data);
    s_have |= 2;
    if (widen(s_const, 1)) {
        put(&p, data, MEMF(data) / s);
        s_n.constant++;
    }
    gen();
    hppoa_unpatch(&p);
}

/* The game's last projection again, by the rule in force now. The matrix goes below the guest's stack pointer (dead
 * memory), which is put back too. */
static void send_again(void)
{
    RecompCpu cpu = g_recomp_cpu;
    uint32_t kept[16], at, args[2];
    float s = wide(), m00;
    int k;

    if (s == 1.0f || s_have != 3)
        return;
    at = esp - 64u;
    read_words(kept, at);
    esp = at;
    for (k = 0; k < 16; k++)
        MEM32(at + 4u * k) = s_proj[k];
    s_wide_sent = widen(s_proj, 0);
    if (s_wide_sent) {
        m00 = MEMF(at);
        MEMF(at) = m00 / s;
    }
    args[0] = 1;
    args[1] = at;
    hppoa_guest_call(sub_002672C0_gen, 0x002672C0u, 0, args, 2);
    for (k = 0; k < 16; k++)
        MEM32(at + 4u * k) = s_const[k];
    if (widen(s_const, 1)) {
        m00 = MEMF(at);
        MEMF(at) = m00 / s;
    }
    edx = at;
    args[0] = 16;
    hppoa_guest_call(sub_00266BD0_gen, 0x00266BD0u, 0x94, args, 1);
    for (k = 0; k < 16; k++)
        MEM32(at + 4u * k) = kept[k];
    g_recomp_cpu = cpu;
}

void hppoa_view_texture(int on)
{
    if (on == s_texture)
        return;
    s_texture = on;
    send_again();
}

/* ---- viewport --------------------------------------------------------------------------------------------------- */

/* The map puts its projection and camera back (return 0x24811) before the viewport. */
void hppoa_view_projection(uint32_t ret)
{
    if (ret == 0x00024811u)
        s_inset = 0;
}

void hppoa_view_viewport(void (*gen)(void))
{
    uint32_t v = MEM32(esp + 4);   /* x, y, w, h, minz, maxz: 0x2F2F0's local; the renderer's own copy is at +0x984 */
    HppoaPatches p = { 0 };
    float s;

    if (MEM32(esp) == 0x0002F3E3u && !s_texture) {
        int x = (int)MEM32(v), w = (int)MEM32(v + 8), all = (int)MEM32(MEM32(RENDERER) + 8);
        s_inset = hppoa_view_inset(x, w, all);
        if (s_inset && (s = wide()) != 1.0f) {
            hppoa_view_squeeze(&x, &w, all, s);
            hppoa_patch(&p, &MEM32(v), (uint32_t)x);
            hppoa_patch(&p, &MEM32(v + 8), (uint32_t)w);
            s_n.viewport++;
        }
    }
    gen();
    hppoa_unpatch(&p);
}

/* ---- the sides: culls widened for drawing only -------------------------------------------------------------------- */

static int sides(int part)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("HPPOA_VIEW_SIDES");
        on = v && *v ? atoi(v) : 15;
    }
    return (on & part) != 0;
}

/* Row vectors: the clip space's x is the first column. */
static void widen_x(HppoaPatches *p, uint32_t m, float s)
{
    int k;
    for (k = 0; k < 4; k++)
        put(p, m + 16u * k, MEMF(m + 16u * k) / s);
}

void hppoa_view_nodes(void (*gen)(void))
{
    uint32_t ret = MEM32(esp);
    HppoaPatches p = { 0 };
    float s;

    /* 0x424D1, 0x424E4: its own calls for the pieces below, inside the outer one */
    if (ret != 0x000424D1u && ret != 0x000424E4u && s_wide_sent && (s = wide()) != 1.0f && sides(1))
        widen_x(&p, VIEW_PROJ, s);
    gen();
    hppoa_unpatch(&p);
}

/* +0x0C the pose (0x125A00 does nothing without it), +0xB8 the flags, +0xD8 the node, +0x11C the test's result */
/* HPPOA_VIEW_LOG: an object with a pose that only the wide view sees; a line each time it comes back to the sides. */
static void log_posed(uint32_t obj, uint32_t pose, uint32_t flags)
{
    static struct { uint32_t obj, frame; } seen[64];
    static unsigned next;
    unsigned k;
    uint32_t node = MEM32(obj + 0xD8);

    if (s_log <= 0)
        return;
    for (k = 0; k < 64 && seen[k].obj != obj; k++)
        ;
    if (k == 64) {
        k = next++ % 64;
        seen[k].obj = obj;
        seen[k].frame = 0;
    }
    if (!seen[k].frame || s_frames - seen[k].frame > 30)
        fprintf(stderr, "[view] step %ld: posed object %08X at the side: pose %08X flags %08X node %08X at %.1f %.1f %.1f, "
                "anim %08X, %s\n", (long)sl_race_steps() - 1, obj, pose, flags, node, MEMF(node + 0x40), MEMF(node + 0x44),
                MEMF(node + 0x48), MEM32(obj + 0x4C), sides(8) ? "drawn" : "left out");
    seen[k].frame = s_frames;
}

static void *guest_at(uint32_t a) { return (void *)XBOX_PTR(a); }

/* ---- a new pose for one picture ----
 *
 * 0x125A00 (this = object+8: object, 1) samples the object's tracks into its bones: it writes each bone's matrix, its
 * "visible" byte and the buffer 0x37A02C, nothing else (HPPOA_POSE_CHECK=1 compares). object +0xC0 -> { bones, count (16 bits) }. */
#define POSE_BUFFER 0x0037A02Cu
#define POSE_BUFFER_BYTES 0x41D8u   /* up to 0x37E204: behind the buffer, words of the tracks' decoders */

static struct {
    uint32_t obj, list, table, bone[HPPOA_BONES], n;
    int out;                                 /* the game's own values are back while D3D waits */
    uint8_t keep[HPPOA_BONES][HPPOA_BONE_BYTES], ours[HPPOA_BONES][HPPOA_BONE_BYTES], buffer[POSE_BUFFER_BYTES];
} s_pose;

static _Thread_local int t_posing;           /* s_pose is this thread's */

static struct { uint32_t at, n; uint8_t was[0x300]; } s_part[1024];   /* HPPOA_POSE_CHECK */
static unsigned s_parts;

static void check_part(uint32_t at, uint32_t n)
{
    if (at < 0x10000u || at >= 0x84000000u || (at >= 0x04000000u && at < 0x80000000u) || s_parts == sizeof s_part / sizeof s_part[0])
        return;
    s_part[s_parts].at = at;
    s_part[s_parts].n = n;
    memcpy(s_part[s_parts++].was, guest_at(at), n);
}

/* the object, its bones, its tracks and the random numbers' states, before; a line for each new kind of sampler */
static void check_begin(uint32_t obj)
{
    static uint32_t known[64];
    static unsigned n_known;
    uint32_t t = obj + 0x40, layer, k, i;

    s_parts = 0;
    check_part(obj, 0x300);
    check_part(0x00300E88u, 4);
    check_part(0x00385D74u, 4);
    check_part(0x0038ABB0u, 0x300);
    check_part(0x00300E38u, 4);
    check_part(MEM32(t + 0x34), 0x10);
    check_part(MEM32(t + 0x38), 0x10);
    for (i = 0; i < s_pose.n; i++)
        check_part(s_pose.bone[i], 0xB0);
    for (layer = MEM32(t + 0x14); layer && layer != 8; layer = MEM32(layer - 8 + 0xC)) {
        uint32_t l = layer - 8, list = MEM32(l + 0x10);
        check_part(l, 0x40);
        for (k = 0; k < MEM32(l + 0x14); k++) {
            uint32_t e = MEM32(list + 4 * k), c = MEM32(e + 0x20) ? MEM32(e + 0x1C) : 0, s = c ? MEM32(c + 8) : 0, vt = s ? MEM32(s) : 0;
            check_part(e, 0x40);
            check_part(c, 0x40);
            check_part(s, 0x40);
            for (i = 0; i < n_known && known[i] != vt; i++)
                ;
            if (vt && i == n_known && n_known < 64) {
                known[n_known++] = vt;
                fprintf(stderr, "[pose] sampler %08X: %08X %08X\n", vt, MEM32(vt + 4), MEM32(vt + 0x18));
            }
        }
    }
}

static void check_end(const char *when, uint32_t obj, int posed)
{
    static struct { uint32_t type, pose; } kinds[64];
    static unsigned lines, checks, n_kinds;
    unsigned q;
    for (q = 0; q < n_kinds && !(kinds[q].type == MEM32(obj) && kinds[q].pose == MEM32(obj + 0x0C)); q++)
        ;
    if (q == n_kinds && n_kinds < 64) {
        kinds[q].type = MEM32(obj);
        kinds[n_kinds++].pose = MEM32(obj + 0x0C);
        fprintf(stderr, "[pose] kind: type %08X pose %X bones %u\n", MEM32(obj), MEM32(obj + 0x0C), s_pose.n);
    }
    for (unsigned k = 0; k < s_parts; k++)
        for (uint32_t i = 0; i < s_part[k].n; i += 4) {
            uint32_t at = s_part[k].at + i, b;
            if (!memcmp(s_part[k].was + i, guest_at(at), 4))
                continue;
            for (b = 0; posed && b < s_pose.n && !(at >= s_pose.bone[b] + 0x10 && at < s_pose.bone[b] + 0x60); b++)
                ;
            if (!posed && k == 0 && (i == 0xB8 || i == 0xE0 || (i >= 0x1B0 && i < 0x1BC) || i == 0x214 || (i >= 0x1E0 && i < 0x200)))
                continue;                    /* the draw's own words: the flags (put back) and what only 0x2C900 uses */
            if ((!posed || b == s_pose.n) && lines++ < 200)
                fprintf(stderr, "[pose] %s: object %08X (type %08X, pose %X) part %08X +%X changed\n", when, obj, MEM32(obj),
                        MEM32(obj + 0x0C), s_part[k].at, i);
        }
    if (++checks % 2000 == 0)
        fprintf(stderr, "[pose] %u checks, %u unexpected writes, object types and poses so far: %u\n", checks, lines, n_kinds);
}

static int pose_check(void)
{
    static int on = -1;
    return on < 0 ? (on = getenv("HPPOA_POSE_CHECK") != NULL) : on;
}

static void log_foreign(uint32_t obj, uint32_t list, uint32_t n)
{
    static unsigned lines;
    if (lines++ < 20)
        fprintf(stderr, "[view] object %08X: table %08X of %u bones is not its own; not drawn at the side\n", obj, list, n);
}

void xbox_gil_isr_begin(void);              /* kernel.h: no other guest thread at a function's entry until end */
void xbox_gil_isr_end(void);

/* The pose of this moment for an object only the wide view sees; 0: it cannot be put back, so it is not drawn. While the
 * bones hold values the game did not write no other guest thread runs: none is let in at a function's entry until
 * side_pose_end, and for the kernel calls in a draw that give the guest lock away hppoa_view_wait takes the values out. */
static int side_pose(uint32_t obj)
{
    uint32_t list = MEM32(obj + 0xC0), sp = esp, frame = g_ebp, seh = g_seh_ebp;

    if (s_pose.n)
        return 0;                            /* another thread's pose waits for the GPU (hppoa_view_wait) */
    s_pose.n = list ? MEM16(list + 4) : 0;
    if (!s_pose.n)
        return 1;                            /* no bones: nothing to pose */
    if (s_pose.n > HPPOA_BONES)
        return s_pose.n = 0;
    if (MEM32(list) >= 0x80000000u && MEM32(list) <= 0x84000000u - s_pose.n * 4)
        memcpy(s_pose.bone, guest_at(MEM32(list)), s_pose.n * 4);
    else
        s_pose.bone[0] = 0;                  /* no table: fails the test below */
    if (!hppoa_bones_own(obj, s_pose.bone, s_pose.n, guest_at)) {
        log_foreign(obj, list, s_pose.n);
        return s_pose.n = 0;
    }
    s_pose.obj = obj;
    s_pose.list = list;
    s_pose.table = MEM32(list);
    t_posing = 1;
    xbox_gil_isr_begin();
    hppoa_bones_copy(s_pose.keep, s_pose.bone, s_pose.n, 0, guest_at);
    memcpy(s_pose.buffer, guest_at(POSE_BUFFER), sizeof s_pose.buffer);
    if (pose_check())
        check_begin(obj);
    if (!(MEM32(obj + 0xB8) & 0x1000000u)) { /* the game's own condition */
        ecx = obj + 8;
        PUSH32(esp, 1);
        PUSH32(esp, obj);
        PUSH32(esp, 0x00036711u);
        sub_00125A00();
        esp = sp;
        g_ebp = frame;
        g_seh_ebp = seh;
        memcpy(guest_at(POSE_BUFFER), s_pose.buffer, sizeof s_pose.buffer);
    }
    if (pose_check())
        check_end("pose", obj, 1);
    return 1;
}

static void pose_over(void)
{
    s_pose.n = 0;
    t_posing = 0;
    xbox_gil_isr_end();
}

static int pose_still_owned(void)
{
    if (hppoa_bones_same_table(s_pose.obj, s_pose.list, s_pose.table, s_pose.bone, s_pose.n, guest_at) &&
        hppoa_bones_own(s_pose.obj, s_pose.bone, s_pose.n, guest_at))
        return 1;
    log_foreign(s_pose.obj, 0, s_pose.n);
    return 0;
}

static void side_pose_end(uint32_t obj)
{
    if (!t_posing || s_pose.obj != obj)
        return;
    if (pose_still_owned())
        hppoa_bones_copy(s_pose.keep, s_pose.bone, s_pose.n, 1, guest_at);
    if (pose_check())
        check_end("after", obj, 0);
    pose_over();
}

/* D3D's kick of the pushbuffer and its wait for a fence spin or sleep until the GPU is done; its allocator (0x11030, 0x11050)
 * calls the kernel. Other guest threads run meanwhile. */
void hppoa_view_wait(void (*gen)(void))
{
    if (!t_posing || s_pose.out) {           /* another thread's pose, or a wait within a wait */
        gen();
        return;
    }
    hppoa_bones_out(s_pose.ours, s_pose.keep, s_pose.bone, s_pose.n, guest_at);
    s_pose.out = 1;
    gen();
    s_pose.out = 0;
    if (pose_still_owned())
        hppoa_bones_in(s_pose.ours, s_pose.keep, s_pose.obj, s_pose.bone, s_pose.n, guest_at);
    else
        pose_over();
}

/* HPPOA_POSE_CHECK, an object the game sees and has just posed: the pose made here must be the same, bone for bone, so
 * nothing jumps when an object passes from the sides into the 4:3 view. */
static void check_same_pose(uint32_t obj)
{
    static unsigned calls, same, other;
    uint32_t r[7] = { eax, ecx, edx, ebx, esi, edi, esp }, off = 0;

    if (++calls % 7 || (MEM32(obj + 0xB8) & 0x1000000u) || !side_pose(obj) || !s_pose.n)
        return;
    for (uint32_t i = 0; i < s_pose.n; i++)
        off += memcmp(s_pose.keep[i], guest_at(s_pose.bone[i] + HPPOA_BONE_FROM), HPPOA_BONE_BYTES) != 0;
    if (off) {
        static struct { uint32_t obj; unsigned lines; } who[32];
        unsigned k;
        for (k = 0; k < 31 && who[k].obj && who[k].obj != obj; k++)
            ;
        who[k].obj = obj;
        if (who[k].lines++ < 8) {
            fprintf(stderr, "[pose] step %ld: object %08X (pose %X): %u of %u bones differ from the game's pose:", (long)sl_race_steps(),
                    obj, MEM32(obj + 0x0C), off, s_pose.n);
            for (uint32_t i = 0; i < s_pose.n; i++) {
                float most = 0;
                for (uint32_t w = 0; w < 16; w++) {
                    float was, d;
                    memcpy(&was, s_pose.keep[i] + 4 * w, 4);
                    d = was - MEMF(s_pose.bone[i] + HPPOA_BONE_FROM + 4 * w);
                    most = d > most ? d : -d > most ? -d : most;
                }
                if (most > 0)
                    fprintf(stderr, " %u by %.3f", i, most);
            }
            fputc('\n', stderr);
        }
        other++;
    }
    same += !off;
    if ((same + other) % 2000 == 0)
        fprintf(stderr, "[pose] seen objects: %u poses the same, %u different\n", same, other);
    side_pose_end(obj);
    eax = r[0]; ecx = r[1]; edx = r[2]; ebx = r[3]; esi = r[4]; edi = r[5]; esp = r[6];
}

void hppoa_view_object(void (*gen)(void))
{
    uint32_t obj = ecx, flags = MEM32(obj + 0xB8), result = MEM32(obj + 0x11C), pose = MEM32(obj + 0x0C), list = MEM32(obj + 0xC0);
    HppoaPatches p = { 0 };
    float s;

    if (pose && (flags & 0x200000u) && pose_check())
        check_same_pose(obj);
    if (!s_wide_sent || (s = wide()) == 1.0f || !sides(2) ||
        !hppoa_view_retest(flags, MEM32(obj + 0xD8), pose, sides(8) || s_log > 0)) {
        gen();
        return;
    }
    widen_x(&p, VIEW_PROJ, s);
    PUSH32(esp, 0x0002C950u);
    sub_0002B040();
    hppoa_unpatch(&p);
    MEM32(obj + 0xB8) = flags | (MEM32(obj + 0xB8) & 0x200000u);   /* only "seen": it marks the object tested as well */
    if (pose && (MEM32(obj + 0xB8) & 0x200000u)) {
        log_posed(obj, pose, flags);
        if (!sides(8) || !side_pose(obj))
            MEM32(obj + 0xB8) = flags;
    }
    s_n.objects += (MEM32(obj + 0xB8) & 0x200000u) != 0;
    ecx = obj;
    gen();
    side_pose_end(obj);
    if (MEM32(obj + 0xC0) != list)
        return;                              /* freed during a wait: not this object any more */
    /* "seen" goes, and bit 2, which only a draw takes away, is as the 4:3 view leaves it */
    MEM32(obj + 0xB8) = (MEM32(obj + 0xB8) & ~0x200002u) | (flags & 2u);
    MEM32(obj + 0x11C) = result;
}

void hppoa_view_portals(void (*gen)(void))
{
    float s = wide();
    HppoaPatches p = { 0 };

    gen();
    if (s != 1.0f && !s_texture && sides(4))
        widen_x(&p, DOOR_VIEW_PROJ, s);   /* kept: the walk reads it next, and the next walk builds it anew */
}

/* ---- 2D ---------------------------------------------------------------------------------------------------------- */

static void log_wide_shape(uint32_t ret, uint32_t args, float x0, float x1, uint32_t texture, int full)
{
    static uint32_t seen[2048];
    static unsigned n;
    uint32_t mode = MEM32(SCREEN_MODE), h = ret ^ mode * 1009u ^ (uint32_t)(int)x0 * 31u ^ (uint32_t)(int)x1 * 131u ^ texture * 7u ^ MEM32(args + 4) * 13u;
    unsigned k;
    if (s_log != 2 || x1 - x0 <= 500.0f || n == 2048)
        return;
    for (k = 0; k < n; k++)
        if (seen[k] == h)
            return;
    seen[n++] = h;
    fprintf(stderr, "[view] frame %u screen %u load %u ", s_frames, mode, MEM8(0x00310141u));
    fprintf(stderr, "2D from %08X: x %.2f..%.2f texture %08X: %s; args", ret, x0, x1, texture,
            full ? "full" : "middle");
    for (k = 0; k < 14; k++)
        fprintf(stderr, " %08X", MEM32(args + 4u * k));
    fprintf(stderr, "\n");
}

/* D3D Clear (stdcall: count, rectangles, flags, colour, z, stencil). The title's frame clears from 0x314xx (0x31505). */
void hppoa_view_clear(void (*gen)(void))
{
    HppoaPatches p = { 0 };
    static uint32_t last;
    uint32_t h = MEM32(esp) ^ MEM32(esp + 16) * 31u ^ MEM32(SCREEN_MODE) * 1009u;
    if (s_log == 2 && (MEM32(esp + 12) & 0xF0u) && h != last) {
        last = h;
        fprintf(stderr, "[view] frame %u screen %u load %u clear from %08X: colour %08X flags %X rects %u\n", s_frames,
                MEM32(SCREEN_MODE), MEM8(0x00310141u), MEM32(esp), MEM32(esp + 16), MEM32(esp + 12), MEM32(esp + 4));
    }
    if (MEM32(esp) == 0x00031505u && wide() != 1.0f)
        hppoa_patch(&p, &MEM32(esp + 16), hppoa_view_clear_colour(MEM32(esp + 16), MEM32(SCREEN_MODE), s_frames - s_parchment));
    gen();
    hppoa_unpatch(&p);
}

void hppoa_view_rect(void (*gen)(void))
{
    HppoaPatches p = { 0 };
    float s = wide();

    /* 0x20D8FD: the full-screen effect, a picture of the whole view */
    if (s != 1.0f && !s_texture && MEM32(esp) != 0x0020D8FDu) {
        float x = MEMF(esp + 4), w = MEMF(esp + 12);
        int full = hppoa_view_full_width(x, x + w, MEM32(esp + 24) != 0);
        log_wide_shape(MEM32(esp), esp + 4, x, x + w, MEM32(esp + 24), full);
        if (full)
            s_n.full++;
        else {
            float u0 = MEMF(esp + 0x1C), u1 = MEMF(esp + 0x24);
            if (!hppoa_view_clip_rect(&x, &w, &u0, &u1))
                x = w = 0.0f;
            put(&p, esp + 4, hppoa_view_mid(x, s));
            put(&p, esp + 12, w / s);
            put(&p, esp + 0x1C, u0);
            put(&p, esp + 0x24, u1);
            s_n.middle++;
        }
    }
    gen();
    hppoa_unpatch(&p);
}

/* The triangle cut at the 640 wide screen's edges and put in the middle: one call a piece, each with the title's own
 * arguments but for the places (+4, x and y by turns) and the texture's (+0x24, u and v), the last in the title's call. */
static void triangle_middle(void (*gen)(void), float s, int shade)
{
    enum { FRAME = 64 };   /* the return address and 15 arguments */
    HppoaVert in[3], out[5];
    uint32_t self = ecx, at = esp, k, w;
    int n, i;

    for (k = 0; k < 3; k++) {
        in[k].x = MEMF(at + 4 + 8 * k);
        in[k].y = MEMF(at + 8 + 8 * k);
        in[k].u = MEMF(at + 0x24 + 8 * k);
        in[k].v = MEMF(at + 0x28 + 8 * k);
    }
    for (i = 0; shade && i < 2; i++) {
        hppoa_view_side_strip(in, i, s, out);
        esp = at - FRAME;
        for (w = 0; w < FRAME; w += 4)
            MEM32(esp + w) = MEM32(at + w);
        for (k = 0; k < 3; k++) {
            MEMF(esp + 4 + 8 * k) = out[k].x;
            MEMF(esp + 0x24 + 8 * k) = out[k].u;
        }
        ecx = self;
        gen();
        esp = at;
    }
    n = hppoa_view_clip(in, out);
    s_n.middle++;
    s_n.parked += n == 0;
    if (n == 0) {                       /* one with no area: the title's state changes stay */
        n = 3;
        out[0] = out[1] = out[2] = in[0];
    }
    for (i = 1; i + 1 < n; i++) {
        const HppoaVert *c[3] = { &out[0], &out[i], &out[i + 1] };
        int last = i + 2 == n;
        if (!last) {
            esp = at - FRAME;
            for (w = 0; w < FRAME; w += 4)
                MEM32(esp + w) = MEM32(at + w);
        }
        for (k = 0; k < 3; k++) {
            MEMF(esp + 4 + 8 * k) = hppoa_view_mid(c[k]->x, s);
            MEMF(esp + 8 + 8 * k) = c[k]->y;
            MEMF(esp + 0x24 + 8 * k) = c[k]->u;
            MEMF(esp + 0x28 + 8 * k) = c[k]->v;
        }
        ecx = self;
        gen();
        if (!last)
            esp = at;
    }
}

void hppoa_view_triangle(void (*gen)(void))
{
    HppoaPatches p = { 0 };
    float s = wide();

    if (s != 1.0f && !s_texture) {
        float a = MEMF(esp + 4), b = MEMF(esp + 12), c = MEMF(esp + 20);
        float lo = a < b ? a : b, hi = a < b ? b : a;
        int full;
        lo = c < lo ? c : lo;
        hi = c > hi ? c : hi;
        float d = MEMF(esp + 8), e = MEMF(esp + 16), f = MEMF(esp + 24);
        float top = d < e ? d : e, bottom = d < e ? e : d;
        top = f < top ? f : top;
        bottom = f > bottom ? f : bottom;
        if ((full = hppoa_view_parchment(lo, hi, top, bottom)))
            s_parchment = s_frames;
        full = full || hppoa_view_full_width(lo, hi, MEM32(esp + 32) != 0) ||
               hppoa_view_bar(lo, hi, top, bottom, MEM32(SCREEN_MODE));
        log_wide_shape(MEM32(esp), esp + 4, lo, hi, MEM32(esp + 32), full);
        if (full)
            s_n.full++;
        else {
            triangle_middle(gen, s, MEM32(esp + 32) && hppoa_view_shade(lo, hi, top, bottom, MEM32(SCREEN_MODE)));
            return;
        }
    }
    gen();
    hppoa_unpatch(&p);
}

/* ---- effects that project by themselves ------------------------------------------------------------------------- */

void hppoa_view_refraction(void (*gen)(void))
{
    uint32_t m = ecx + 0x210u;
    HppoaPatches p = { 0 };
    float s = wide();
    int k;

    if (s != 1.0f && s_wide_sent) {
        for (k = 0; k < 4; k++)
            put(&p, m + 16u * k, MEMF(m + 16u * k) / s);
        s_n.refraction++;
    }
    gen();
    hppoa_unpatch(&p);
}

/* The glow 0x24A9C0's draws of 4 vertices (x at +0, u at +0x14 of 0x1C): the lamp's box into the occlusion mask
 * (0x24B116, 0x24B1A3), the box copied out of the frame (0x24B382; u in the frame's pixels) and the glow (0x24B8C4). */
void hppoa_view_vertices(void (*gen)(void))
{
    uint32_t ret = MEM32(esp), at = MEM32(esp + 12);
    HppoaPatches p = { 0 };
    float s;
    int k;

    if ((ret == 0x0024B116u || ret == 0x0024B1A3u || ret == 0x0024B382u || ret == 0x0024B8C4u) && s_wide_sent &&
        (s = wide()) != 1.0f) {
        at += ret == 0x0024B382u ? 0x14u : 0u;
        for (k = 0; k < 4; k++)
            put(&p, at + 0x1Cu * k, hppoa_view_mid(MEMF(at + 0x1Cu * k), s));
        s_n.glow++;
    }
    gen();
    hppoa_unpatch(&p);
}

/* HPPOA_MOTION_LOG=<file>: a line at each counted Swap with what this picture was drawn from: the step, the game ms, the
 * host's monotonic us, the pad as last read (digital buttons, left stick, the eight analog buttons), the view matrix and
 * the player's place. A value equal to the line before was not advanced for this picture. */
void hppoa_view_motion(uint32_t flags)
{
    static FILE *f;
    static int on = -1;
    struct timespec t;
    uint32_t obj, k, pad[4];

    if (on < 0) {
        const char *e = getenv("HPPOA_MOTION_LOG");
        f = e && *e ? fopen(e, "w") : NULL;
        on = f != NULL;
    }
    if (!on || !hppoa_swap_is_frame(flags) || !hppoa_on_game_thread())
        return;
    obj = hppoa_player();
    clock_gettime(CLOCK_MONOTONIC, &t);
    hppoa_pad_seen(pad);
    fprintf(f, "%ld %u %lld %04x %08x %08x%08x", sl_race_steps(), MEM32(0x0038BA70u),
            (long long)t.tv_sec * 1000000 + t.tv_nsec / 1000, pad[0], pad[1], pad[2], pad[3]);
    for (k = 0; k < 16; k++)
        if (k % 4 != 3)
            fprintf(f, " %.6g", MEMF(0x002FA610u + 4u * k));
    if (guest_obj(obj, 0x500u))
        fprintf(f, " %.6g %.6g %.6g", MEMF(obj + 0x4EC), MEMF(obj + 0x4F0), MEMF(obj + 0x4F4));
    fputc('\n', f);
}

/* ---- once a frame, and the proof tools -------------------------------------------------------------------------- */

void hppoa_view_frame(void)
{
    s_frames++;
    s_wide = hppoa_view_wide(xbox_video_frame_aspect());
    if (s_log < 0) {
        const char *v = getenv("HPPOA_VIEW_LOG");
        s_log = v ? atoi(v) : 0;
    }
    if (s_log <= 0 || s_frames % 300)
        return;
    fprintf(stderr, "[view] frame %u wide %.4f: projections %u wide %u kept, constants %u, map viewports %u, 2D %u middle "
            "%u full %u parked, refraction %u, glow %u, side objects %u\n", s_frames, s_wide, s_n.proj, s_n.kept, s_n.constant, s_n.viewport,
            s_n.middle, s_n.full, s_n.parked, s_n.refraction, s_n.glow, s_n.objects);
    memset(&s_n, 0, sizeof s_n);
}

/* HPPOA_VIEW_SNAP=<tick>,... with HPPOA_VIEW_SNAP_DIR: the guest's memory (RAM from 0x10000, then the contiguous window
 * at 0x80000000) after that line of the step log: <dir>/m<tick>.bin, so
 * runs in two picture shapes can be compared. Reads only. */
void hppoa_view_tick(uint32_t ret)
{
    static const char *list = "", *dir;
    static int ready;
    const char *p;
    char name[600], *end;
    long tick = sl_race_steps() - 1;   /* the line just written */
    FILE *f;

    if (ret != 0x00115CF9u || tick < 0)
        return;
    if (!ready) {
        ready = 1;
        dir = getenv("HPPOA_VIEW_SNAP_DIR");
        list = dir && getenv("HPPOA_VIEW_SNAP") ? getenv("HPPOA_VIEW_SNAP") : "";
    }
    for (p = list; *p; p = *end == ',' ? end + 1 : end) {
        if (strtol(p, &end, 10) != tick || end == p) {
            if (end == p)
                break;
            continue;
        }
        snprintf(name, sizeof name, "%s/m%06ld.bin", dir, tick);
        if ((f = fopen(name, "wb")) != NULL) {
            fwrite((const void *)XBOX_PTR(0x00010000u), 1, 0x03FF0000u, f);
            fwrite((const void *)XBOX_PTR(0x80000000u), 1, 0x04000000u, f);
            fclose(f);
        }
    }
}
