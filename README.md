<p align="center"><img src="docs/screenshots/hppoa/logo.webp" alt="Harry Potter and the Prisoner of Azkaban title screen" width="640"></p>

# Harry Potter and the Prisoner of Azkaban for Mac

*Harry Potter and the Prisoner of Azkaban* (Xbox, 2004) as a native app for Apple Silicon Macs.

**[Download](https://github.com/sanyokkua/hp3-poa-xbox-port/releases/latest)** · [Install](#install) · [Controls and settings](#controls-and-settings) · [Player guide](docs/player-guide.md) · [Problems?](docs/troubleshooting.md)

More games ported to the Mac are on this site: **[Mac Game Ports](https://sanyokkua.github.io/porting-kit/)**

> [!IMPORTANT]
> This is an unofficial fan project, made in free time. No game files are included: you need your own copy of the game.

| | |
|---|---|
| Game | Harry Potter and the Prisoner of Azkaban |
| Developer, publisher | EA UK, Electronic Arts |
| Year, genre | 2004, action-adventure |
| Ported from | Xbox, USA disc |
| Runs on | Macs with Apple Silicon (M1 or newer), macOS 15 or newer |
| Status | **Partly tested**, version 0.2.2: played from the train into Hogwarts and its first challenge rooms; the later chapters are not tested |

## About

You play the third year at Hogwarts as Harry, Ron and Hermione. You swap between the three, cast spells, solve puzzles and explore the castle.

This port turns the original Xbox program into a Mac program. It is not an emulator. An installer on your Mac builds the game from your own disc image. The levels, music and movies come from your disc. The default settings do not change how the game plays.

What is added:

- a sharper picture, up to 8 times the original resolution;
- smoother edges, sharper floors and walls, brightness, and an optional glow around lights;
- a wide picture and 60 fps, both off at first;
- skip the logo movies and the cutscenes;
- a settings menu over the game;
- Xbox, PlayStation and many other controllers, or the keyboard.

The project is worked on when there is free time, so answers and fixes can take a while.

## Screenshots

| | |
|---|---|
| ![The main menu with Harry, Ron and Hermione beside New Game, Load Game, Bonus Activities and Options](docs/screenshots/hppoa/01-menu-main.webp) | ![Harry and Ron run through the dining car](docs/screenshots/hppoa/02-gameplay-train.webp) |
| Main menu | The dining car |
| ![Harry stands in the luggage car of the train, among trunks and parcels](docs/screenshots/hppoa/03-gameplay-luggage-car.webp) | ![The settings menu over the main menu, open at Graphics](docs/screenshots/hppoa/04-settings-graphics.webp) |
| The luggage car | Settings menu |

**The macOS security warning.** It comes once, when you open the installer ([what to do](docs/troubleshooting.md#macos-blocks-the-installer)). The picture is an example: your installer has another name.

<img src="docs/screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

**Resolution Scale** (a part of the picture):

| 1x (original) | 2x | 4x |
|---|---|---|
| ![Harry runs through the door into the luggage car, drawn at 1x](docs/screenshots/hppoa/compare-scale-1x.webp) | ![The same moment at 2x](docs/screenshots/hppoa/compare-scale-2x.webp) | ![The same moment at 4x, with sharper lines](docs/screenshots/hppoa/compare-scale-4x.webp) |

**Aspect Ratio**, the same moment:

| 4:3 (original) | 16:9 | Screen (on a 16:10 display) |
|---|---|---|
| ![Harry runs from the corridor into the luggage car, in 4:3](docs/screenshots/hppoa/compare-picture-4x3.webp) | ![The same moment in 16:9, with more at the sides](docs/screenshots/hppoa/compare-picture-16x9.webp) | ![The same moment in 16:10](docs/screenshots/hppoa/compare-picture-16x10.webp) |

## Install

**You need:**

- a Mac with Apple Silicon and macOS 15 or newer;
- your own disc image (ISO) of the **USA** Xbox version, or a folder copied from that disc. Other versions do not work;
- 2.3 GB of free disk space;
- Apple's free Command Line Tools. The installer tells you if they are missing and how to get them.

**Steps:**

1. Download [`Harry-Potter-Prisoner-of-Azkaban.dmg`](https://github.com/sanyokkua/hp3-poa-xbox-port/releases/latest/download/Harry-Potter-Prisoner-of-Azkaban.dmg), always the newest version, and open it. What is new and the checksum: [Releases](https://github.com/sanyokkua/hp3-poa-xbox-port/releases/latest).
2. Open the installer in the window that appears. macOS blocks it the first time, because the app is not checked by Apple. Close the message, open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** ([steps with pictures](docs/troubleshooting.md#macos-blocks-the-installer)).
3. Drop your disc image on the window. The installer shows which game it found. Click **Continue**.
4. Check the folders, click **Install** and wait. It takes about 5 minutes on an M1 Pro; a busy Mac takes longer.
5. Play. **Harry Potter Prisoner of Azkaban** is in your Applications folder.

To update, download the new installer, open it and choose **Rebuild**. To remove the game, open the installer and choose **Remove**. Your saves are kept unless you choose to delete them. More: [Player guide](docs/player-guide.md#update-and-remove).

## Controls and settings

| Action | Controller (Xbox / PlayStation) | Keyboard |
|---|---|---|
| Walk; menus | Left stick | W, A, S, D or arrows |
| Camera | Right stick | I, J, K, L |
| Action; select | A (Cross) | Space or Return |
| Spells | X, Y (Square, Triangle) | Left Shift, F |
| Aim | Right trigger (R2) | X |
| Call your friends | Left trigger (L2) | Z |
| Swap hero; back in menus | B (Circle) | Esc |
| Inventory, map, tasks | Back (Share) | Tab |
| Pause menu | Start (Options) | P |
| **Open the settings menu** | **Back + Start** (Share + Options) | **F1** or **Cmd+,** |

On a MacBook, press **fn+F1**.

The settings menu opens over the game, and most changes work at once. Each setting has a short explanation.

| Section | What you can change |
|---|---|
| Graphics | full screen, resolution, picture shape, FPS counter, smoother edges, texture sharpness, brightness, colors, HDR, glow |
| Sound | master volume, mute |
| Controls | vibration, keyboard use and keys, controller test |
| Tweaks | skip logo movies and cutscenes, frame rate |
| Other | open the folders with game files, saves and logs; reset all settings |

All settings, saves and folders are described in the [Player guide](docs/player-guide.md).

## Known issues

- Nobody has played this port to the end yet. The later chapters are not tested, so save often.
- The game closed by itself once as a story scene started. The likely cause is fixed in 0.2.2, but that is not proven.
- The wide picture and 60 fps are not fully tested, so they are off at first. 60 fps changes the movement a little.
- The game runs at 30 frames a second, as on the Xbox.
- Loading screens: about 20 frames a second; the one before the first level 12 to 25 for about 6 seconds.

Full list and solutions: [Troubleshooting](docs/troubleshooting.md).

## Build the installer yourself

You need the items from [Install](#install), plus [Homebrew](https://brew.sh).

```sh
git clone https://github.com/sanyokkua/hp3-poa-xbox-port.git
cd hp3-poa-xbox-port
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6'
tools/build_deps.sh
/usr/bin/python3 -IB mac/copy_disc.py --game hppoa <your disc image> game/hppoa
GAME_XBE=game/hppoa/default.xbe tools/build_release.sh hppoa
tools/make_dmg.sh <your disc image>
```

The last command writes the installer (`.dmg`) into `build/dmg/`. Each step, tests and debugging: [Development](docs/development.md).

## What is in this repository

| Folder | What is inside |
|---|---|
| `games/hppoa/` | code and settings made for this game |
| `engine/` | the replacement for the Xbox: system, graphics, sound, controllers |
| `overlay/` | the settings menu |
| `installer/`, `mac/` | the installer and the steps it runs on your Mac |
| `tools/`, `tests/` | build tools and checks |
| `docs/` | documentation |

| Document | For |
|---|---|
| [Player guide](docs/player-guide.md) | all controls and settings, saves, folders, update, remove |
| [Troubleshooting](docs/troubleshooting.md) | known issues, solutions, how to report a problem |
| [Architecture](docs/architecture.md) | how the port works |
| [Development](docs/development.md) | build, run, test, release |
| [Game notes](docs/games/hppoa.md) | supported disc and checksums, facts about the game, fixes |
| [All documents](docs/README.md) | the full list, with the notes about each game |
| [Changelog](CHANGELOG.md) | what changed in each version |

This port is made with the [porting kit](https://github.com/sanyokkua/porting-kit), shared by all ports in this series.

## Credits

| Project | Author | Used for | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | translating the Xbox program and running it on a Mac | MIT |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | sound chip | LGPL-2.1-or-later |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reading the Xbox program | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, sound, controllers | Zlib |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | drawing the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | font of the settings menu | Apache-2.0 |

Full list with license texts: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

The project is under the [MIT license](LICENSE), except the sound chip files from xemu, which are under [LGPL-2.1-or-later](LICENSES/LGPL-2.1-xemu.txt). Details: [NOTICE](NOTICE). The license covers this project's code only, not the game.

## Legal notice

This project is not affiliated with or endorsed by Warner Bros., Electronic Arts or Microsoft. Harry Potter characters, names and related indicia are trademarks of and © Warner Bros. Entertainment Inc. Xbox is a trademark of Microsoft. All other trademarks belong to their owners.

This repository and its downloads contain no game code and no game files. You need your own legally obtained copy of the game. Please do not ask for game files.
