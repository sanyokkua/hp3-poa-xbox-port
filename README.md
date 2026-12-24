# Harry Potter Prisoner of Azkaban for Mac

*Harry Potter and the Prisoner of Azkaban* (EA UK / Electronic Arts, 2004), the original Xbox version, running natively on Apple
Silicon Macs.

## What it is

The game's own program, translated from the Xbox's x86 code into C and compiled for your Mac. It is not an emulator: there is no
virtual Xbox, the game runs as a normal Mac app, with the disc's own levels, voices, music, cutscenes and movies. On top of that it
has the things that make it play well on a Mac: up to 8x the Xbox's resolution, anti-aliasing, sharper textures at an angle,
bloom, a settings menu over the game, a controller or the keyboard, and an installer app. Experimental, and off by default: a
wide picture (16:9) and 60 fps. Tweaks: skip the logo movies, and skip cutscenes.

This port stands on other people's work; see [Thanks](#thanks). The three Harry Potter games on the Xbox are by different
studios (Warthog, Eurocom, EA UK) and have different engines; only the Xbox platform stack is shared. This one runs on EA UK's
own engine ("Tb"), not RenderWare.

**Version 0.2.1** (2026-12-24). Experimental, worked on when time allows; **not actively supported**. You need your own
disc image; this repository holds no game code or data.

**Status (2026-12-23):** New Game, the Hogwarts Express and into Hogwarts have been played, with saving and loading, on an M1
Pro. The last play test of the final build (27 minutes at 60 fps and Screen, into Hogwarts and its first challenge rooms, with
many level loads and two saves) found no faults. A 97-minute scripted session (one save, one room, about the same path,
60 fps) ran without a fault and with flat memory.
The game has **not been played from start to finish**.

- Apple Silicon and **macOS 15 or newer** only, and only the **Xbox USA disc** (the PAL edition is not supported).

## New in 0.2.1

- Changing Picture no longer shows a stretched frame.
- Installer: Rebuild and Remove in a copied install no longer touch the files of the original.
- The engine, settings menu and installer are the shared code of all Xbox ports.

## New in 0.2.0

- A new installer app: it checks your disc image, and can stop, rebuild or remove.
- The shared settings menu of this series, with Resolution Scale up to 8x, an FPS counter and a key list.
- Picture 16:9 and Screen (experimental): more of the world at the sides; menus, HUD and movies stay in the middle.
- A 60 fps row in Tweaks (experimental, off).
- Skip Cutscenes works another way: the scene plays all its steps as fast as your Mac can. It is off by default now.
- Opening the settings menu in play pauses the game with its own pause menu.
- The game's clock is locked to the pictures (step lock), so it does not jump during loads.
- A delay before each picture reached the screen no longer grows while you play.
- A guard against one crash in the sound decoder (see Known issues).

All changes: [CHANGELOG.md](CHANGELOG.md).

## Upgrading from 0.1.x

Open the new installer and choose **Rebuild**. It does not ask for the disc again.

- Your saved games move from `game/UDATA` to `saves/xboxrecomp/UDATA`. Nothing already there is overwritten.
- Settings you had changed are carried over where this version has them. The old file stays as `player/settings-0.1.ini`.
- **Not carried over** (the install log names each): Resolution Scale 1.5x, the Fill picture, 60 fps, Bloom with ambient
  occlusion, a vibration strength other than on or off, and Skip Cutscenes "on".
- **Changed defaults:** Skip Cutscenes and Effects (bloom) are off now. **Enter** is only the A button; **P** is Start.

This was tried with the real installer on a copy of a 0.1.2 install: the save files were identical afterwards, and
the moved save loads in the new game.

How it was made, step by step: [docs/PORTING.md](docs/PORTING.md). Changes per version: [CHANGELOG.md](CHANGELOG.md).

## Install and play

