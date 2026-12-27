# Architecture

How the port works. Building it: [Development](development.md). Facts about one game: [game notes](games/hppoa.md).

## In short

The game's program, `default.xbe`, is x86 code written for the Xbox. The installer translates it once into C and compiles it
for your Mac. The download holds none of the game. A runtime answers what the program asks of the console: files, threads,
timers, graphics, sound and controllers. The memory layout is the Xbox's own, so the game's pointers work unchanged.
Hand-written code in `games/hppoa/` replaces or wraps some of the game's functions: for the clock, the wide picture, the pause, the
logo and cutscene skips, a text fix and a guard in the sound decoder.

## From your disc to the app

Once, when the player installs:

```mermaid
flowchart LR
    ISO["disc image<br/>(Xbox, USA)"] -->|"check, copy"| GAME["the disc's files"]
    GAME -->|"default.xbe"| RC["translator<br/>(Python, Capstone)"]
    RC --> SRC["the program as C"]
    SRC --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["from the installer: runtime,<br/>game hooks, settings menu, SDL"] --> CLANG
    CLANG --> APP["the app"]
    GAME -->|"title picture"| APP
```

## While you play

```mermaid
flowchart TB
    INPUT["main thread: window,<br/>keyboard, controllers (SDL)"] --> MENU["settings menu"]
    INPUT --> PAD["controller (USB pad)"]
    PAD --> CODE["game thread: the game's program<br/>and hand-written parts"]
    CODE --> SYS["system: files, threads, time, saves"]
    CODE --> GFX["graphics command lists"]
    CODE --> SND["audio chip, then SDL"]
    GFX --> MTL["Metal renderer and picture effects"]
    MTL --> SCREEN["screen"]
    MENU -->|"drawn over the frame"| MTL
```

The main thread owns the window, the keyboard and the controllers. The game runs on a thread of its own and starts its own
further threads, as on the Xbox.

## Parts

| Part | Where | What it does |
|---|---|---|
| Translator | `engine/xboxrecomp/tools/` | finds the program's functions and writes each as C |
| System | `engine/xboxrecomp/src/kernel/`, `engine/src/apple/` | the Xbox kernel on macOS; the window and the player folder |
| Graphics | `engine/xboxrecomp/src/nv2a_metal/` | draws the Xbox graphics chip's command lists with Metal |
| Sound | `engine/xboxrecomp/src/apu/` | the Xbox audio chip (code from xemu), played through SDL |
| Controllers | `engine/xboxrecomp/src/usb/`, `engine/src/common/xbox_pad.cpp` | the Xbox USB controller, fed by SDL |
| Clock | `engine/src/common/steplock.c`, `games/hppoa/clock.c` | gives the game the Xbox's own time per frame |
| Game code | `games/hppoa/` | hooks, picture shape, pause, tweaks, settings table |
| Settings menu | `overlay/`, `games/hppoa/options.cpp` | the menu over the game |
| Installer | `installer/`, `mac/` | the installer app and the steps it runs |

The files listed in `kit.lock` are the porting kit's and are the same in every port.

## Different from the console

- **Speed:** the same with the default settings: in play 30 pictures and 30 world steps a second. If the Mac is
  too slow, the game slows down. **Frame Rate** 60 in Tweaks halves each step
  and changes the game a little.
- **Picture:** higher resolution and optional effects. The wide view is optional; the game itself sees only the 4:3 part.
- **Added:** the settings menu, two skips, a 60 fps choice, keyboard play.
- **Guarded:** a sound packet with a bad read address plays as silence and does not stop the game.
- **Not exact:** room echo in the sound is not computed.
