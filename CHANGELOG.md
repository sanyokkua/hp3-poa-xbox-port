# Changelog

## 0.2.1 (2026-12-24)

### Fixes

- Changing Picture no longer shows a stretched frame.
- A settings change that could not be saved is tried again when you quit.

### Improvements

- Installer: Rebuild and Remove in a copied install no longer touch the files of the original.
- macOS lists the game under adventure games.

### Technical changes

- The engine, settings menu, installer and tools now come from one shared code base (porting-kit), the same in all Xbox ports.
- The game's memory is laid out the same way at every start.

Already installed? Open the new installer and choose **Rebuild**: it does not ask for the disc again. Your saves and settings stay.

## 0.2.0 (2026-12-23)

The port moved to the shared engine, settings menu and installer of the Sorcerer's Stone port.

### Upgrading from 0.1.x

- Open the new installer and choose **Rebuild**. It does not ask for the disc again.
- Your saved games move to the new save folder unchanged. Nothing already there is overwritten.
- Settings you had changed are carried over where this version has them; the old file is kept as `settings-0.1.ini`.
- Not carried over, and named in the install log: the 1.5x resolution scale, the Fill picture, 60 fps, Bloom with ambient
  occlusion, and a vibration strength other than on or off.
- Skip Cutscenes is now off unless you turn it on (Tweaks); in 0.1.2 it was on. If you had turned it off, it stays off.
- Effects (bloom) is now off unless you turn it on; in 0.1.2 it was on.
- Keyboard: Enter is now only the A button. Press **P** for Start.

### New

- A new installer window. It checks your disc image and refuses another game or a file that is not a disc image. It can stop,
  rebuild and remove.
- A new settings menu (pages Graphics, Sound, Controls, Tweaks, Other) with an FPS counter. Opening it in play pauses the game
  with its own pause menu.
- Resolution Scale up to 8x; the first start picks the best step for the display, at most 3x.
- Picture **16:9** and **Screen** (experimental, 4:3 is the default). More of the world shows at the sides, with doors, props
  and people. The HUD, menus and movies stay in the middle; the menus' and loading screen's bars go the full width.
- **60 fps** in Tweaks (experimental, off; it changes the game's step).
- **Skip Cutscenes** works another way: after a press of Start or Back the scene runs all its own steps without waiting for the
  display, silent, to its own end.

### Fixed

- The game's clock no longer jumps ahead while a level loads: its time is locked to the pictures.
- A load at 60 fps no longer ends with one false step of a tenth of a second.
- Start or Back pressed just before a story scene no longer skips it.
- The delay before a picture reaches the screen no longer grows during play.
- A character's face and clothes (Malfoy on the train) no longer flip between normal and orange.
- An installed game whose window is hidden keeps its speed.
- A movie that waits for the TV's even field can no longer stay black.
- At 16:9 and Screen, a side object's temporary pose is no longer in memory while another part of the game runs, and only bones
  that still belong to the object are written.
- Exit Game waits for a save that is still being written. The installer's Remove refuses while the game runs.

### Known crash, guarded

- In one play test the game closed by itself while a scene was starting, because the sound decoder was given a bad address. The
  cause is not proven. That piece of sound now plays as silence and is written to the log (`[sound]`).

### Changed

- The sticks go to the game as the pad reports them (0.1.x stretched them by a learned travel).
- The 0.1.x "Frame Rate", "Fit / Fill" and ambient occlusion choices are gone.

## 0.1.2 (2026-11-28)

- Fixed the picture being stretched wider than the game draws it: with Picture set to Fit you now see the game's 4:3
  picture with bars at the sides.
- Installed an earlier version? Open the new installer and choose **Rebuild**: it does not ask for the disc again, and your
  saves and settings stay.

## 0.1.1 (2026-11-26)

- Movies: the WB logo no longer freezes for up to a second and a half. The renderer checked only a sample of each movie
  frame for changes and missed many frames of the dark logo; it now checks the whole frame (found in the Goblet of Fire
  port).
- Full screen: the frame is laid out in the size of the screen it is drawn to, so the first frames after going full
  screen can no longer fill only the top-left corner (found in the Goblet of Fire port; not seen on this game, kept as a
  guard).

## 0.1.0 (2026-11-25)

First release: the Xbox USA disc of *Harry Potter and the Prisoner of Azkaban*, built on the player's Mac. Played from the
logos and the intro movie through New Game, the Hogwarts Express (the corridor, the luggage car, the Flipendo tutorial, the
dementor) and on into Hogwarts (the Gryffindor dormitory and common room, the sixth floor, the library, the Defence Against
the Dark Arts classroom, the Marauder's Map challenge); saving and loading work. The owner's fourth play test found no issues.

- Base: the engine of the Harry Potter and the Chamber of Secrets port (sanyokkua/hpcos-xbox-port), which is the NFS
  Underground 2 port's engine (xboxrecomp, nfsu2-sw, nfsu2-ios's Apple host and Metal renderer, NFSU2Deadware's Mac
  patches) by way of the Sorcerer's Stone port. This game's facts (hidden functions, the XInput functions, the game clock,
  the cutscene manager, the movie player) from HP-POA-Xbox-Recomp and HP3-Recompiled, each checked on this disc. The game
  runs on EA UK's own engine ("Tb"), not RenderWare.
- The game: the logos and the `.mad` movies, the title, New Game, Load Game, cutscenes with speech and subtitles, free play
  with spells, the HUD and the pause menu, the game's Options, music, speech and effects. 30 fps as on the console, or 60
  fps with the game clock at real speed.
- In-game settings menu (Back + Start, F1 or Cmd+,): Display (incl. **Frame Rate**: Original 30 fps or 60 fps), Graphics
  (anti-aliasing, anisotropic filtering, bloom and ambient occlusion, gamma), Audio, Input (vibration, keyboard), Tweaks and
  Advanced. Tweaks: **Skip Logo Movies**, and **Skip Cutscenes** (on by default): press Start or Back in a cutscene; the
  ones the game lets you skip end at once, the others (almost all) play to their own end about six times as fast and
  silent, so every event in them still happens and the story goes on.
- Controller with rumble and keyboard; a radial dead zone on the sticks, and the stick's range learned per direction, so a
  pad that reaches full tilt walks and runs over the whole travel.
- Renderer work found with this game (details in `docs/PORTING.md`): the shadow fade mask and the lock-on ring (inline
  vertex batches in fixed-function mode, 2-vertex lines), per-pixel depth clamp and near-plane cull as on the console's
  chip (no rug or floor patch cut along a straight line, no flat close-up in cutscenes), the polygon-offset slope at higher
  resolutions, reflection/normal/sphere map texture coordinates, subtitles (palette textures rewritten in place are
  uploaded again), the cutscene models' skin colour, Options text without stray "(" glyphs, shaders compiled as Metal 3.0
  (a first-seen effect no longer stalls the frame for half a second).
- Game fixes: the dormitory trunk search no longer hangs (8 functions reached only through state tables are lifted, found
  by the new `tools/immscan.py`); the console's NTSC video region is reported.
- Everything the port is built from is in the repository (`engine/`): no download at build time.
- The app keeps everything in `~/Library/Application Support/Harry Potter Prisoner of Azkaban`; logs in `logs/`.

Known limits: 4:3 only (no widescreen); the USA disc only (no PAL); at 60 fps HP-POA-Xbox-Recomp's lip-sync and ledge-step
fixes are not ported; specular lighting is not computed; character shadows' strength not compared with a console.