You need an **Apple Silicon Mac with macOS 15 or newer** and your own disc image (ISO) of the **USA Xbox release** of
*Harry Potter and the Prisoner of Azkaban*. Nothing of the game is included: the installer builds it on your Mac from your disc.

1. Download `Harry-Potter-Prisoner-of-Azkaban-<version>.dmg` from [Releases](https://github.com/sanyokkua/hp3-poa-xbox-port/releases) and open it.
   **Harry Potter Prisoner of Azkaban Installer** runs right from the disk image: copying it to Applications is not
   needed. It is not a launcher: once the game is installed you can delete it; open it from the DMG again to update or
   remove the game.
2. **Open it.** The installer isn't notarized by Apple, so the first time macOS refuses. Close that message (don't move it to the
   Trash), go to **System Settings > Privacy & Security**, scroll to the message about it, click **Open Anyway** and confirm.
3. **Apple's Command Line Tools.** The game is compiled with them. If they aren't installed, macOS offers to install them: click
   Install, and the installer goes on by itself when they are there.
4. **Drop your disc image** on the window, or click Choose. The installer checks that it is the USA disc, copies the game's
   files (about 1.9 GB) into `~/Library/Application Support/Harry Potter Prisoner of Azkaban`, translates the game's program
   to C and compiles it. It takes a few minutes, once (about 4 and a half minutes on an M1 Pro). A window shows how far it is.
5. **Harry Potter Prisoner of Azkaban** is put in Applications (in `~/Applications` when Applications isn't writable).
   Play it from there. You can delete the disc image afterwards. Opening the installer again offers **Rebuild** (keeps your
   saves and settings), **Remove** (keeps them unless you tick the box) and **Show info**.

### Controls

**A controller** works as on the Xbox: anything macOS knows (Xbox, PlayStation, MFi); the game's rumble is passed to it.
Connect it before or while the game runs. The sticks go to the game as the pad reports them; the game has its own dead zone.

**The keyboard** drives the game when no controller is connected (Controls > Keyboard as Controller can make it always or
never):

| Key | Xbox controller | In the game |
|---|---|---|
| Arrows | D-pad and left stick | menus, walking |
| W A S D | left stick | walking |
| Space, Enter | A | action, select |
| Esc, Backspace | B | back, swap character |
| Left Shift / F | X / Y | spells |
| X / Z | right / left trigger | aim / call your friends |
| Q / E | White / Black | not checked yet |
| P | Start | passes the title screen, pause |
| Tab | Back | inventory, map, tasks |
| I J K L | right stick | the camera |

The keys can be changed in the settings menu (Controls). The controller's buttons are the game's own Xbox layout. A modern pad's bumpers stand in for the
original controller's White and Black buttons: **LB is White, RB is Black** (as in xemu), the triggers are the triggers and the stick
clicks are L3 / R3. A press shorter than one of the game's frames is still seen once.

### The settings menu

Open it with **Back + Start** together on a controller, or **F1** (on a MacBook **fn+F1**, unless the F-keys are set as standard
keys) or **Cmd+,**. While the menu is open the game gets no input. In play, opening it also opens the game's own pause menu;
closing the settings leaves that pause menu up. The menu has the pages Graphics, Sound, Controls, Tweaks and Other. Under the
list, the chosen setting says what it does, what you will see and what to watch out for. Every setting applies at once, except
Skip Logo Movies.

| Page | Setting | Choices (default in bold) | What it does |
|---|---|---|---|
| Graphics | Display mode | Window, **Full Screen** | window or whole screen (F11 also switches, for this run) |
| | Resolution Scale | 1x (640 x 480) to 8x; **the best step for your display, at most 3x** (2x if the display is unknown) | draws the game at a multiple of the Xbox's size; higher steps cost graphics power |
| | Picture | **4:3**, 16:9, Screen | 4:3 is the Xbox's own. 16:9 and Screen (your display's shape, up to 16:9) show more at the sides; **experimental** |
| | Show FPS | **Off**, On | pictures a second and the slowest one, in a corner (Cmd+Option+F) |
| | FPS Corner | **Top left**, Top right, Bottom left, Bottom right | where those numbers are |
| | FPS Size | Small, **Medium**, Large | how big they are |
| | Anti-Aliasing | Off, **On** | smooths jagged edges |
| | Anisotropic Filtering | Off, 2x, 4x, 8x, **16x** | sharper textures seen at a slant |
| | Gamma | **Original**, Modern, Warm | Original is the game's own screen curve; Modern is brighter, Warm yellower |
| | Effects | **Off**, Bloom | an extra soft glow on top of the game's own; next to nothing was seen of it in the places checked |
| Sound | Master Volume | 0% to **100%** | the whole game's loudness |
| Controls | Vibration | Off, **On** | the pad's rumble |
| | Keyboard as Controller | Off, **Without a controller**, Always | when the keyboard plays the game |
| Tweaks | Skip Logo Movies | **Off**, On | no EA and Warner Bros. logos at the start (restart the game) |
| | Skip Cutscenes | **Off**, On | press **Start** or **Back** during a story scene: it plays silently and much faster to its own end. Each scene needs its own press |
| | 60 fps | **Off**, On | 60 pictures a second instead of 30; **experimental, changes the game** |

