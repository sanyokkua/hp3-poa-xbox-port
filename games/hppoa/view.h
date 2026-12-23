/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * view.h -- the wide picture (Picture 16:9 / Screen). gen is the lifted function the hook replaces. */
#ifndef HPPOA_VIEW_H
#define HPPOA_VIEW_H
#include <stdint.h>

void hppoa_view_transform(void (*gen)(void));    /* 0x2672C0 */
void hppoa_view_constant(void (*gen)(void));     /* 0x266BD0 */
void hppoa_view_projection(uint32_t ret);        /* before 0x2F520 */
void hppoa_view_viewport(void (*gen)(void));     /* 0x267DB0 */
void hppoa_view_texture(int on);                 /* after 0x52FA0 (1, with a target) and 0x52FE0 (0) */
void hppoa_view_clear(void (*gen)(void));        /* 0x269050 */
void hppoa_view_rect(void (*gen)(void));         /* 0x32010 */
void hppoa_view_triangle(void (*gen)(void));     /* 0x32270 */
void hppoa_view_nodes(void (*gen)(void));        /* 0x41FD0 */
void hppoa_view_object(void (*gen)(void));       /* 0x2C950 */
void hppoa_view_portals(void (*gen)(void));      /* 0x518D0 */
void hppoa_view_refraction(void (*gen)(void));   /* 0x30B40 */
void hppoa_view_vertices(void (*gen)(void));     /* 0x2694D0 */
void hppoa_view_wait(void (*gen)(void));         /* 0x26C360, 0x26C540 */
void hppoa_view_frame(void);                     /* each Swap: the frame's factor; HPPOA_VIEW_LOG's counts */
void hppoa_view_motion(uint32_t flags);          /* before each Swap: HPPOA_MOTION_LOG */
void hppoa_view_tick(uint32_t ret);              /* after the clock's tick 0x1A7450: HPPOA_VIEW_SNAP */
#endif
