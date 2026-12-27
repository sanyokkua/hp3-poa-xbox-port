# Settings audit

One row per setting of the settings menu (`games/hppoa/options.cpp`, `games/common/engine_rows.inc`; the list is
`games/hppoa/menu.json`). A setting may only make the game better; what cannot be proven is off by default or marked
experimental. **State, 0.2.2:** rows and defaults compared with the code. The evidence comes from runs of earlier
builds unless it names a later date; parts of the engine were written again since, and no repeat of those runs is recorded.

Status words: **proven**; **partly** (what is missing is named); **not proven yet** (no proof of this row is recorded).

| Row (key) | Default | What it changes and why that default | Proof so far | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Full Screen | window or whole screen | none recorded | not proven yet |
| Resolution Scale (`HPPOA_SCALE`, 1x to 8x) | the display's best, at most 3x | size of the drawn picture (base 640x480). 3x is the highest step with room for 60 fps | M1 Pro, one walk on the train at 30 fps, 4:3: no frame over 34 ms at 3x to 8x. GPU p99 12.1 ms at 3x, 17.8 ms at 4x (60 fps gives 16.7 ms). A busy Hogwarts place was not measured. 1x and 8x: step log equal to the reference over about 5,230 steps of the seeded recording; the pictures are 640x480 and 5120x3840 | partly |
| Aspect Ratio (`RECOMP_SCREEN`) | 4:3 | the Xbox's shape; 16:9 and Screen draw more at the sides. Experimental | Screen and 16:9 against 4:3 on a seeded recording: equal over 11,346 and 11,335 steps (one hashed word of the player object apart, which differs between equal 4:3 runs too). Side objects, camera turned: 0 unexpected writes in two rooms, 84,000 checks on the recording. Head and eyes can turn late; owl, Peeves, Carpe Retractum targets at the sides not seen. Changed from 4:3 to Screen at the title and in play: the HUD stays in the middle | partly; experimental |
| Show FPS, FPS Corner, FPS Size (`RECOMP_FPS_*`) | Off, Top left, Medium | the counter | Shown and hidden: step log equal to a run of the same phase over about 5,230 steps of the seeded recording. Corner and size not looked at | partly: corner and size |
| Anti-Aliasing (`HPPOA_FXAA`) | On | smooths edges | Off: step log equal to a run of the same phase over about 5,230 steps of the seeded recording. Off against On in the shown picture, three places on the train: up to 4 % of the pixels differ | proven |
| Anisotropic Filtering (`HPPOA_ANISO`) | 16x | textures at a slant | At 1x: step log equal to the reference over about 5,230 steps of the seeded recording; 2 to 4 % of the pixels change on the train | proven |
| Gamma (`RECOMP_GAMMA`) | Original | the screen curve; Original is the game's own | Modern and Warm: step log equal to a run of the same phase over about 5,230 steps of the seeded recording. Shown picture, three places on the train: mean brightness 18, 40, 52 with Original, 23, 47, 60 with Modern, 14, 31, 43 with Warm. The game's curve reaches the runtime once at boot | proven |
| Bloom (`RECOMP_EFFECTS`) | Off | an added glow on top of the bloom the game draws itself (that one stays at both choices). Off because no use of the added one was shown | Bloom: step log equal to a run of the same phase over about 5,230 steps of the seeded recording. Shown picture, three places on the train: next to no difference (0 % of the pixels), so no use of it is shown there; brighter places not measured | partly: a place where it can be seen |
| Sharpening (`RECOMP_SHARPENING`) | Off | the finished picture; the default is the game's own | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven: at one moment of play (step 1,200, all steps before it equal) 100 % changes 0.36 % of the pixels; kept after a restart (2026-12-26) |
| Saturation (`RECOMP_SATURATION`) | 100 % | the finished picture; the default is the game's own | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven: at one moment of play (step 1,200, all steps before it equal) 200 % changes 65.7 % of the pixels; kept after a restart (2026-12-26) |
| Warmth (`RECOMP_WARMTH`) | +0 | the finished picture; the default is the game's own | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven: at one moment of play (step 1,200, all steps before it equal) +100 changes 76 % of the pixels; kept after a restart (2026-12-26) |
| HDR (`RECOMP_HDR`) | Off | brighter than white on an HDR screen; off because it was not judged on such a screen yet | formula checked in the same test | experimental |
| Master Volume (`RECOMP_VOLUME`) | 100 % | loudness | At 0 %: step log equal to the reference over about 5,230 steps of the seeded recording. The sound itself was not measured | partly: loudness by ear or by a recording |
| Mute (`RECOMP_MUTE`) | Off | no sound, the volume stays | table test: the row calls the mute | partly: not heard in play |
| Vibration (`RECOMP_VIBRATION`) | On | rumble | Off: step log equal to the reference over about 5,230 steps of the seeded recording. On: felt with a PS4 controller over Bluetooth | proven; Off not felt |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Without a controller | when keys act as a pad | unit test of the key table; typed keys not checked. Always: step log equal to the reference over about 5,230 steps of the seeded recording | partly: typed keys |
| Skip Logo Movies (`HPPOA_SKIP_LOGOS`) | Off | no EA and Warner Bros. logos; read at start | 3 of 3 runs: the legal screen at about 550 ms instead of 9,551 ms; intro, Press Start and play remain | proven |
| Skip Cutscenes (`HPPOA_SKIP_CUTSCENES`) | Off | a press of Start or Back runs the scene without waiting for the display | play-test recording with 11 scenes skipped: 11,333 common steps identical to the watched run; dormitory and dementor scenes identical too. A press just before a scene is ignored (unit test). The Marauder's Map scene ends at the same game times skipped and watched; its step logs cannot be compared | partly: not every scene of the game |
| Frame Rate (`HPPOA_FPS60`) | 30 (Original) | one vblank a picture; each step half as long, so it changes the game. Experimental | game speed right (599 steps in 10 s against 300); walking, spells, ledge, glide, climb, loads work; four lesson scenes last as at 30 (within 45 ms); 97-minute session without a fault. Not tested: Carpe Retractum pull, lips by ear, collisions side by side | partly; experimental |

The other entries of the menu are actions, not settings: Test controller and keys, Keyboard keys (reset), Game files, Saves,
Logs, About, and All settings (reset). No proof of them is recorded here.

Not offered: ambient occlusion (it can band, and was not proven here), Detail Distance (no distance setting was found to
change), Square Pixels.

**Reading the step logs.** From step 3942 of the seeded recording the C library's random numbers follow one of two sequences.
Which one depends on the phase of the locked clock within a 10 ms tick when the chapter starts, so on how many pictures the
front end showed before it, not on a setting: all 23 runs fit, and both sequences came at the same settings. Runs are compared
with a run of the same phase. This concerns proof runs only.