The Controls page also shows the pad and key list. The Other page opens the game files, saves and logs folders, shows About,
resets all settings and has **Exit Game**. The game's own sliders for music, speech and effects are in its **Options**. What is
proven for each row: [docs/settings-audit.md](docs/settings-audit.md).

### Saving and quitting

The game saves the way it always did: **Save Game** in the pause menu (Start), into one of its slots, **Load Game** on the title loads it (saving is off on the train, as on the console). To quit, use **Exit Game** in the settings menu (it asks first), **Cmd+Q**, or close the
window. Progress since your last save in the game is lost, as when an Xbox is switched off.

### Your files

Everything is in `~/Library/Application Support/Harry Potter Prisoner of Azkaban/` (`game/`, `saves/` and `logs/` can be
elsewhere if you changed them at install):

| Folder | What |
|---|---|
| `game/` | the disc's files |
| `saves/` | the game's saves (`xboxrecomp/UDATA/`) and the Xbox hard disk the runtime models |
| `player/` | `settings.ini` (the settings menu) |
| `cache/` | the runtime's caches |
| `logs/` | `hppoa.log` (the last five runs) and the installer's logs |

To remove the game, open the installer and choose **Remove**.

## Known issues and limits

- **One crash is not explained.** On 2026-12-23 the game closed by itself once, while a scene in a level load was starting: the
  sound decoder was about to read at an address outside memory. The cause is not proven. The game now plays that piece of sound
  as silence and writes a line that starts with `[sound]` to the log. It has not come back since (27 minutes of play).
  If you find one in `hppoa.log`, please attach the log to an
  issue.
- **The later parts of the school year are untested.** The game has not been played from start to finish.
- **Smoothness at 30 fps.** The game runs at 30 fps, as on the Xbox. It can feel less smooth and slower to react than Chamber
  of Secrets or Sorcerer's Stone, which run at 60. One cause (a delay before each picture that grew during play) is fixed. The
  whole delay from pad to screen has not been measured.
- **16:9 and Screen are experimental.** The game knows only 4:3, so the port draws the left and right parts. Doors, props and
  people are now drawn there. A person's head, and probably the eyes, can turn a little as the person comes in from the side.
  The owl, Peeves and a Carpe Retractum target at the sides were not seen in any test. 4:3 is not affected.
- **60 fps is experimental and off by default**, because it changes the game's step: each step is half as long, so movement
  differs slightly from the Xbox. Nothing was found broken in walking, spells, the ledge, the glide, climbing, loading, scenes
  or a 97-minute session. **Not tested:** the Carpe Retractum pull, lip sync by ear, and collisions compared side by side. At
  60, loading takes about half the game time. From 4x Resolution Scale up, some pictures take too long for 60 (M1 Pro).
