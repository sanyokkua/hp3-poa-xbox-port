# Development

Build, run, test and release. How the parts fit together: [Architecture](architecture.md). Rules: [AGENTS.md](../AGENTS.md).

## What you need

- A Mac with Apple Silicon, macOS 15 or newer, Apple's Command Line Tools and [Homebrew](https://brew.sh).
- Your own disc image of a supported version ([game notes](games/hppoa.md#supported-discs)).

## Build and run

From the root of the repository. Disc files go to the ignored folder `game/<id>/`.

```sh
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6' pytest
tools/build_deps.sh                                          # SDL into build/deps
/usr/bin/python3 -IB mac/copy_disc.py --game hppoa <disc image> game/hppoa
GAME_XBE=game/hppoa/default.xbe tools/build_release.sh hppoa   # translate and build
HOME=<throwaway folder> tools/play.sh hppoa                   # play this build
```

After a change to the seeds or the translator:

```sh
tools/relift.sh hppoa                                         # full translation again (after a first build), stub check, rebuild
RECOMP_GEN_DIR="$PWD/build/gen/hppoa" .venv/bin/python tools/stubcheck.py hppoa
.venv/bin/python tools/switchaudit.py hppoa
```

## Tests

```sh
ctest --test-dir build/release/hppoa
RECOMP_NO_DIALOG=1 tools/smoke.sh hppoa 75                    # start the game; look at the pictures it saves
tools/record_play.sh hppoa <folder>                           # record a session
tools/record_play.sh --replay hppoa <folder>                  # IDENTICAL, or where it differs or stopped
installer/test.sh
.venv/bin/python -IB -m unittest discover -s tests -p 'test_*.py'      # needs capstone
.venv/bin/python -IB -m unittest discover -s games/hppoa/tests -p 'test_*.py'
(cd engine/xboxrecomp && ../../.venv/bin/python -m pytest tools/recomp tools/disasm)
```

A replay compares the state of the game, not the pictures. Compare builds or settings one change at a time. How the proof tools work:
the comment at the top of `engine/src/common/steplock.c`, and `games/hppoa/clock.c` for this game. Known: in 3 of 8 replays the
controller was read once less at the start, and one compared value of Harry differed at the end.

## Diagnostics

| Variable | What it does |
|---|---|
| `HPPOA_NO_UI=1` | the installer without a window |
| `HPPOA_IMPORT_ISO`, `HPPOA_INSTALL_DIR`, `HPPOA_DATA_DIR` | its disc image, app folder, data folder |
| `HPPOA_ACTION` | `install`, `rebuild` or `remove` |
| `HPPOA_DELETE_SAVES=1` | `remove` also deletes saves and settings |
| `HPPOA_STOP_AFTER=<step>` | stop after an install step (only without a window) |
| `HPPOA_OVERLAY_SCRIPT="<seconds>:<action>,..."` | drive the settings menu |
| `HPPOA_OVERLAY_SHOT=<prefix>` | start of the file names for its `shot` actions |
| `RECOMP_NO_DIALOG=1` | a fatal message goes to the error output, not to a window |
| `RECOMP_GAME_DIR` | the folder with the game's files (a test run) |
| `RECOMP_WINDOW=<w>x<h>`, `RECOMP_FULLSCREEN=0` | window size in points; start in a window |
| `RECOMP_SMOKE_SECONDS=<n>` | quit by itself after n seconds (1 to 600) |
| `RECOMP_SHOT_EVERY=<seconds>`, `RECOMP_SHOT_DIR=<folder>` | save the picture again and again; with `RECOMP_SHOT_PRESENTED=1` as the player sees it |
| `RECOMP_GL_DUMP=<prefix>,<every n>` | save every n-th frame; movies are counted on their own |
| `RECOMP_FPS_LOG=1`, `RECOMP_FRAME_CSV=<file>` | frame times |
| `RECOMP_HITCH_PROF=<file>` | samples what each thread did in slow frames; read it with `tools/hitch_report.py` |
| `RECOMP_PAD_SCRIPT`, `RECOMP_PAD_PRESS` | scripted controller input |
| `HPPOA_SEED=<hex>` | fixed random state and synchronous loading, for proofs only |
| `HPPOA_STEP_LOG=<file>` | one line per world step |
| `HPPOA_PAD_STEPS`, `HPPOA_PAD_RECORD`, `HPPOA_PAD_REPLAY`, `HPPOA_PAD_FROM` | scripted, recorded and replayed controller |
| `HPPOA_PAD_MENU=<ms>:<start\|a>:<ms>,...` | presses before the first level, by the game's own clock |
| `HPPOA_SHOT_STEPS=<steps>`, `HPPOA_SHOT_DIR=<folder>` | pictures at these steps; with `RECOMP_SHOT_PRESENTED=1` as the player sees them |
| `HPPOA_STALL=<step>:<ms>` | a forced pause at a step |
| `HPPOA_START_CHAPTER=<chapter>[:<room>]` | New Game starts there; some rooms never finish loading this way. Chapter 0 room 42 is the train, chapter 1 the first night in the dormitory |
| `HPPOA_CUTSCENE_LOG=1` | log screens, scenes, levels and rooms |
| `HPPOA_LOCK_TRACE`, `HPPOA_MOTION_LOG` | trace the clock and the movement (`games/hppoa/clock.c`, `view.c`) |
| `HPPOA_VIEW_LOG`, `HPPOA_VIEW_SIDES`, `HPPOA_VIEW_SNAP`, `HPPOA_VIEW_SNAP_DIR`, `HPPOA_POSE_CHECK` | the wide picture (`games/hppoa/view.c`) |
| `HPPOA_SETPOS`, `HPPOA_POKE8`, `HPPOA_POKE8_AT`, `HPPOA_CALL`, `HPPOA_SCRIPT_NAMES` | research tools, described in `games/hppoa/devtools.c` |

With a throwaway `HOME` the installer refuses `/Applications`: set `HPPOA_INSTALL_DIR` too.

## Make the installer

```sh
tools/make_dmg.sh <disc image>   # into build/dmg/; checks that no game code is inside
```

It needs a finished release build of the current, committed state.

## Release

1. Change the version in `VERSION`, `installer/installer.json` and `README.md`, and write `CHANGELOG.md`.
2. `python3 tools/kit_check.py .` and `tools/publish_check.sh`.
3. In the porting kit: `/usr/bin/python3 -IB tools/docs_check.py --release <this repo>`.
4. Make the installer, install from it with a throwaway `HOME` and `HPPOA_INSTALL_DIR`, play.
5. Push, tag and release only after explicit approval.

The full list: the porting kit's [release-and-installer.md](https://github.com/sanyokkua/porting-kit/blob/main/docs/release-and-installer.md).
