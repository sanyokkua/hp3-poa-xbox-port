# How the port was made: Harry Potter and the Prisoner of Azkaban

**Status:** version 0.2.2. Played from the train into Hogwarts and its first challenge rooms; the later chapters are
not tested.

Each entry is a problem, its cause, the fix in the code as it is today, how it was proven and what to learn from it. The runs
behind most proofs were made on earlier builds of this code. Parts of the engine were written again since, and no repeat of
those runs on 0.2.2 is recorded unless an entry says so.

The code shared by all Xbox ports (`engine/`, `overlay/`, `installer/`, `tools/`) is the porting kit's. The game's own code is
`games/hppoa/`. This game runs on **EA UK's engine** ("Tb"). It is not the engine of the other Harry Potter games, so take no
addresses or hooks from them.

## The program

| | |
|---|---|
| Disc | Xbox USA, plain XISO (partition offset 0). Checksums and sections: [game notes](games/hppoa.md#supported-discs) |
| `default.xbe` | 3,190,784 bytes, title id `0x4541004C`, XDK 5849, entry `0x111DB`, `.text` `0x11000` (2,440,292 bytes) |
| Sections | 13; all stored digests match the data. There is no `XMV` section |
| Data | `.pkg` and `.pkgA` (packages: levels, orchestrator), `.sdt` (sound banks), `.hpb` (compiled room scripts), `.big` (BIGF archives: menus), `.ids` (speech), `.mus` and `.mpf` (music), `.mad` (movies) |

The lift uses `MMIO_SECTIONS="DSOUND,XPP"` (`games/hppoa/lift.env`). Input is the game's own XAPI code over the runtime's USB
pad model. Saves land in `saves/xboxrecomp/UDATA/4541004c/`. Saving is off on the train, as on the console.

Two public Windows recompilations of this disc, [HP-POA-Xbox-Recomp](https://github.com/MiddleDucky/HP-POA-Xbox-Recomp) and
[HP3-Recompiled](https://github.com/Barthes-Recompiled/HP3-Recompiled), helped to find some facts about the
program (hidden functions, XDK quirks, clock and cutscene behaviour at 60 fps).

## The lift

### Functions that only a pointer reaches

- **Symptom.** A search of the dormitory trunk never ended: Harry stayed bent over it. The log had one
  `[ICALL] Failed to resolve VA 0x000B6170` a frame.
- **Cause.** Some member functions are named only by an immediate in a static initializer that fills a state table
  (`0x260764`: `mov eax, 0xB6170; mov [0x2FE5A0], eax`). Neither the call graph nor a scan of data words sees them. A missed
  indirect call returns at once, so the state never runs its update.
- **Fix.** `tools/immscan.py` lists immediates that point at code which is no function start. Its hits that are real code are
  seeded in `games/hppoa/seed_functions.json`, with other targets known only by pointer (indirect calls, XPP driver callbacks).
- **Proof.** The same scripted walk to the trunk: stuck without the seeds; with them Harry takes the card out and play goes on,
  with no missed call.
- **Lesson.** Run `tools/immscan.py` after every lift. A silent `[ICALL]` miss shows up much later, as a state that never ends.
  After a lift also run `tools/stubcheck.py` and `tools/switchaudit.py`: an empty stub returns at once, and a seed inside an
  instruction cuts a function in two.

### A function cut by code that is really a table

- **Symptom.** `DirectSoundCreate` crashed: the objects of its allocator held block sizes instead of addresses.
- **Cause.** XGRPH's tables decoded as code. A fake "call" in them started a function at `0x2B87FF`, the middle of a real
  `call`, so the pool allocator `0x2B87E8` ended too early.
- **Fix.** `engine/xboxrecomp/tools/disasm/functions.py`: a body known only as a call target, with all its callers outside
  every function, is data, and its calls do not split a real function. Test: `test_prune_data_call_targets.py`.
- **Proof.** The next lift dropped exactly that one start; the allocator returned real addresses.
- **Lesson.** Library sections that end in tables can hold "functions" that cut real ones.

## Boot and the XDK

The hooks are in `games/hppoa/hooks.c`; their bodies are in `engine/src/xdk`. Each hooked library function was compared
instruction by instruction with two other XDK 5849 titles.

| What | Address |
|---|---|
| CRT memmove (two copies) | `0x13E2F0`, `0x13FF20` |
| D3D fence wait; device pointer | `0x26C540`; `0x275FE8` |
| D3D vblank handler; PGRAPH handler; DAC palette load | `0x26DF00`; `0x26E470`; `0x26D29D` |
| DSOUND DSP command post | `0x2B8B0D` |
| AC'97 channel reset (lock, re-arm, NABM table) | `0x2BE412` (`0x2B6710`/`0x2B6732`, `0x2BE21C`, `0x2BF060`) |

### `DirectSoundCreate` never returned

- **Cause.** The AC'97 channel reset loads the bus-master byte before its wait loop (`0x2BE448`), so on plain memory the loop
  never ends.
- **Fix.** The reset is replaced (`xdk_ac97_reset`).
- **Lesson.** A hardware wait that the compiler hoisted out of its loop needs a hook.

### The game thought the console was PAL

- **Cause.** `XGetVideoStandard` (`0x195024`) reads `XC_FACTORY_AV_REGION` (`0x103`), which the kernel did not answer. The
  renderer's start (`0x349E5`) then kept a 40 ms least game step instead of 33 ms.
- **Fix.** `engine/xboxrecomp/src/kernel/kernel_xbox.c` answers NTSC-M (`0x00400100`). The game region already answered 1
  (North America).

## The clock

The task runner (`0x115CE0`) ticks the game clock `0x1A7450` (data at `0x38BA6C`) once a loop pass. The tick steps by real
time, at least 33 ms, at most 100 ms (the rest is dropped). A frame presents once: Swap `0x26A610` with flags 0 or with bit 0
or 1 set. The device waits two vblanks a present (`0x275F4C`). Timed services run against a 100 Hz clock (`0x3836C4`). The
Tb sound layer takes its deadlines from `GetTickCount` (`0x195190`).

## Step lock and seeding

- **Cause.** The game moves by real time. A level load spins without showing pictures, so the game clock ran 80 to 150 s ahead
  in about a second. Timers and other threads followed the host, so no two runs were the same.
- **Fix** (`games/hppoa/clock.c`, `engine/src/common/steplock.c`). The clock's performance counter moves two NTSC vblanks at
  each picture the game thread presents. A tick with no picture since the last one gets one frame of its own. The 100 Hz
  counters and the sound layer's `GetTickCount` follow the same time. A wait loop moves the time, so what it waits for
  arrives. `HPPOA_STEPLOCK=0` turns the lock off.
- **Seeding.** `HPPOA_SEED` sets every random generator at each chapter start, and makes the other threads' work (archive
  reads, memory card, sound worker, APU) visible at fixed points of the game thread. It is for proof runs only; sound is poor
  in such a run. The tools are described at the top of `clock.c`.
- **Proof.** Lock off: the train load read 36.6 to 221.8 s of game time; lock on: no jump. Seeded replays of one recording give
  equal step logs.
- **Open.** 3 of 8 replays of one recording read the pad once less at boot and ended with a different player object hash
  (positions equal). The difference is one absolute game time. An "identical" claim needs equal boot poll counts.
- **Not a fault.** A script on the train sets a fixed step of 20 ms for about 11.6 s. That slow motion is the game's own.
- **Lesson.** Tie the game's clock to the pictures, and give every wait that runs without pictures its own rule.

## One false step of 100 ms after a load

- **Symptom.** At 60 fps some scene starts and loads showed two capped steps: 100 ms, 16 ms, 100 ms. The second one was not
  real time.
- **Cause.** While the game waits for a load, the lock's time moves on by 10 ms a poll, past the next vblanks. The presents
  after it then add nothing or a part of a vblank. The clock's least step runs ahead of the lock, the next difference is below
  zero, and the unsigned compare makes it the 100 ms cap.
- **Fix.** When the clock is about to see its time gone back, the lock goes on to the first vblank a frame after the tick
  before (`hppoa_tick_target`). No other tick is touched.
- **Proof.** Unit test (`test_hppoa_clock.c`). The same 60 fps input had a false step before the fix and none after it. At
  30 fps all 11,346 steps of a seeded recording were as before.
- **Lesson.** A locked clock must never stand behind what the game has already counted.

## Frame Rate 60 (Tweaks, off)

- **Cause.** D3D asks two vblanks a picture, and the game steps by time once a picture.
- **Fix** (`clock.c`, `hppoa_logic.h`). The present word asks one vblank, the clock's floor goes from 33 to 16 ms, and a
  script's or the pause menu's fixed step is halved (odd milliseconds on every other tick). The row changes the game: each step
  is half as long, so the walk and the scenes are not the same steps.
- **Proof.** 599 steps in 10 s of game time against 300. Walking speed is about the same (575 to 611 units per game second at
  both rates); one walk ended 2.2 units apart, up to 124 apart on the way. Spells, ledge, glide, climb, loads and scenes work;
  four lesson scenes last as at 30 (within 45 ms); a 97-minute session ran without a fault.
- **Known.** Loading takes about half the game time, because each loading picture is one step. In the pause menu the clock runs
  at 0.75, because the game sets its own 25 ms step there.
- **Not tested.** The Carpe Retractum pull, lip sync by ear, collisions side by side.

## Wide picture and side objects

- **Cause.** The game knows 4:3 only. Its logic reads its own camera matrices, and culls write object fields that gate timed
  steps. A wider matrix inside the game would change the game.
- **Fix** (`games/hppoa/view.c`). Only what the GPU gets is widened. Each hook changes a few words of memory for one call and
  puts them back.
  - The projection reaches the GPU two ways: `SetTransform` and shader constants `0x94` to `0x97`. Both are widened.
  - The HUD and menus stay in the 4:3 middle and are cut at the game's own screen edges. The map's small view, textures drawn
    with their own camera, refracting particles and glows each have a rule.
  - For drawing only, the culls are asked again with the wide view: an object's pieces (`0x41FD0`), a whole object (`0x2C950`)
    and the walk through the doors (`0x518D0`).
- **Side poses.** An object with a pose (a person, a door, a chest) gets a new pose from `0x125A00` only when the 4:3 view sees
  it, and the bones are game state. For an object only the wide view sees, `side_pose()` saves its bones and the pose buffer,
  calls `0x125A00`, draws, and puts everything back.
- **No other thread in between.** While the temporary pose is in the bones, no other guest thread runs. Around D3D's waits and
  its allocator (`0x26C360`, `0x26C540`, `0x11030`, `0x11050`) the game's own values are put back first. Only bones that name
  the object and their place in the table are read or written. Without this, old bytes could go back over memory that was in
  use again. One run counted over 458,000 thread switches inside a pose without the protection and 0 with it. Unit tests
  (`test_hppoa_view.c`): stale bones, a wait, a new table. A stale table was never seen in a run.
- **Head turn.** The game turns a character's head bone (`0x212610`, bone 18) after the pose, only for characters the 4:3 view
  saw. It is left out at the sides, because the same call advances the character's own angles. Two bones under the head
  (probably the eyes) differ too; what moves them was not found. So a head can turn a little as a person comes into the 4:3
  view.
- **Proof.** Screen against 4:3 on a seeded recording: game time, steps, positions and random numbers were equal over 11,346
  steps. One hashed word of the player object differed in one scene, but it also differs between two 4:3 runs. With a turning
  camera: up to 459 side objects a picture, 20,000 checks, 0 unexpected writes (`HPPOA_POSE_CHECK=1`). Doors, chests, urns,
  torches, pixies, beans and the Monster Book were seen at the sides.
- **Not seen.** The owl, Peeves, a Carpe Retractum target. A figure in the train that the check reports as different is one the
  game itself leaves in an old pose.
- **Not proven or open.** Words that follow the shape remain in the graphics library's own copies. A review found, and nothing
  has checked since, that a movie's sides may keep an old picture and some front-end triangles may pass the 4:3 middle. A few
  words of a side object that, as far as found, only its drawing uses are not put back.
- **Lesson.** Widen what the GPU gets, not what the game reads. Game state that is changed for a picture must be put back before
  anyone else can see it.

### Menu and loading bars at full width

- **Cause.** All 2D goes into the 4:3 middle, so the parchment bars of the menus and the loading screen ended there, and the
  loading screen's sides showed the level's clear colour.
- **Fix.** A full-width piece 73 to 81 high at the top or bottom edge goes the full width; the screen is cleared to black
  beside a loading screen. The bars get wider, letters on them included. The pause menu's shade and the inventory's sliding
  bars go to the edges too. Cutscene bars stay full.
- **Proof.** Main menu, options, bonus pages, trailers, load game, loading, pause and inventory were seen.

## Tweaks and the settings menu

### Skip Cutscenes (off)

- **Cause.** The game's own skip (`0x61520`) ends almost no scene. Forcing it (`0x62170`) drops the timeline's later events and
  runs the scene's "skip" script; the dementor scene looped after that.
- **Fix** (`games/hppoa/tweaks.c`, `clock.c`). The scene is not cut. After a press of Start or Back the game runs its own steps
  with no wait for the display, one picture at most every 36 ms, sound off; the other threads follow the step lock's time. It
  ends when the scene changes, and the sound queue is emptied. The press is hidden from the game. A press that first shows in a
  scene's first 200 ms was made in play and is ignored. It needs the step lock.
- **Proof.** A recording with 11 scenes skipped gave the same 11,333 common steps as watched. The same for the dormitory and
  dementor scenes. Not every scene of the game was run.
- **Lesson.** A scene that cannot be cut safely can still run fast.

### Skip Logo Movies (off)

The startup script plays the EA and Warner Bros. logos through the movie start `0x1AC0A0`. For a logo, the first "finished?"
ask (`0x5DE00`) stops the player with the game's own stop (`0x5DC90`) and answers yes, so the script goes on as after the logo.

### Menu pause

- **Cause.** The settings menu runs on its own thread; the game played on under it.
- **Fix** (`games/hppoa/pause.c`). In play only (not in cutscenes, loading or the game's menus), the pad state the game reads
  gets a Start press until the game's pause byte is set, so the game pauses through its own menu. A menu opened in a scene or a
  load pauses the game once play goes on under it. Closing the settings leaves the pause menu up.
- **Proof.** Unit tests (`test_hppoa_pause.c`) and runs that opened the menu in play.

## The game stopped when the menu closed for a new game

`games/hppoa/music_gate.c`.

- **Symptom.** Rare: after New Game the picture stood still for good, about 0.2 s after the menu closed. The log showed calls to
  addresses outside the program. Seen in 1 of 13 starts, and in 1 of about 60 repeats of that start.
- **Cause.** The menu's interactive music belongs to a library that counts who is inside it (`0x3C82BC`). A call that finds
  somebody inside returns and has done nothing. On the Xbox the library's timer function (`0x22C5E0`) runs on the sound thread,
  which has a higher priority, so the game never finds it inside. Here the guest threads take turns, also in the middle of that
  function. Then the release of the music (`0x22AA40`, from `0x209BA0`) did nothing. The game freed the memory, and the sound
  stream in it (EA library, table `0x383B28`) went on with what was written there next: menu text and pointers.
- **Fix.** A call into the library waits until the timer function is through (1 s at most). The timer function skips its turn
  while a call runs, as the original does. Test: `test_hppoa_music.c`.
- **Proof.** A test build watched the streams: in a failed start the stream was never destroyed, in a good one it was. With the
  release made to come while the timer function is inside, 9 of 9 starts failed without the fix and 0 of 18 with it. The program
  as shipped: 42 more starts through New Game, no failure.
- **Only this port.** The other Xbox ports' programs do not have these entry points (byte search).
- **Lesson.** A guard that relies on thread priority on the console does not hold when guest threads take turns.

## A crash in the sound decoder: cause not proven, guarded

`games/hppoa/sound_guard.c`.

- **Symptom.** Seen once, at a wide shape and 60 fps: the game closed as a story scene started. The EA-XA decoder (`0x159640`,
  from `0x159740`, from the voice loop `0x156990`) read at `0xBF363185`, which is outside memory.
- **Known.** The bad address is data: the y of a vertex normal of a mesh in the scene's package, which had just been read. A
  read pointer spoiled in the middle of a packet gives the same registers as the crash (3 of 6 planted faults). Not the cause,
  by test: a bad offset in a sound chunk, a voice left on a dead player.
- **Not known.** What wrote it. The best explanation at first was the [side pose](#wide-picture-and-side-objects), which then
  put old bytes back unchecked; that is closed, but a stale bone table was never seen. More than 90 loads of that room did not
  crash.
- **Likely the same cause as the [freeze after New Game](#the-game-stopped-when-the-menu-closed-for-a-new-game):** a stream whose
  memory was freed and used again reads data that was just loaded. The crash itself was never repeated, so this is not proven,
  and the guard stays.
- **Guard, not a fix.** A decode step with an address outside memory plays silence of the same length and logs the voice, the
  player and the packet (`[sound]`). A good address goes straight to the game's function. `HPPOA_SOUND_GUARD_TEST=<game ms>`
  tries it. Test: `test_hppoa_sound.c`.
- **Lesson.** When a crash cannot be repeated, guard the read and log enough to find the writer.

## A movie could stop on a black screen

- **Symptom.** The first movie stopped, with no picture and no sound, and the game did not go on. Seen once, in a
  replay start on a busy Mac: 83 pictures, then none for 20 minutes.
- **Cause**, in the shared sound chip code (`engine/xboxrecomp/src/apu/apu_vp.c`): the chip's thread walks the list of voices and
  reports one that is off, at the end of its frame. DirectSound believes the report and takes the voice out of the list. A voice
  that the game switched on in between was reported too: it was taken out while it should play, and the movie, timed by that
  voice, stood still.
- **Fix.** The voice is looked at again right before the report, and no method of the game comes between the look and the
  report. Test: `engine/tests/test_apu_idle_report.c`.
- **Proof.** Test builds that hold the moment open (3 ms while a voice is switched on, 9 ms before the report), 12 starts each:
  without the fix 3 stopped in the first movie, with the same numbers as the real one (83 or 84 pictures, then none, silence);
  with it 0. With the fix, 13 starts through the movies (5 with nothing pressed, 8 with buttons pressed at different moments):
  none stopped. A seeded recording gave the same times, positions and random numbers with and without the
  fix, on all 4,514 steps compared.
- **Lesson.** A "this voice is free" report and the check behind it must be one step.

## Picture

The renderer, the pushbuffer executor and the movie path are shared (`engine/xboxrecomp/src/`). These faults were found in this
game.

### Shadows on walls and ceilings, no lock-on ring, smeared lights

- **Symptom.** Harry's projected shadow showed far from him on walls, ceilings and bed canopies; no ring around a Flipendo
  target; vertical light smears in the dormitory.
- **How the shadow works.** The character silhouettes go into a 256x256 A8R8G8B8 target (alpha = silhouette). Each receiver is
  drawn again with that map and a 16x32 fade mask whose v is the receiver's depth along the light. The mask is drawn once a
  level: a strip from black to white and a one-segment `LINE_STRIP` that writes the last row black, so a receiver beyond the
  range gets no shadow.
- **Cause.** Three faults in the pushbuffer executor, all in D3D's immediate mode: inline batches in fixed-function mode were
  drawn as screen positions; diffuse sent as `SET_VERTEX_DATA4F(3)` was ignored; batches of fewer than three vertices were
  dropped, and with them the mask's closing line.
- **Fix** (`kernel/nv2a_pb_exec.c`). The transform mode alone decides how inline vertices are treated (`RECOMP_INLINE_FF=0`
  brings the old rule back); the float diffuse is taken; a batch needs one vertex for points, two for lines.
- **Proof.** The mask's alpha went from full in all 32 rows to a ramp with a black last row. Before and after in one build: the
  wall silhouettes, smears and glows were gone and the target ring was back.
- **Lesson.** Test immediate mode with world-space quads and lines, not only with 2D.
- **Not a fault.** A faint shadow of Harry's own shape that moves with him is the game's. How strong the shadows are on a
  console is not verified.

### The library rug cut off near the camera

- **Symptom.** With the camera high over the rug's near end, a straight piece of the rug was missing and flickered as the camera
  swayed.
- **Cause.** The vertex shader clamped each vertex's z to the depth range. The game projects with near 10 and far about 10,010
  units, so a vertex between the eye and the near plane has a very large negative z. Clamping it tilted the depth of the whole
  triangle, and the far part went behind the floor.
- **Fix** (`nv2a_metal/`). z is passed unclamped; depth is clamped or culled per pixel only. `RECOMP_MTL_ZCLAMP_PIXEL=0` brings
  the vertex clamp back.
- **Proof.** A split picture (old depth on the left half, new on the right) showed the rug cut on the left and whole on the
  right. A missing plank at a gargoyle door, probably the same fault, was not reached again.
- **Also fixed.** The NV2A's slope part of the polygon offset is per pixel of the game's surface, Metal's per pixel of the
  larger target, so it is multiplied by the render scale (`RECOMP_MTL_ZSLOPE=0` turns that off). This was looked for as a cause
  of the rug; a dormitory comparison showed no visible change.

### Walls and people drawn flat over the screen

- **Cause.** The game asks to drop pixels outside the clip range (ZCLAMP_EN = CULL). The renderer clamped them to depth 0, so a
  mesh the camera was inside was drawn in front of everything.
- **Fix.** The fragment shader drops such a pixel (`RECOMP_MTL_ZCULL=0` turns it off).
- **Proof.** On the sixth-floor stairs a painting and a character's legs at the camera were cut away with it; the train route
  and three loaded saves showed no missing geometry.

### A skin drawn with one texture on two stages (Malfoy on the train)

- **Symptom.** In some cutscenes faces, hands, hair and robes flipped between normal and an orange, over-saturated look.
- **Cause.** Those draws put the same image on two combiner stages at the same coordinates, so base x base x light x 4: the
  colour is squared. It is in the game's data: the two-layer material `0x4C110` sets stage 1 to `MODULATE2X` with the same
  texture. What switches the second layer on is an object flag (`+0x70` bit 4); what sets that flag (the "Malfoy override") is
  **unknown**. The console's look is unknown too.
- **Fix.** The renderer passes such a repeated layer through (`nv2a_metal/mtl_repeat.c`). It is off by default in the shared
  code; `games/hppoa/game.c` turns it on. `RECOMP_REPEAT_LAYER=0` turns it off.
- **Proof.** Off: 5 of 8 pictures orange; on: 8 of 8 normal. Test: `engine/tests/test_mtl_repeat.c`.
- **Lesson.** This is a rule for this title's data, not a hardware rule: keep the match narrow and opt-in.

### A "(" after "Off" in the game's Options

- **Cause.** The game's own arithmetic. The text-field builder `0x1ADFC0` sizes a field's texture as
  `2 << trunc(log2(W + 7))` but draws the field's quad wider than W, with WRAP addressing. The "Off" field: W 115, texture 128,
  quad 139, so u runs to 1.086 and the left of its "O" repeats at the right end.
- **Fix** (`games/hppoa/apt_text.c`). At the `_ftol` call that returns to `0x1AE3C9`, just before the width is first read, a
  narrower texture is raised to the next power of two that holds the span (at most 512). Other fields keep their size.
  `HPPOA_APT_TEXT_FIT=0` keeps the game's sizing.
- **Proof.** The wrap was measured in the running game. Unit test: `test_hppoa_text_fit.c`. The console runs the same code, so
  it should show the glyph too; not checked.
- **Lesson.** Before blaming the lift, compare with what the original x86 computes.

### Subtitles cut off

- **Symptom.** A new subtitle line was cut on the right or through its letters, while the old line stayed on screen.
- **Cause.** The game writes each line into the same 512x256 palette (P8) texture (`0x39A2D0` to `[0x3BA2E0]`, drawn by
  `0x1AF290`). The renderer checked for changes by a few samples, and a line of thin glyphs changed none of them.
- **Fix.** P8 textures are hashed in full (`nv2a_metal/`, `mu_hash_full`), with their palette.
- **Proof.** Every line of the train cutscene showed whole and centred.
- **Lesson.** Sampled hashes miss small changes: hash in full what a game rewrites in place.

### Movie frames repeated

- **Cause.** The `.mad` movie frame is a 512x512 YUY2 linear texture, and the sampled hash missed changes: 64 of 175 frame
  changes over the logo and intro movies. The Warner Bros. logo froze for up to 1.6 s.
- **Fix.** Linear textures are hashed in full at their first use in a frame.
- **Proof.** Every shot of the logo's fade changes.

A related guard, not reproduced in this game: a frame is laid out in the drawable's own size, because right after a full-screen
switch the layer can still report the window's size.

### First-time shaders stalled for half a second

- **Symptom.** Single frames of 170 to 600 ms when a new shader was compiled.
- **Cause.** Metal picks the newest shader language by default, where one combiner shader took about 540 ms to compile on the
  test Mac against about 43 ms with version 3.0.
- **Fix.** `nv2a_metal/mtl_render.m` compiles with MSL 3.0 (`RECOMP_MTL_LANG` picks another). Compiled programs are recorded and
  prepared at the next start.
- **Proof.** On a first run the worst compile frame fell from 5,553 ms to 176 ms; a second run had no compile stall.
- **Lesson.** Set the shader language version; do not take the system's default.

### Smaller faults

- **Delay on screen.** The wait between a frame's vblank and the refresh that shows it only ever grew. It shrinks again
  (`nv2a_metal/mtl_pace.c`).
- **Hidden window.** macOS App Nap slowed the game to about 40 fps. The app asks not to be napped
  (`engine/src/apple/apple_window.m`).
- **Also from this game, in the shared renderer and executor:** reflection, sphere and normal map texture coordinates; stencil
  operation 0 is ZERO; the alpha test compares the rounded 8-bit value; fixed-function lighting does not flip normals that face
  away (`RECOMP_FF_FLIP_NORMALS=1` flips them).

## What looks like a fault and is not

- **Loading screens** show 20 pictures a second by the game's own design. During a load every thread waits.
- **Single slow frames** can come when the game loads a package on its own thread.
- **The sticks** go to the game as the pad reports them (`game_stick_range()` is 0). The game zeroes each axis under 0.25
  itself (poll `0x229F90`, `0x2ED468`), and counts an analog button as held above 1.

## Update from 0.1.x

- **Cause.** 0.1.x kept saves in `game/UDATA` and `TDATA`, had other settings keys and its own build folder.
- **Fix** (`games/hppoa/installer/`). Before the app swap the old `settings.ini` is copied. After it, saves move to
  `saves/xboxrecomp/` (merged, never overwritten), changed settings are carried over, the old file stays as
  `settings-0.1.ini`, and each dropped value gets a log line. A step that fails is done again by the next install.
- **Proof.** The real installer from a DMG on a copy of a 0.1.2 install: five save files identical; a forced failure and a retry
  worked; a wrong disc and an incomplete folder were refused. The moved save loads from the menu and plays.

## Known limits and not proven

- The later chapters and the end of the game are not tested.
- The cause of the [sound decoder crash](#a-crash-in-the-sound-decoder-cause-not-proven-guarded) is likely, not proven.
- Strength of shadows, the orange skins and the "Off" glyph are not compared with a console.
- A chapter started with `HPPOA_START_CHAPTER` and a room that needs its story can leave loading with no end.
- The delay between the controller and the screen was not measured.