- **Skip Cutscenes needs a press** of Start or Back during a scene; turning it on alone skips nothing. A skipped scene is not
  cut off: a long one still takes a few seconds, at about 27 pictures a second in heavy scenes.
- **Loading screens** run at 20 pictures a second by the game's own design.
- **Short pauses** can happen the first time an effect is drawn (the Mac builds its shader), more in the first run.
- A bright flash on characters' clothes and faces was seen for a few pictures after one camera change in the dining car. It is
  probably the game's own lighting; not proven.
- **Only the USA Xbox disc.**

If something breaks, the log (Other > Logs) says where; please attach it to an issue.

## Screenshots

| | |
|---|---|
| ![The main menu](docs/screenshots/main-menu.webp) | ![A cutscene on the Hogwarts Express](docs/screenshots/train-cutscene.webp) |
| The main menu | A cutscene on the Hogwarts Express, with subtitles |
| ![The train corridor](docs/screenshots/train-corridor.webp) | ![The sixth floor](docs/screenshots/sixth-floor.webp) |
| Free play in the train corridor | Hogwarts: the sixth floor, Ron and Harry |
| ![The library](docs/screenshots/library.webp) | |
| The library | |

Taken with version 0.1.x on an M1 Pro at 3x, from scripted runs; the 4:3 picture.

## How it works

The Xbox runs the game's program, an x86 file called `default.xbe`, on an Intel CPU with Microsoft's kernel and an NVIDIA
graphics chip. A Mac has none of these, so:

- **The program is translated once.** A translator written in Python (xboxrecomp's) reads `default.xbe`, finds its functions
  and writes each as a C function. Apple's compiler turns that C into ARM code for your Mac. This happens on your
  Mac, from your disc, when you install: the download holds none of the game.
- **A runtime stands in for the Xbox.** What the game asked of the Xbox's kernel (threads, files, saves, timers) is done by
  xboxrecomp's runtime with macOS. The memory layout is the Xbox's own, so the game's pointers work unchanged.
- **Graphics:** the game still talks to the Xbox's graphics chip (it writes the chip's command lists). The runtime reads those
  commands and nfsu2-ios's Metal renderer draws them on your Mac's GPU, at a higher resolution. For the Harry Potter games the
  renderer learned fog, the chip's video overlay and details of the XDK the NFS games never used; for this one, the console's
  per-pixel depth clamp and near-plane cull, the fixed-function path for inline vertices (the shadow fade mask, the lock-on
  ring), and generated reflection texture coordinates.
- **The game clock (step lock):** the game's time moves with the pictures it shows, two NTSC vblanks each, so loads and a
  busy Mac do not make it jump.
- **Sound:** the Xbox's audio chip is emulated (code from the xemu emulator) and played through SDL. The movies are the game's
  own `.mad` files, decoded by EA's own player in the game, on the CPU.
- **Hand-written parts:** some functions are wrapped or replaced by hand in `games/hppoa/` (`hooks.c`, `clock.c`, `view.c`,
  `pause.c`, `tweaks.c`, `apt_text.c`, `sound_guard.c`): the step lock, the wide picture, the pause, the logo and cutscene
  skips, a text fix and the sound guard.

## Architecture

### From your disc to the app (once, when you install)

```mermaid
flowchart LR
    ISO["your disc image<br/>(Xbox, USA)"] -->|"disc check, copy"| GAME["the disc's files<br/>Application Support"]
    GAME -->|"default.xbe"| LIFT["xboxrecomp's translator<br/>(Python + Capstone)"]
    LIFT --> C["the game's code as C"]
    C --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["installer kit: the runtime, the Mac host<br/>and the settings menu, compiled; SDL"] --> CLANG
    CLANG --> APP["Harry Potter Prisoner of Azkaban.app<br/>(icon from the disc's title image)"]
```

### While you play

