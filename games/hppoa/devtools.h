/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * devtools.h -- research switches (devtools.c lists them), all off unless their HPPOA_* variable is set. */
#ifndef HPPOA_DEVTOOLS_H
#define HPPOA_DEVTOOLS_H
#include <stdint.h>

#define HPPOA_GAME_MS 0x0038BA70u   /* the game clock 0x38BA6C (0x1A7540): accumulated game ms at +4 */

int hppoa_dev_any(void);                   /* any dev switch set (read once) */
void hppoa_dev_chapter_start(void);        /* at the chapter start 0x115390's entry: HPPOA_START_CHAPTER */
void hppoa_dev_tick(void);                 /* after the task runner's clock tick: the timed tools */
void hppoa_dev_menu_pad(uint32_t state);   /* before the pad tools see a pad 1 read: HPPOA_PAD_MENU */
void hppoa_dev_screen(uint32_t name_va);   /* after SetTraceControlMode 0x20220: HPPOA_CUTSCENE_LOG */
#endif
