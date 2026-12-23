# Settings audit

One row per row of the settings menu (`games/hppoa/options.cpp`, `games/common/engine_rows.inc`). A setting may only make the
game better; what cannot be proven is off by default or marked experimental. State on 2026-12-23, 0.2.0 not released.

Status words: **proven**; **partly** (what is missing is named); **not proven yet** (no proof of this row in 0.2.0).

"0.1.2 check" means a look at the running 0.1.2 game. Its menu and renderer were replaced, so it is not a proof for 0.2.0.

| Row (key) | Default | What it changes and why that default | Proof so far | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Full Screen | window or whole screen | 0.1.2 check | not proven yet |
| Resolution Scale (`HPPOA_SCALE`, 1x to 8x) | the display's best, at most 3x | size of the drawn picture (base 640x480). 3x is the highest step with room for 60 fps | M1 Pro, one walk on the train at 30 fps, 4:3: no frame over 34 ms at 3x to 8x. GPU p99 12.1 ms at 3x, 17.8 ms at 4x (60 fps gives 16.7 ms). A busy Hogwarts place was not measured | partly |
| Picture (`RECOMP_SCREEN`) | 4:3 | the Xbox's shape; 16:9 and Screen draw more at the sides. Experimental | Screen against 4:3: step logs equal over about 11,350 steps. 16:9 against 4:3: equal over 11,351 steps on an earlier build. Side objects, camera turned: 0 unexpected writes in two rooms. Head and eyes can turn late; owl, Peeves, Carpe Retractum targets at the sides not seen; 16:9 not repeated on the last build | partly; experimental |
| Show FPS, FPS Corner, FPS Size (`RECOMP_FPS_*`) | Off, Top left, Medium | the counter | none | not proven yet |
| Anti-Aliasing (`HPPOA_FXAA`) | On | smooths edges | 0.1.2 check | not proven yet |
| Anisotropic Filtering (`HPPOA_ANISO`) | 16x | textures at a slant | 0.1.2 check | not proven yet |
| Gamma (`RECOMP_GAMMA`) | Original | the screen curve; Original is the game's own | the game's curve reaches the runtime once at boot; 0.1.2 check of the three | partly |
| Effects (`RECOMP_EFFECTS`) | Off | an added bloom. Off because the game draws its own bloom and the added one is not proven | 0.1.2 check | not proven yet |
| Master Volume (`RECOMP_VOLUME`) | 100 % | loudness | 0.1.2 check | not proven yet |
| Vibration (`RECOMP_VIBRATION`) | On | rumble | the motors were not tried | not proven yet |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Without a controller | when keys act as a pad | unit test of the key table; typed keys not checked by a person in 0.2.0 | not proven yet |
| Skip Logo Movies (`HPPOA_SKIP_LOGOS`) | Off | no EA and Warner Bros. logos; read at start | 3 of 3 runs: the legal screen at about 550 ms instead of 9,551 ms; intro, Press Start and play remain | proven |
| Skip Cutscenes (`HPPOA_SKIP_CUTSCENES`) | Off | a press of Start or Back runs the scene without waiting for the display | owner's recording with 11 scenes skipped: 11,333 common steps identical to the watched run; dormitory and dementor scenes identical too. A press just before a scene is ignored (unit test). The Marauder's Map scene ends at the same game times skipped and watched; its step logs cannot be compared | partly: not every scene of the game |
| 60 fps (`HPPOA_FPS60`) | Off | one vblank a picture; each step half as long, so it changes the game. Experimental | game speed right (599 steps in 10 s against 300); walking, spells, ledge, glide, climb, loads work; four lesson scenes last as at 30 (within 45 ms); 97-minute session without a fault. Not tested: Carpe Retractum pull, lips by ear, collisions side by side | partly; experimental |

Not offered: ambient occlusion (it can band, and was not proven here), Detail Distance (no distance setting was found to
change), Square Pixels.