```mermaid
flowchart TB
    subgraph mac["Mac host (engine/src/apple, overlay/)"]
        EV["main thread: window, keyboard,<br/>controllers (SDL)"]
        MENU["settings menu (Dear ImGui)"]
        PLAYER["player folder, settings.ini"]
    end
    subgraph game["the game (translated to C)"]
        CODE["the game's functions<br/>+ hand-written hooks (games/hppoa)"]
    end
    subgraph runtime["Xbox runtime (xboxrecomp)"]
        KRN["kernel: threads, files, saves, timers"]
        PAD["controller"]
        APU["audio chip (from xemu)"]
        PB["graphics command lists"]
    end
    EV --> PAD --> CODE
    EV -->|"Back+Start, F1"| MENU
    CODE --> KRN
    CODE --> APU --> OUT["SDL sound"]
    CODE --> PB --> MTL["Metal renderer<br/>+ picture effects"]
    MENU -->|"drawn over the frame"| MTL
    MTL --> SCREEN["your screen"]
```

### The repository

| Folder | What |
|---|---|
| `engine/` | shared code: the runtime and translator (`xboxrecomp/`), the Mac host (`src/apple/`), boot, pad and step lock (`src/common/`), the XDK library hooks (`src/xdk/`) |
| `games/hppoa/` | this game: hooks, step lock, Picture, pause, tweaks, dev tools, settings table, seeds, game facts, upgrade from 0.1.x |
| `overlay/` | the settings menu (Dear ImGui and the Roboto font) |
| `installer/`, `mac/` | the installer app and the scripts it runs on your Mac (disc check, copy, build, icon, app) |
| `tools/` | for developers: dependencies, release build, boot check, play, recording and replay, the DMG, the publish check |
| `tests/` | the DMG holds no game code or data; the shared code names no game; tests of the scripts |
| `docs/` | how the port was made, the settings audit, screenshots |

Everything the port is built from is in this repository; nothing is downloaded at build time but SDL's pinned source and
Capstone (pip). The repository and the DMG hold no game files and no translated code.

### Build from source (macOS, Apple Silicon)

```sh
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6'
python3 mac/copy_disc.py --game hppoa <your .iso> game/hppoa   # the disc's files
tools/build_deps.sh                   # SDL3 + sdl2-compat -> build/deps
GAME_XBE=game/hppoa/default.xbe tools/build_release.sh hppoa   # translate and build -> build/release/hppoa
RECOMP_NO_DIALOG=1 tools/smoke.sh hppoa 75   # boot check with frame dumps
tools/play.sh hppoa                   # play this build (its own player folder)
tools/make_dmg.sh <your .iso>         # the installer DMG, checked by tests/dmg_no_game_code.sh
ctest --test-dir build/release/hppoa  # unit tests
installer/test.sh                     # the installer's tests
```

Check the options at the top of each script. Developer switches and working rules: [AGENTS.md](AGENTS.md) and
[docs/PORTING.md](docs/PORTING.md). The installer without a window: `HPPOA_NO_UI=1` with `HPPOA_IMPORT_ISO=<image>` and
`HPPOA_INSTALL_DIR=<folder>`. Disc check: `python3 mac/xbe_check.py <default.xbe>`.

## Documentation

| Document | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [docs/PORTING.md](docs/PORTING.md) | how the port was made: each problem, its cause, the fix and the evidence |
| [docs/settings-audit.md](docs/settings-audit.md) | what each setting changes and what is proven |
| [AGENTS.md](AGENTS.md) | for developers and coding agents |

## Thanks

