/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- Harry Potter and the Prisoner of Azkaban (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"
#include "nv2a_metal/mtl_renderer.h"

/* The player folder and app name, as 0.1.x: ~/Library/Application Support/Harry Potter Prisoner of Azkaban/. */
const char *game_title(void) { return "Harry Potter Prisoner of Azkaban"; }
const char *game_log_name(void) { return "hppoa"; }

/* The sticks pass as they are for now; the learned range (1) waits for its A/B against the game's 0.25 dead zone. */
int game_stick_range(void) { return 0; }

/* No step lock yet (bring-up): these stand in for engine/src/common/steplock.c, which needs the game's addresses
 * (game_steplock_addrs) and is linked once this game has them. Off: the host paces nothing, the vblank count is not
 * needed, and every present keeps the interval the game asked for. */
int game_steplock_on(void) { return 0; }
void game_steplock_vblank(void) {}
unsigned game_steplock_flip(unsigned asked_interval) { return asked_interval; }

/* The character models feed stage 0's texture again to a later combiner stage (orange faces in 0.1.0): the renderer
 * passes r0 through there (mtl_renderer.h). RECOMP_REPEAT_LAYER=0 turns it off for A/B runs. */
int game_main(void)
{
    nv2a_mtl_set_repeat_layer_fix(1);
    return recomp_boot("Harry Potter and the Prisoner of Azkaban (Xbox)", 0);
}
