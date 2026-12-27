// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// options.cpp: Harry Potter and the Prisoner of Azkaban's table for the settings overlay (overlay/overlay_options.h;
// spec: porting-kit docs/settings-overlay.md). Bring-up table: the rows that act only on the shared renderer, host and
// audio (games/common/engine_rows.inc), Resolution Scale from the title's 640x480 display (its 3D is drawn at that size
// too, measured), and Picture (view.c; the wide shapes are experimental, 4:3 is the default). Tweaks: Skip Logo Movies (tweaks.c). Each row still needs its proof in
// docs/settings-audit-hppoa.md.
#include <cstdlib>
#include <string>

#include "core/resolution_scale.h"
#include "overlay.h"
#include "overlay_options.h"

#ifndef PORT_COMMIT
#define PORT_COMMIT "local"
#endif
#ifndef GAME_SCALE_SMOOTH_MAX   // game.cmake: the highest step measured at a steady 60 fps (0: no cap)
#define GAME_SCALE_SMOOTH_MAX 0
#endif

using namespace ov;

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

extern "C" {
void nv2a_mtl_post_reload(void);
void xa2_set_master_volume(float v);
void game_picture_set(const char *screen);   // apple/mac_main.c
extern volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
extern volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square;
void xbox_pad_set_vibration(int on);   // common/xbox_pad.cpp
volatile int hppoa_skip_cutscenes = -1;   // tweaks.c reads it
extern volatile int sl_fps60_want;        // steplock.c; clock.c takes it over
}

#include "../common/engine_rows.inc"

// Picture: 4:3 is the Xbox's own and the default; the wide shapes (view.c) are experimental until proven in play.
static const char *const k_screen[] = {"4:3", "16:9", "Screen"};
static const char *const k_screen_v[] = {"4:3", "fit", "screen"};
static void apply_picture(int choice, int at_start) {   // at start the host has set the shape already
  if (choice < 0 || choice >= COUNT(k_screen)) choice = 0;
  if (!at_start) game_picture_set(k_screen_v[choice]);
}

// ---- Resolution Scale ----
// The base is the title's 640x480 display; its 3D is drawn at 640x480 too (measured in the running game). The tiers go
// by lines.
enum { BASE_W = 640, BASE_H = 480, MAX_SCALE = 8, ROW_SCALE_AT = 1 };
static const char *k_scale_n[MAX_SCALE] = {"1x", "2x", "3x", "4x", "5x", "6x", "7x", "8x"};   // sizes added each frame
static const char *const k_scale_n_v[] = {"100", "200", "300", "400", "500", "600", "700", "800"};
static int scale_row_update(void);
static void apply_scale_n(int choice, int) { nv2a_vk_scale_pct = 100 * (choice + 1); }

static void vibration_apply(int choice, int) { xbox_pad_set_vibration(choice); }
static void skip_cutscenes_apply(int choice, int) { hppoa_skip_cutscenes = choice; }

static void fps60_apply(int choice, int) { sl_fps60_want = choice; }

