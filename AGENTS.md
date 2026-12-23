# AGENTS.md: Harry Potter and the Prisoner of Azkaban (Xbox) for Mac

*Harry Potter and the Prisoner of Azkaban* (Xbox, USA, 2004, EA UK / Electronic Arts, XDK 5849, title id `0x4541004C`) as a
native Apple Silicon macOS app by static recompilation: xboxrecomp's lifter turns the game's `default.xbe` into C, a runtime
stands in for the Xbox (kernel, NV2A, APU, USB pad), a Metal renderer and a Mac host run it. The player supplies their own disc
image; the DMG holds no game code. Read [README.md](README.md), then [docs/PORTING.md](docs/PORTING.md) (cause, fix, evidence),
[docs/settings-audit.md](docs/settings-audit.md) (every settings row and its proof) and the porting kit
(https://github.com/sanyokkua/porting-kit): `docs/platforms/xbox.md`, `docs/migration.md`.

Id `hppoa`, prefix `HPPOA_`, target `hppoa_recomp`. The game runs on EA UK's own engine ("Tb"). It is **not** the engine of the
Sorcerer's Stone (Warthog) or Chamber of Secrets (Eurocom) ports. Only the platform stack is shared: a fix in `engine/`,
`overlay/`, `installer/`, `mac/` goes to the sibling Xbox ports too and is proven in each.

## Status (2026-12-23: 0.2.0)

| Area | State |
|---|---|
| Engine, renderer, overlay, installer | the shared tree of [hp1-xbox-port](https://github.com/sanyokkua/hp1-xbox-port), with later shared fixes |
| Boot, movies, menus, saves | work |
| Game speed | step lock on by default (`games/hppoa/clock.c`); seeded replays used as proofs |
| Picture | 4:3 default. 16:9 and Screen experimental |
| 60 fps | Tweaks row, off, experimental (changes the game's step) |
| Tweaks | Skip Logo Movies, Skip Cutscenes, 60 fps |
| Upgrade from 0.1.x | Rebuild moves saves and changed settings; proven on a copy of a 0.1.2 install; the moved save loads and plays |
| Not tested | later chapters; the installer window by hand (its steps were run headless from the DMG: install, stop, rebuild, remove, wrong disc, upgrade) |
| Not measured | the whole delay from pad to screen |
| Open crash | one, in a play test on the morning of 2026-12-23, not seen in the 27-minute test of the final build (sound decoder, bad read address), cause not proven; `sound_guard.c` is a guard, not the fix. Look for `[sound]` and `is not its own` in logs |

The European disc is refused (not supported).

## Layout

- `engine/`: shared code. `xboxrecomp/` runtime and lifter; `src/apple/` Mac host; `src/common/` boot, pad, step lock;
  `src/xdk/` XDK library hooks. It names no game (`tests/shared_neutral.sh`).
- `games/hppoa/`: `game.cmake`, `game.json`, `lift.env`, `seed_functions.json`, `stubcheck.json`, `replay_menu.txt`, `hooks.c`
  (hand-written replacements the lifter reads), `clock.c` (step lock, 60 fps), `view.c` (Picture), `tweaks.c` (logo and cutscene
  skips), `pause.c`, `apt_text.c`, `sound_guard.c`, `options.cpp` (settings rows), `devtools.c`, `hppoa_logic.h` (pure rules), `installer/`
  (upgrade from 0.1.x), `tests/`.
- `games/common/`, `overlay/`, `installer/`, `mac/`, `tools/`, `tests/`, `docs/`.

## Build and test

- Python: `.venv` with `capstone<6`. Deps: `tools/build_deps.sh`.
- Lift and build: `GAME_XBE=<default.xbe> tools/build_release.sh hppoa` (lifts into `build/gen/hppoa`, again when seeds,
  `lift.env`, hooks, lifter or XBE changed). `tools/relift.sh hppoa` lifts by hand (after adding or removing a hook). One lift
  per toolkit at a time.
- Tests: `ctest --test-dir build/release/hppoa`; `installer/test.sh`; from the repo root
  `python3 -IB -m unittest discover -s tests -p 'test_*.py'`, then
  `python3 -IB -m unittest discover -s games/hppoa/tests -p 'test_*.py'`; lifter tests
  `engine/xboxrecomp/tools/{disasm,recomp}/test_*.py`.
- Smoke: `RECOMP_NO_DIALOG=1 GAME_DIR=<extracted game> tools/smoke.sh hppoa 75`. Look at the frame dumps: a run can pass and
  still draw the wrong picture.
- After every lift: `tools/stubcheck.py hppoa` (0 real code), `tools/immscan.py`, `tools/ptrscan.py hppoa` (review aids).
- Proof runs: `HPPOA_SEED`, `HPPOA_STEP_LOG`, `HPPOA_PAD_RECORD` / `HPPOA_PAD_REPLAY`; `tools/record_play.sh hppoa <dir>`
  records a session, `--replay` compares it. A replay is progress only while identical to its recording.
- Other switches (list in `games/hppoa/devtools.c`, `view.c`, `clock.c`): `HPPOA_START_CHAPTER=<chapter>[:<room>]`,
  `HPPOA_CALL`, `HPPOA_PAD_MENU`, `HPPOA_CUTSCENE_LOG`, `HPPOA_STEPLOCK=0`, `HPPOA_VIEW_LOG`, `HPPOA_VIEW_SIDES`,
  `HPPOA_POSE_CHECK`, `HPPOA_MOTION_LOG`, `HPPOA_SOUND_GUARD_TEST`. `RECOMP_SMOKE_SECONDS` takes 1 to 600 only.

## Working rules

- **No game code or data in any commit or release**: no disc images, executables, game data or recompiler output. Run
  `tools/publish_check.sh` before any push.
- Throwaway `HOME` for every run of a built game or the installer; `RECOMP_NO_DIALOG=1` for scripted runs. Never touch real
  saves. Never run Windows executables.
- Stop only your own processes, by pid or task id, never by name pattern.
- Determinism check before merging changes that can touch the game's logic, clock, input or graphics commands: the seeded
  replay must stay identical (step logs) and pictures at the same steps must match, or each difference is explained.
- No physics or gameplay changes in the default. A setting may only make the game better; what cannot be proven is off by
  default and marked experimental.
- Credits: what came from other projects is listed in README (Thanks) and NOTICE; keep every licence and credit.
- Git: small commits on a feature branch; push, tag, release or a repo change only with the owner's OK, each time.

## Licence

GPL-3.0-or-later as a whole while it holds inherited GPL parts; files written for this project are MIT (SPDX line,
`LICENSES/MIT.txt`). See NOTICE and THIRD_PARTY_NOTICES.md.
