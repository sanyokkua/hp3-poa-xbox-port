/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- Harry Potter and the Prisoner of Azkaban (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

/* The player folder and app name, as 0.1.x: ~/Library/Application Support/Harry Potter Prisoner of Azkaban/. */
const char *game_title(void) { return "Harry Potter Prisoner of Azkaban"; }
const char *game_log_name(void) { return "hppoa"; }

/* The sticks pass as they are for now; the learned range (1) waits for its A/B against the game's 0.25 dead zone. */
int game_stick_range(void) { return 0; }

/* The step lock: engine/src/common/steplock.c with this game's addresses (clock.c). */

int game_main(void)
{
    return recomp_boot("Harry Potter and the Prisoner of Azkaban (Xbox)", 0);
}