static OverlayRow g_rows[] = {
  ROW_DISPLAY
  {OV_GRAPHICS, 0, "Resolution Scale",
   "Draws the game's 3D, the HUD and the menus at a multiple of the Xbox's own size (640×480): "
   "real extra detail, not a stretched picture.",
   "Sharper edges and text.",   /* rewritten each frame by scale_row_update */
   "Each step costs more graphics power. Steps above the best one for your display only smooth edges. Movies keep "
   "their own size.",
   k_scale_n, MAX_SCALE, 1 /* the display's best step: overlay_game_rows */, 0, 0, "HPPOA_SCALE", k_scale_n_v, apply_scale_n, 0, 0, 0, 0, scale_row_update},
  {OV_GRAPHICS, 0, "Aspect Ratio",
   "Chooses the shape of the picture. 4:3 is the Xbox's own. 16:9 and Screen are experimental.",
   "4:3: the picture as on the Xbox, with bars at the sides on a wide display. 16:9 shows more at the sides; Screen "
   "fills your display, up to 16:9. The HUD, the menus and the movies stay in the middle.",
   "Experimental, not fully tested. The game itself sees only the 4:3 part: a head can turn a little as a person comes "
   "in from the side, and something at the sides may still appear late.",
   k_screen, COUNT(k_screen), 0, 0, 0, "RECOMP_SCREEN", k_screen_v, apply_picture, 0, 0, 0, 0, 0},
  ROW_SHOW_FPS
  ROW_FPS_CORNER
  ROW_FPS_SIZE
  {OV_GRAPHICS, "Quality", "Anti-Aliasing",
   "Smooths the jagged edges of the picture.",
   "Cleaner edges on Harry, the walls and the furniture.",
   "A little slower on older Macs. Small text in the HUD gets a touch softer.",
   k_off_on, COUNT(k_off_on), 1, 0, 0, "HPPOA_FXAA", k_01, apply_fxaa, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Anisotropic Filtering",
   "Keeps textures sharp when you see them at a slant.",
   "Floors and walls far down a corridor stay clearer. Textures the game made without smaller copies do not change.",
   "16x costs a little speed on older Macs.",
   k_aniso, COUNT(k_aniso), 4, 0, 0, "HPPOA_ANISO", k_aniso_v, apply_aniso, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, "Look", "Gamma",
   "Changes how bright the whole picture is.",
   "Original is the Xbox's look, with the game's own screen curve. Modern is brighter, so dark corridors and the "
   "night are easier to see. Warm is yellower and darker.",
   "Movies and menus change too.",
   k_gamma, COUNT(k_gamma), 0, 0, 0, "RECOMP_GAMMA", k_gamma_v, apply_gamma, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Bloom",
   "Bloom adds a soft glow around bright things: torches, candles, windows and the sky.",
   "A soft haze round torches, lamps and bright windows; a room with no bright light hardly changes. The HUD, the "
   "menu panels and the movies do not change.",
   "Costs a little speed, mostly at big scales.",
   k_fx, COUNT(k_fx), 0, 0, 0, "RECOMP_EFFECTS", k_fx_v, apply_fx, 0, 0, 0, 0, 0},
  ROWS_LOOK
  {OV_SOUND, 0, "Master Volume",
   "Sets how loud the whole game is.", "Music, speech and sound effects all change together, movies too.",
   "None. The game's own volume options still work on top.",
   k_pct, COUNT(k_pct), 10, 0, 0, "RECOMP_VOLUME", k_pct_v, apply_volume, 0, 0, 0, 0, 0},
  ROW_MUTE
  {OV_CONTROLS, 0, "Vibration",
   "Lets the game rumble your controller.",
   "You feel the pad shake when the game asks for it, as on the Xbox.",
   "None. Off keeps the motors still; the game does not notice. Pads without motors never shake.",
   k_off_on, COUNT(k_off_on), 1, 0, 0, "RECOMP_VIBRATION", k_01, vibration_apply, 0, 0, 0, 0, 0},
  {OV_TWEAKS, 0, "Skip Logo Movies",
   "Does not play the EA and Warner Bros. logo movies when the game starts.",
   "At the next start the legal screen comes straight away; the intro movie and the menu's movies still play.",
   "None for the game: it carries on as if the logos had played to their end. Read at start: restart the game.",
   k_off_on, COUNT(k_off_on), 0, 1, 1, "HPPOA_SKIP_LOGOS", k_01, 0, 0, 0, 0, 0, 0},
  {OV_TWEAKS, 0, "Skip Cutscenes",
   "Lets you run through a story scene: press Start or Back while it plays.",
   "The scene races by without sound and ends where it always ends; then the game goes on at its normal speed. The "
   "next scene plays until you press again.",
   "You miss the story. A scene is not cut off, so a long one still takes a few seconds.",
   k_off_on, COUNT(k_off_on), 0, 0, 1, "HPPOA_SKIP_CUTSCENES", k_01, skip_cutscenes_apply, 0, 0, 0, 0, 0},
  {OV_TWEAKS, 0, "Frame Rate",
   "Shows 60 pictures a second instead of the Xbox's 30. Experimental: it changes the game.",
   "Movement looks smoother. The game runs at its normal speed.",
   "The game moves with each picture, so every step is half as long and movement differs slightly from the Xbox. From 4x "
   "Resolution Scale up, some pictures take too long for 60 (measured on an Apple M1 Pro).",
   k_rate, COUNT(k_rate), 0, 0, 1, "HPPOA_FPS60", k_01, fps60_apply, 0, 0, 0, 0, 0},
  ROW_KEYBOARD("Arrows or WASD move Harry and the menus; Enter acts and selects, Esc goes back, Tab opens the inventory. P is Start: it passes the title screen and pauses. The full list is under Controls.")
};

// The picture's shape the Picture row asks for (RECOMP_SCREEN; Screen follows the display, from 4:3 up to 16:9).
static void picture_shape(int dw, int dh, int *aw, int *ah) {
  const char *s = std::getenv("RECOMP_SCREEN");
  std::string v = s ? s : "4:3";
  *aw = 16; *ah = 9;
  if (v == "4:3") { *aw = 4; *ah = 3; }
  else if (v == "screen" && dw > 0 && dh > 0 && (long)dw * 9 < (long)dh * 16) {
    bool narrow = (long)dw * 3 <= (long)dh * 4;
    *aw = narrow ? 4 : dw; *ah = narrow ? 3 : dh;
  }
}

