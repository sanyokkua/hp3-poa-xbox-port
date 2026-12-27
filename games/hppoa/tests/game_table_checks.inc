// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// Harry Potter and the Prisoner of Azkaban: its part of games/common/tests/table_test.cpp.

// Picture defaults to the Xbox's 4:3: the wide shapes are experimental (docs/settings-audit-hppoa.md).
static const char *const kPictureDefault = "4:3";

static void game_table_checks(const OverlayRow *) {
  CHECK(find("Aspect Ratio"));
  // The rows that change the game are off until the player turns them on.
  for (const char *name : {"Frame Rate", "Skip Logo Movies", "Skip Cutscenes"}) {
    const OverlayRow *r = find(name);
    CHECK(r && r->def == 0);
  }
  // Resolution Scale starts at the best step for the display, no higher than the smooth-60 cap (game.cmake, 3x), and at
  // 2x when the display is unknown.
  CHECK(GAME_SCALE_SMOOTH_MAX == 3);
  g_disp_w = 3456; g_disp_h = 2234;
  const OverlayRow *rs = find("Resolution Scale");
  CHECK(rs && std::string(rs->values[rs->def]) == "300");
  g_disp_w = g_disp_h = 0;
  rs = find("Resolution Scale");
  CHECK(rs && std::string(rs->values[rs->def]) == "200");
}
