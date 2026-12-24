# AGENTS.md: Harry Potter and the Prisoner of Azkaban (Xbox) for Mac

## What it is

*Harry Potter and the Prisoner of Azkaban* (Xbox, USA, 2004) as a native Apple Silicon macOS app by static
recompilation. The player supplies their own disc image. xboxrecomp's lifter turns `default.xbe` into C; our runtime,
Metal renderer and Mac host run it.

- Id `hppoa` (binary `hppoa_recomp`), title id `0x4541004C`, XDK 5849, EA UK's "Tb" engine, variables `HPPOA_*`.
- Version: 0.2.1 (`VERSION`), released.
- Status: playable; later chapters not tested; 16:9, Screen and 60 fps are experimental; the European disc is refused.

## Read first

- [README.md](README.md): "Known issues and limits".
- [docs/PORTING.md](docs/PORTING.md): cause, fix and evidence for every step.
- [docs/settings-audit.md](docs/settings-audit.md): every settings row and its proof.
- The porting kit (https://github.com/sanyokkua/porting-kit): `docs/shared-code.md`, `docs/platforms/xbox.md`,
  `docs/games/hp3-prisoner-of-azkaban-xbox.md`.

## Shared code

- The files listed in `kit.lock` (under `engine/ overlay/ installer/ mac/ tools/ tests/ games/common/`) are the porting
  kit's and are **never edited here**.
- A shared fix goes into the kit first, with its test, then to all ports in batches (the kit's
  `tools/kit_sync.py pull`). `tools/kit_check.py` stops a push or a DMG while a shared file differs.
- This repo owns: `games/hppoa/` (hooks, seeds, settings table, tests, upgrade, step lock), `installer/installer.json`,
  `docs/`, README, CHANGELOG, VERSION, the licences and notices.

## Commands

From the repo root; disc files go to the ignored `game/<id>/`.

```sh
python3 -m venv .venv && .venv/bin/pip install 'capstone<6' pytest
tools/build_deps.sh                                          # SDL3, sdl2-compat -> build/deps
python3 mac/copy_disc.py --game hppoa <disc image> game/hppoa
GAME_XBE=game/hppoa/default.xbe tools/build_release.sh hppoa # lift (when stale) and build
tools/relift.sh hppoa                                        # after a build: full lift again, stub check, rebuild
ctest --test-dir build/release/hppoa
installer/test.sh
.venv/bin/python -IB -m unittest discover -s tests -p 'test_*.py'
.venv/bin/python -IB -m unittest discover -s games/hppoa/tests -p 'test_*.py'
(cd engine/xboxrecomp && ../../.venv/bin/python -m pytest tools/recomp tools/disasm)
RECOMP_NO_DIALOG=1 tools/smoke.sh hppoa 75                   # boot check with frame dumps
HOME=<scratch> tools/play.sh hppoa                           # play this build
tools/record_play.sh hppoa <dir>                             # record a session
tools/record_play.sh --replay hppoa <dir>                    # IDENTICAL, or the first tick that differs
tools/make_dmg.sh <disc image>                               # installer DMG, checked for game code
python3 tools/kit_check.py .
tools/publish_check.sh                                       # before every push
```

## Traps

- After a lift: `RECOMP_GEN_DIR="$PWD/build/gen/hppoa" tools/stubcheck.py hppoa` (no stub may be real code). Review
  aids: `RECOMP_GEN_DIR="$PWD/build/gen/hppoa" tools/ptrscan.py hppoa`,
  `GAME_XBE="$PWD/game/hppoa/default.xbe" tools/immscan.py`.
- One lift at a time, also across games: the toolkit's intermediate output folders are shared.
- Look at the smoke test's frame dumps: a run can pass and still draw the wrong picture. A replay counts as progress
  only while it is identical to its recording.
- Proof runs: `HPPOA_SEED`, `HPPOA_STEP_LOG`, `HPPOA_PAD_RECORD` / `HPPOA_PAD_REPLAY`. Other switches (start chapter,
  pose and view logs): `games/hppoa/devtools.c`, `view.c`, `clock.c`.
- One open crash (sound decoder, bad read address; seen once in play, cause not proven): `sound_guard.c` is a guard, not
  the fix. Look for `[sound]` and `is not its own` in logs.
- Not the engine of the other Harry Potter games.

## Hard rules

- No game code or data in any commit or release (discs, executables, game files, lifted C).
- No physics or gameplay change in the default. A setting may only make the game better; what cannot be proven is off by
  default and marked experimental. Choices rise from left to right, the original first.
- A change that can touch logic, clock, input or graphics commands: the seeded replay must stay identical before and
  after (step logs), and pictures at the same steps must match or each difference be explained.
- Throwaway `HOME` for every run of a built game or the installer (`RECOMP_NO_DIALOG=1` when scripted). Never touch real
  saves. Never run Windows executables. Stop only your own processes, by id, never by name pattern.
- Own code only: no code from other ports; ideas and facts may be used. Draw with Metal directly.
- Small commits on a feature branch. No push, tag, release or repository change without the owner's OK, each time. No
  attribution lines in commits.
- After a piece of work, update README (status, known issues), CHANGELOG, the porting log and the kit's game notes.
- Licence: GPL-3.0-or-later as a whole (inherited GPL parts), own files MIT (SPDX line); keep every licence and credit
  (NOTICE, THIRD_PARTY_NOTICES.md).