// Read every frame (a dynamic row that is always visible): each step's size in its choice, and the chosen step's size
// and tier and the best step for the display the window is on in "What you will see". Sizes are for the shape
// the Picture row asks for.
static int scale_row_update(void) {
  static std::string labels[MAX_SCALE], see;
  int dw = 0, dh = 0, aw = 4, ah = 3, square = nv2a_vk_square != 0;
  if (!overlay_host_display_pixels(&dw, &dh)) dw = dh = 0;
  picture_shape(dw, dh, &aw, &ah);
  for (int s = 1; s <= MAX_SCALE; s++) {
    labels[s - 1] = scale_choice_label(BASE_W, BASE_H, s, aw, ah, square);
    k_scale_n[s - 1] = labels[s - 1].c_str();
  }
  int scale = nv2a_vk_scale_pct / 100;
  if (scale < 1) scale = 1;
  if (scale > MAX_SCALE) scale = MAX_SCALE;
  see = scale_help(BASE_W, BASE_H, scale, MAX_SCALE, dw, dh, aw, ah, GAME_SCALE_SMOOTH_MAX, square);
  g_rows[ROW_SCALE_AT].see = see.c_str();
  return 1;
}

static void hppoa_paths(OverlayPaths *out) {
  out->game = getenv("RECOMP_GAME_DIR");
  out->saves = getenv("XDG_DATA_HOME");
}
static const OverlayGameInfo g_info = {"Harry Potter Prisoner of Azkaban", "Xbox", OV_PAD_XBOX, hppoa_paths, 0};

// Default keys by pad position (HP1's). What each button does: from the game's own help text (its button glyphs,
// data/usenglish/variables/Apt_Text.txt; the glyph-to-button map is inferred, not yet checked in play). White and
// Black are the pad's LB and RB; no help text names them. Enter is A only: with Start on it too it would act and pause
// at once.
static const OverlayControl g_controls[] = {
  {XB_A, "Action; select", "Space|Return|Keypad Enter", nullptr},
  {XB_B, "Back; swap hero", "Escape|Backspace", nullptr},
  {XB_X, "Spell", "Left Shift", nullptr},
  {XB_Y, "Spell", "F", nullptr},
  {XB_WHITE, "Not checked yet", "Q", nullptr},
  {XB_BLACK, "Not checked yet", "E", nullptr},
  {XB_L, "Call your friends", "Z", nullptr},
  {XB_R, "Aim; target", "X", nullptr},
  {XB_START, "Start; pause", "P", nullptr},
  {XB_BACK, "Inventory, map", "Tab", nullptr},
  {XB_UP, "Menus", "Up", nullptr},
  {XB_DOWN, "Menus", "Down", nullptr},
  {XB_LEFT, "Menus", "Left", nullptr},
  {XB_RIGHT, "Menus", "Right", nullptr},
  {XB_LSTICK_X, "Move Harry", "D|Right", "A|Left"},
  {XB_LSTICK_Y, "Move Harry", "W|Up", "S|Down"},
  {XB_RSTICK_X, "Camera", "L", "J"},
  {XB_RSTICK_Y, "Camera", "I", "K"},
};

static const char *const g_about[] = {
  "Built on xboxrecomp (sp00nz, MIT), with the sound chip of xemu (LGPL-2.1). Full credits: the README.",
  "Not affiliated with EA UK, Electronic Arts, Warner Bros. or Microsoft. Build " PORT_COMMIT ", macOS arm64, Metal.",
  nullptr,
};

namespace ov {
bool settings_save();
}

extern "C" {
void game_settings_flush(void) { ov::settings_save(); }

// Resolution Scale starts at the best step for the display the game opens on (GAME_SCALE_SMOOTH_MAX at most), when the player
// has saved no choice. An unknown display keeps 2x. Reset all goes back to this step too.
const OverlayRow *overlay_game_rows(int *count) {
  int dw = 0, dh = 0, aw = 4, ah = 3;
  if (!overlay_host_display_pixels(&dw, &dh)) dw = dh = 0;
  picture_shape(dw, dh, &aw, &ah);
  g_rows[ROW_SCALE_AT].def = default_scale_choice(BASE_H, MAX_SCALE, 1, dw, dh, aw, ah, GAME_SCALE_SMOOTH_MAX);
  *count = COUNT(g_rows);
  return g_rows;
}
const OverlayGameInfo *overlay_game_info(void) { return &g_info; }
const OverlayControl *overlay_game_controls(int *count) { *count = COUNT(g_controls); return g_controls; }
const char *const *overlay_game_about(void) { return g_about; }
}
