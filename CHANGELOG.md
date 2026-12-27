# Changelog

## 0.2.2 (2026-12-27)

This update adds settings for the picture and the sound. It also fixes a stop on a black screen during movies and a rare freeze after New Game.

### Game

- Fixed: the game could stop on a black screen in a movie.
- Fixed: in rare cases the game froze right after New Game.

### Settings

- New: **Sharpening**, **Saturation**, **Warmth** and **Mute**. The picture and the sound stay as they were until you change them.
- New: **HDR**, for screens that can show it. It is experimental and off.
- Improved: long button names and descriptions in the table of keys fit their column.
- Changed: some settings have new names. **Picture** is now **Aspect Ratio**, **Effects** is **Bloom**, **60 fps** is **Frame Rate**. What you chose stays.

### Installer

- Fixed: if the new app cannot be copied completely, for example because the disk is full, the old app comes back.

### Technical

- Changed: parts of the engine are written again, and the port uses the newest shared code of the porting kit.
- Changed: the project is now under the MIT license, except xemu's sound chip files (LGPL-2.1-or-later).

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

- The game closed by itself once while a scene was starting, because the sound decoder was given a bad address. The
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

- Movies: the WB logo no longer freezes for up to a second and a half.
- Full screen: the first frames can no longer fill only the top-left part of the screen.

## 0.1.0 (2026-11-25)

First release, for the Xbox USA disc of *Harry Potter and the Prisoner of Azkaban*. Played from the logos through the Hogwarts Express into Hogwarts, up to the Marauder's Map challenge.

- Saving and loading, a controller with vibration, and the keyboard.
- 30 frames a second as on the Xbox, or 60.
- A settings menu over the game: picture, sound, controls, and tweaks to skip logo movies and cutscenes.
- An installer that builds the game from your own disc image.
- Known limits: 4:3 only; the PAL disc does not work.