This port is built on other people's work. Its shared engine, settings menu and installer are those of the
[Sorcerer's Stone port](https://github.com/sanyokkua/hp1-xbox-port). Up to 0.1.2 it ran on the engine of the
[Chamber of Secrets port](https://github.com/sanyokkua/hpcos-xbox-port), which came from the
[NFS Underground 2 port](https://github.com/sanyokkua/nfsu2-xbox-port).

| Project | Author | What it gives this port | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | the Xbox translator and runtime | MIT |
| [HP-POA-Xbox-Recomp](https://github.com/MiddleDucky/HP-POA-Xbox-Recomp) | MiddleDucky | facts about this very game (hidden functions, the clock and cutscenes at 60 fps, the movie player, the second skin pass) | MIT |
| [HP3-Recompiled](https://github.com/Barthes-Recompiled/HP3-Recompiled) | Barthes-Recompiled | facts about this very game (bring-up notes, region data, hidden functions, the clock) | MIT |
| [nfsu1-sw](https://github.com/antoxa2584x/nfsu1-sw) | antoxa2584x (Anton Artemov) | how an Xbox game is translated, and the lifter and runtime fixes that remain in the shared engine | no license file; used with credit under this project's GPL-3.0-or-later |
| [nfsu2-ios](https://github.com/myUdav4iik/nfsu2-ios) | myUdav4iik | generic engine changes, as far as they remain. Up to 0.1.2 this port ran on its Apple host and Metal renderer | no license file; as above |
| [nfsu1-android](https://github.com/cherepavel/nfsu1-android) | cherepavel | ideas behind runtime fixes in the shared engine | GPL-3.0-or-later |
| [HP-COS-Xbox-Recomp](https://github.com/MiddleDucky/HP-COS-Xbox-Recomp), [HP2-Recompiled](https://github.com/Barthes-Recompiled/HP2-Recompiled) | MiddleDucky, Barthes-Recompiled | runtime fixes that came with the Chamber of Secrets port in 0.1.x | MIT |
| [HP-PS-Xbox-Recomp](https://github.com/MiddleDucky/HP-PS-Xbox-Recomp) | MiddleDucky | the controller design used in 0.1.x | MIT |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | the audio chip in xboxrecomp | LGPL-2.1-or-later |
| [NFSU2Deadware](https://github.com/LeoDeadware/NFSU2Deadware) | LeoDeadware | the Mac engine patches and tools behind 0.1.x | MIT |
| [reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) | bystritskiy | the idea of the disc check by section digests | MIT |
| [SpeedBreaker](https://github.com/SpeedBreakerProject) | project(u) | the idea and style of these Mac ports, the settings menu's design | GPL-3.0 |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | draws the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | the settings menu's font | Apache-2.0 |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reads the x86 code for the translator | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, input, controllers, sound | Zlib |

Other ports in this series: [Sorcerer's Stone](https://github.com/sanyokkua/hp1-xbox-port),
[Chamber of Secrets](https://github.com/sanyokkua/hpcos-xbox-port), [NFS Underground](https://github.com/sanyokkua/nfsu-xbox-port),
[NFS Underground 2](https://github.com/sanyokkua/nfsu2-xbox-port), [NFS Hot Pursuit 2](https://github.com/sanyokkua/nfs-hp2-ps2-port).

The license texts are in [LICENSES/](LICENSES/) and in the installer; details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GPL-3.0-or-later as a whole ([LICENSE](LICENSE), [NOTICE](NOTICE)). The installer, the settings menu, `games/hppoa/` and the
parts of `engine/` written for this project (named in [NOTICE](NOTICE)) are MIT. The files of nfsu1-sw and nfsu2-ios that remain
keep their authorship and have no license file upstream. **If you reuse this code, keep the credit to those projects and their
links.** xboxrecomp's xemu parts stay under the LGPL-2.1: the installer links them on your Mac, so they can be relinked with
your own versions.

## Legal notice

Unofficial fan project, not affiliated with or endorsed by Warner Bros., Electronic Arts or Microsoft. Harry Potter characters,
names and related indicia are trademarks of and © Warner Bros. Entertainment Inc.; the game was developed by EA UK and published by Electronic Arts Inc.;
Xbox is a trademark of Microsoft. This repository and its releases contain no game code and no game data: you need your own
legally obtained copy of the game, and the game is built from it on your own Mac.
