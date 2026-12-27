# Game notes: Harry Potter and the Prisoner of Azkaban (Xbox)

Facts about this game for developers and AI agents. How each was found: [the log](../PORTING-hppoa.md).

## The game

| | |
|---|---|
| Developer, publisher | EA UK, Electronic Arts ([reference](https://en.wikipedia.org/wiki/Harry_Potter_and_the_Prisoner_of_Azkaban_(video_game))) |
| Year | 2004 (same reference) |
| Engine | EA UK's own (porting kit: `docs/engines/ea-uk-tb-hp3.md`) |
| Original picture and speed | 640×480, 4:3; 30 pictures and world steps a second (29.97) |
| Files on the disc | `default.xbe` (the program), `filesys.dat`, `runtime.cfg`, `data/`; about 1.9 GB |

## Supported discs

| Version | Works | Program | SHA-1 or SHA-256 of the program |
|---|---|---|---|
| Xbox, USA, title id `0x4541004C` | yes | `default.xbe`, 3,190,784 bytes | SHA-1 `51b09e01169fda86f2cb7e5ce45ee80a10268918` |
| Xbox, Europe | no | not checked | |

How the installer recognises the disc: the title id and the size and digest of 13 sections of the program
([`games/hppoa/game.json`](../../games/hppoa/game.json), `mac/xbe_check.py`). The digest of the whole file can differ, because tools
that make disc images change a few bytes of `.text`.

## What is special in this game

- **Clock.** The game reads real time and moves by it. The port gives it two television pictures of time for each picture shown,
  so loading and a busy Mac do not make it jump. Waits and loading have rules of their own (`clock.c`).
- **30 pictures a second** are the game's own speed. The Frame Rate setting 60 shows every television picture and halves the steps.
- **Picture shape.** The game draws 4:3 only and leaves out what is outside. The port widens what the graphics chip gets, tests
  doors, props and people again with the wide view, and gives the game's own logic the 4:3 values.
- **Cutscenes** cannot be cut off: a cut loses their last events, and the story can stop. The port runs all their steps fast.
- **Files the Xbox does not find either:** `fontsfonts.ini`, `texturessymbols.xsh`, `variablesthingvars.txt`. This is no fault.
- **Saves:** `saves/xboxrecomp/UDATA/4541004c`. On an update from 0.1.x, Rebuild moves them there from `game/UDATA`, never over
  a save that is already there.

## Traps

| What happens | Why | What to do |
|---|---|---|
| A scene never ends after a skip | It was ended by force and lost its last events | Run every step, [Skip Cutscenes](../PORTING-hppoa.md#skip-cutscenes-off) |
| The game never leaves a search or a menu | A function that is only named in data was not translated | Run the stub check ([Development](../development.md#build-and-run)), then `GAME_XBE=game/hppoa/default.xbe .venv/bin/python -IB tools/immscan.py` |
| One long step after a load | The clock ran past the pictures while the game waited | Move the clock only when it would run back, [One false step of 100 ms after a load](../PORTING-hppoa.md#one-false-step-of-100-ms-after-a-load) |
| Objects at the sides vanish or freeze | The game leaves them out of its 4:3 view | [Wide picture and side objects](../PORTING-hppoa.md#wide-picture-and-side-objects) |
| Harry stands outside every room, or loading never ends | `HPPOA_START_CHAPTER` with a room that needs its story | Start the chapter without a room |
| A long test run never ends | `RECOMP_SMOKE_SECONDS` takes 1 to 600 | Use a value in this range |

## Addresses and hooks

Valid only for the program above. How we know: read in the code, seen in a run, or concluded. The full list is in the comments of
`games/hppoa/*.c`.

| What | Address | How we know |
|---|---|---|
| Frame timer; its data (game time at +4) | `0x1A7450`; `0x38BA6C` | seen in a run |
| Show the picture (Swap); pictures to wait | `0x26A610`; `0x275F4C` | seen in a run |
| Pause byte; screen number | `0x394FA0`; `0x394FA4` | seen in a run |
| Pause; end pause | `0x21C90`; `0x21D00` | seen in a run |
| Chapter start | `0x115390` | seen in a run |
| Level | `0x30E2B4` | seen in a run |
| Cutscene manager; running scene | `0x365EA8`; `0x365F34` | seen in a run |
| Player: character table; objects | `0x3660C8`; `0x3BDCF0` | seen in a run |
| Movie start; "finished?" | `0x1AC0A0`; `0x5DE00` | seen in a run |
| Sound decoder; its step | `0x159640`; `0x159740` | seen in a run |
| Pad read (`XInputGetState`) | `0x2C0BA6` | seen in a run |
| View used to leave objects out | `0x2FA7C8` | read in the code |

## Fixes

| Problem | Cause | Fix | Log |
|---|---|---|---|
| The time jumped in loads | the game read the Mac's clock | time moves with the pictures | [Step lock and seeding](../PORTING-hppoa.md#step-lock-and-seeding) |
| One false step after a load | the clock had run too far | it waits for the pictures | [One false step of 100 ms after a load](../PORTING-hppoa.md#one-false-step-of-100-ms-after-a-load) |
| The game closed as a story scene started (once) | likely the row below, not proven | a guard plays silence | [A crash in the sound decoder](../PORTING-hppoa.md#a-crash-in-the-sound-decoder-cause-not-proven-guarded) |
| The game froze after New Game (rare) | the music library's release did nothing while its timer function was inside | the call waits (`music_gate.c`) | [The game stopped when the menu closed](../PORTING-hppoa.md#the-game-stopped-when-the-menu-closed-for-a-new-game) |
| The story stopped after a skipped scene | the scene was ended by force | every step runs, fast | [Skip Cutscenes](../PORTING-hppoa.md#skip-cutscenes-off) |
| Shadows on walls, no target ring | the renderer read small batches of points wrongly | fixed in the renderer | [Shadows](../PORTING-hppoa.md#shadows-on-walls-and-ceilings-no-lock-on-ring-smeared-lights) |
| Subtitles cut off | changed letters were not copied again | every byte is compared | [Subtitles cut off](../PORTING-hppoa.md#subtitles-cut-off) |
